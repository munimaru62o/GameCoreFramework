// Copyright Epic Games, Inc. All Rights Reserved.
// Portions Copyright (c) 2026 munimaru62o. All rights reserved.

#include "Actor/Pawn/GCFPawn.h"
#include "Actor/Data/GCFPawnData.h"
#include "Camera/GCFCameraComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "System/Lifecycle/GCFPawnReadyStateComponent.h"
#include "System/Lifecycle/GCFPawnExtensionComponent.h"
#include "Input/GCFPawnInputBridgeComponent.h"
#include "AI/GCFAIController.h"
#include "GameFramework/MovementInterface.h"
#include "GCFShared.h"
#include "Messages/GCFGameplayMessages.h"
#include "GameFramework/GameplayMessageSubsystem.h"

const FName AGCFPawn::CollisionComponentName(TEXT("PawnCollisionComponent"));
const FName AGCFPawn::MeshComponentName(TEXT("PawnMeshComponent"));


AGCFPawn::AGCFPawn(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	PrimaryActorTick.bCanEverTick = false;
	PrimaryActorTick.bStartWithTickEnabled = false;

	NetDormancy = DORM_Never;
	bReplicates = true;

	// Create the collision sphere and set it as Root.
	// This enables basic collision detection for floating movement.
	CollisionComponent = CreateOptionalDefaultSubobject<USphereComponent>(CollisionComponentName);
	if (USphereComponent* SphereComp = GetSphereComponent()) {
		SphereComp->InitSphereRadius(32.0f);
		SphereComp->SetCollisionProfileName(UCollisionProfile::Pawn_ProfileName);
		SphereComp->SetMobility(EComponentMobility::Movable);
		RootComponent = SphereComp;
	}

	MeshComponent = CreateOptionalDefaultSubobject<UStaticMeshComponent>(MeshComponentName);
	if (UStaticMeshComponent* StaticMeshComp = GetStaticMesh()) {
		StaticMeshComp->SetupAttachment(RootComponent);
	}

	CameraComponent = CreateDefaultSubobject<UGCFCameraComponent>(TEXT("GCFCameraComponent"));
	CameraComponent->SetupAttachment(CollisionComponent);
	CameraComponent->bUsePawnControlRotation = false; // Camera rotation is handled by the CameraComponent/Modes.

	PawnExtensionComponent = CreateDefaultSubobject<UGCFPawnExtensionComponent>(TEXT("GCFPawnExtensionComponent"));
	PawnReadyStateComponent = CreateDefaultSubobject<UGCFPawnReadyStateComponent>(TEXT("GCFPawnReadyStateComponent"));
	PawnInputBridgeComponent = CreateDefaultSubobject<UGCFPawnInputBridgeComponent>(TEXT("PawnInputBridgeComponent"));

	AIControllerClass = AGCFAIController::StaticClass();
}


void AGCFPawn::PostInitializeComponents()
{
	Super::PostInitializeComponents();

	// Only initialize Mover logic if explicitly opted-in via bUseMoverComponent.
	// This allows for A/B testing between Mover and legacy CMC on the same base class.
	if (bUseMoverComponent) {
		if (FindComponentByInterface<IMovementInterface>()) {
			// Failsafe: Disable standard movement replication as Mover handles its own Network Prediction.
			SetReplicateMovement(false);
		} else {
			// Warn the developer if they opted into Mover but forgot to attach the component in Blueprint.
			UE_LOG(LogGCFCharacter, Warning, TEXT("[GCFPawn] bUseMoverComponent is true on %s, but no Mover component was found!"), *GetName());
		}
	}
}


void AGCFPawn::Reset()
{
	DisableMovementAndCollision();
	K2_OnReset();
	UninitAndDestroy();
}


USphereComponent* AGCFPawn::GetSphereComponent() const
{
	return Cast<USphereComponent>(CollisionComponent);
}


UStaticMeshComponent* AGCFPawn::GetStaticMesh() const
{
	return Cast<UStaticMeshComponent>(MeshComponent);
}


void AGCFPawn::PossessedBy(AController* NewController)
{
	const FGenericTeamId OldTeamID = MyTeamID;

	Super::PossessedBy(NewController);

	// Notify extension component on Server side possession.
	if (PawnExtensionComponent) {
		PawnExtensionComponent->OnControllerAssigned();
	}

	// Grab the current team ID and listen for future changes
	if (IGCFTeamAgentInterface* ControllerAsTeamProvider = Cast<IGCFTeamAgentInterface>(NewController)) {
		MyTeamID = ControllerAsTeamProvider->GetGenericTeamId();
		// The engine calls this again without UnPossessed if a player controller possesses a pawn that it already has.
		ControllerAsTeamProvider->GetTeamChangedDelegateChecked().AddUniqueDynamic(this, &ThisClass::OnControllerChangedTeam);
	}
	ConditionalBroadcastTeamChanged(this, OldTeamID, MyTeamID);
}


void AGCFPawn::UnPossessed()
{
	AController* const OldController = GetController();

	// Stop listening for changes from the old controller
	const FGenericTeamId OldTeamID = MyTeamID;
	if (IGCFTeamAgentInterface* ControllerAsTeamProvider = Cast<IGCFTeamAgentInterface>(OldController)) {
		ControllerAsTeamProvider->GetTeamChangedDelegateChecked().RemoveAll(this);
	}

	Super::UnPossessed();

	// Notify extension component to clean up or reset state.
	if (PawnExtensionComponent) {
		PawnExtensionComponent->HandleControllerChanged();
	}

	// Determine what the new team ID should be afterwards
	MyTeamID = DetermineNewTeamAfterPossessionEnds(OldTeamID);
	ConditionalBroadcastTeamChanged(this, OldTeamID, MyTeamID);
}


void AGCFPawn::OnRep_Controller()
{
	Super::OnRep_Controller();

	// Notify extension component on Client side when the Controller reference replicates.
	if (PawnExtensionComponent) {
		PawnExtensionComponent->OnControllerAssigned();
	}
}


void AGCFPawn::OnRep_PlayerState()
{
	Super::OnRep_PlayerState();

	// Notify extension component on Client side when the PlayerState reference replicates.
	// This is crucial for initializing AbilitySystem or HUD that depends on PlayerState data.
	if (PawnExtensionComponent) {
		PawnExtensionComponent->HandlePlayerStateReplicated();
	}
}


void AGCFPawn::HandleMoveInput_Implementation(const FVector2D& InputValue, const FRotator& MovementRotation)
{
	if (bUseMoverComponent) {
		// Cache the input state for the Mover's tick-based polling system
		CachedMoveInput = InputValue;
		CachedMoveRotation = MovementRotation;
		UpdateCachedTargetMovement();
	} else {
		// Traditional immediate input processing (e.g., for FloatingPawnMovement)
		if (InputValue.X != 0.0f) {
			const FVector MovementDirection = MovementRotation.RotateVector(FVector::ForwardVector);
			AddMovementInput(MovementDirection, InputValue.X);
		}

		if (InputValue.Y != 0.0f) {
			const FVector MovementDirection = MovementRotation.RotateVector(FVector::RightVector);
			AddMovementInput(MovementDirection, InputValue.Y);
		}
	}
}


void AGCFPawn::HandleMoveUpInput_Implementation(float Value)
{
	if (bUseMoverComponent) {
		// Cache the vertical input state
		CachedUpInput = Value;
		UpdateCachedTargetMovement();
	} else {
		AddMovementInput(FVector::UpVector, Value);
	}
}


FVector AGCFPawn::GetMovementIntent_Implementation() const
{
	return CachedTargetMovement;
}

FVector AGCFPawn::GetOrientationIntent_Implementation() const
{
	return GetControlRotation().Vector();
}


void AGCFPawn::UpdateCachedTargetMovement()
{
	// Horizontal Movement Calculation (Applied with Camera/Controller rotation)
	const FVector ForwardDir = CachedMoveRotation.RotateVector(FVector::ForwardVector) * CachedMoveInput.X;
	const FVector RightDir = CachedMoveRotation.RotateVector(FVector::RightVector) * CachedMoveInput.Y;

	// Vertical Movement Calculation (Absolute World Z-Axis)
	const FVector UpDir = FVector::UpVector * CachedUpInput;

	// Composite and store the final intent (The Producer will read this cached value)
	CachedTargetMovement = ForwardDir + RightDir + UpDir;
}


void AGCFPawn::SetGenericTeamId(const FGenericTeamId& NewTeamID)
{
	if (GetController() == nullptr) {
		if (HasAuthority()) {
			const FGenericTeamId OldTeamID = MyTeamID;
			MyTeamID = NewTeamID;
			ConditionalBroadcastTeamChanged(this, OldTeamID, MyTeamID);
		} else {
			UE_LOG(LogGCFCharacter, Error, TEXT("You can't set the team ID on a character (%s) except on the authority"), *GetPathNameSafe(this));
		}
	} else {
		UE_LOG(LogGCFCharacter, Error, TEXT("You can't set the team ID on a possessed character (%s); it's driven by the associated controller"), *GetPathNameSafe(this));
	}
}


FGenericTeamId AGCFPawn::GetGenericTeamId() const
{
	return MyTeamID;
}


FOnGCFTeamIndexChangedDelegate* AGCFPawn::GetOnTeamIndexChangedDelegate()
{
	return &OnTeamChangedDelegate;
}


void AGCFPawn::OnControllerChangedTeam(UObject* TeamAgent, int32 OldTeam, int32 NewTeam)
{
	const FGenericTeamId MyOldTeamID = MyTeamID;
	MyTeamID = IntegerToGenericTeamId(NewTeam);
	ConditionalBroadcastTeamChanged(this, MyOldTeamID, MyTeamID);
}


FGenericTeamId AGCFPawn::DetermineNewTeamAfterPossessionEnds(FGenericTeamId OldTeamID) const
{
	// This could be changed to return, e.g., OldTeamID if you want to keep it assigned afterwards, or return an ID for some neutral faction, or etc...
	return FGenericTeamId::NoTeam;
}


FVector AGCFPawn::GetPawnViewLocation() const
{
	// Return the actor's world location offset by the calculated eye height.
	return GetActorLocation() + (FVector::UpVector * BaseEyeHeight);
}


// --- IGameplayTagAssetInterface Implementation ---
void AGCFPawn::GetOwnedGameplayTags(FGameplayTagContainer& TagContainer) const
{
	TagContainer.AppendTags(PawnTags);
}

bool AGCFPawn::HasMatchingGameplayTag(FGameplayTag TagToCheck) const
{
	return PawnTags.HasTag(TagToCheck);
}

bool AGCFPawn::HasAllMatchingGameplayTags(const FGameplayTagContainer& TagContainer) const
{
	return PawnTags.HasAll(TagContainer);
}

bool AGCFPawn::HasAnyMatchingGameplayTags(const FGameplayTagContainer& TagContainer) const
{
	return PawnTags.HasAny(TagContainer);
}

void AGCFPawn::AddGameplayTag(const FGameplayTag& Tag)
{
	PawnTags.AddTag(Tag);
}

void AGCFPawn::RemoveGameplayTag(const FGameplayTag& Tag)
{
	PawnTags.RemoveTag(Tag);
}
// --------------------------------------------------


void AGCFPawn::OnDeathStarted(AActor*)
{
	DisableMovementAndCollision();
}


void AGCFPawn::OnDeathFinished(AActor*)
{
	GetWorld()->GetTimerManager().SetTimerForNextTick(this, &ThisClass::HandleDeathFinished);
}


void AGCFPawn::DisableMovementAndCollision()
{
	if (bUseMoverComponent) {
		if (IMovementInterface* Movement = FindComponentByInterface<IMovementInterface>()) {
			Movement->RequestStopMovement();
		}
	}

	if (CollisionComponent) {
		CollisionComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		CollisionComponent->SetCollisionResponseToAllChannels(ECR_Ignore);
	}
}


void AGCFPawn::HandleDeathFinished()
{
	K2_OnDeathFinished();

	if (GetLocalRole() == ROLE_Authority) {
		const float FallbackCorpseLifetimeSeconds = 300.0f;
		SetLifeSpan(FallbackCorpseLifetimeSeconds);

		FGCFCorpseCreatedMessage Message;
		Message.CorpsePawn = this;
		Message.OwningPlayerState = GetPlayerState();
		UGameplayMessageSubsystem::Get(this).BroadcastMessage(GCFGameplayTags::Message_CorpseCreated, Message);
	}
}


void AGCFPawn::UninitAndDestroy()
{
	if (GetLocalRole() == ROLE_Authority) {
		DetachFromControllerPendingDestroy();
		SetLifeSpan(0.1f);
	}

	SetActorHiddenInGame(true);
}
