// Copyright (c) 2026 munimaru62o. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "System/Lifecycle/GCFPossessionContextComponent.h"

#include "GCFShared.h"
#include "Actor/GCFActorFunctionLibrary.h"
#include "Components/GameFrameworkComponentManager.h"
#include "Player/GCFControllerPossessionComponent.h"
#include "System/Lifecycle/GCFStateFunctionLibrary.h"
#include "System/Lifecycle/GCFGameFeatureFunctionLibrary.h"
#include "System/GCFDebugFunctionLibrary.h"
#include "GameFramework/PlayerState.h"


UGCFPossessionContextComponent::UGCFPossessionContextComponent(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	PrimaryComponentTick.bCanEverTick = false;
	PrimaryComponentTick.bStartWithTickEnabled = false;
}


void UGCFPossessionContextComponent::BeginPlay()
{
	Super::BeginPlay();

	if (AController* Controller = GetController<AController>()) {
		PossessionTrackerHandle = UGCFStateFunctionLibrary::BindPossessionScoped(
			Controller, FOnPossessedPawnChangedNative::FDelegate::CreateUObject(this, &ThisClass::HandlePawnChanged)
		);
	}
}


void UGCFPossessionContextComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	PossessionTrackerHandle.Reset();
	Super::EndPlay(EndPlayReason);
}


void UGCFPossessionContextComponent::HandlePawnChanged(APawn* OldPawn, APawn* NewPawn)
{
	// These notifications describe the pawn. Listeners that follow a controller use UGCFControllerPossessionComponent instead.

	// [Order matters] Always notify "Unpossess" first.
	// This ensures that systems monitoring the old Pawn clean up before the new Pawn starts logic.
	// On clients, the new controller can be notified before this one. It notifies the pawn then.
	// Another listener can also have switched pawns already, so this controller may have the old pawn again.
	if (OldPawn && !IsCurrentPawn(OldPawn) && !IsPossessedByAnotherPlayer(OldPawn)) {
		NotifyUnPossessed(OldPawn);
	}

	if (NewPawn) {
		NotifyPossessed(NewPawn);
	}

	CheckAndUpdatePlayerPossessionState();

	if (IsLocalController()) {
		UGCFDebugFunctionLibrary::SendLogMessage(this, EGCFDebugLogVerbosity::Info, FString::Printf(TEXT("PawnChanged: %s to %s"), *GetNameSafe(OldPawn), *GetNameSafe(NewPawn)));
		UGCFDebugFunctionLibrary::SendStateMessage(this, EGCFDebugStateCategory::Possession, *GetNameSafe(NewPawn));
	}
}


void UGCFPossessionContextComponent::CheckAndUpdatePlayerPossessionState()
{
	if (APlayerState* PlayerState = UGCFActorFunctionLibrary::ResolvePlayerState(this)) {
		if (AController* Controller = GetController<AController>()) {
			if (APawn* CurrentPawn = Controller->GetPawn()) {
				UGCFGameFeatureFunctionLibrary::ReadyFeature(this, PlayerState, GCF::Names::Feature_Player_Possession);
			} else {
				UGCFGameFeatureFunctionLibrary::InitFeature(this, PlayerState, GCF::Names::Feature_Player_Possession);
			}
		}
	}
}


void UGCFPossessionContextComponent::NotifyPossessed(APawn* Pawn)
{
	// Another listener can have switched pawns already. The state of the pawn may belong to another player then.
	if (!IsCurrentPawn(Pawn)) {
		return;
	}

	// The pawn is still possessed if its previous controller has not been notified yet. Do not skip the notification then:
	// the components of the pawn register their input for the new controller when the pawn becomes possessed.
	NotifyUnPossessed(Pawn);

	// A listener can switch pawns while the old state is being reported. The newer change has been reported then.
	if (!IsCurrentPawn(Pawn)) {
		return;
	}

	if (UGCFGameFeatureFunctionLibrary::IsFeatureReady(Pawn, GCF::Names::Feature_Pawn_Possessed)) {
		return;
	}

	UGCFGameFeatureFunctionLibrary::ReadyFeature(this, Pawn, GCF::Names::Feature_Pawn_Possessed);
	BroadcastEvent(Pawn, GCF::Names::Event_Pawn_OnPossessed);
}


void UGCFPossessionContextComponent::NotifyUnPossessed(APawn* Pawn)
{
	if (!UGCFGameFeatureFunctionLibrary::IsFeatureReady(Pawn, GCF::Names::Feature_Pawn_Possessed)) {
		return;
	}

	UGCFGameFeatureFunctionLibrary::InitFeature(this, Pawn, GCF::Names::Feature_Pawn_Possessed);
	BroadcastEvent(Pawn, GCF::Names::Event_Pawn_OnUnPossessed);
}


bool UGCFPossessionContextComponent::IsCurrentPawn(const APawn* Pawn) const
{
	const UGCFControllerPossessionComponent* Tracker = UGCFControllerPossessionComponent::FindGCFControllerPossessionComponent(GetOwner());
	return Tracker && Tracker->GetCurrentPawn() == Pawn;
}


bool UGCFPossessionContextComponent::IsPossessedByAnotherPlayer(const APawn* Pawn) const
{
	const AController* Controller = Pawn->GetController();
	return Controller
		&& Controller != GetOwner()
		&& Controller->GetPawn() == Pawn // The other controller may not have received the pawn yet. It notifies by itself then.
		&& Controller->FindComponentByClass<UGCFPossessionContextComponent>();
}


void UGCFPossessionContextComponent::BroadcastEvent(APawn* Pawn, FName EventName)
{
	if (!Pawn) {
		return;
	}

	if (UGameFrameworkComponentManager* Manager = UGameFrameworkComponentManager::GetForActor(Pawn)) {
		Manager->SendGameFrameworkComponentExtensionEvent(Pawn, EventName);
	}
}