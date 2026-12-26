// Copyright Epic Games, Inc. All Rights Reserved.

#include "Player/GCFPlayerSpawningManagerComponent.h"
#include "GCFShared.h"
#include "Messages/GCFGameplayMessages.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(GCFPlayerSpawningManagerComponent)

DEFINE_LOG_CATEGORY_STATIC(LogPlayerSpawning, Log, All);

UGCFPlayerSpawningManagerComponent::UGCFPlayerSpawningManagerComponent(const FObjectInitializer& ObjectInitializer)
: Super(ObjectInitializer)
{
	SetIsReplicatedByDefault(false);
	bAutoRegister = true;
	bAutoActivate = true;
	bWantsInitializeComponent = true;
	PrimaryComponentTick.bCanEverTick = false;
	PrimaryComponentTick.bStartWithTickEnabled = false;
}

void UGCFPlayerSpawningManagerComponent::InitializeComponent()
{
	Super::InitializeComponent();
}

void UGCFPlayerSpawningManagerComponent::BeginPlay()
{
	Super::BeginPlay();

	if (GetOwner()->HasAuthority()) {
		if (UWorld* World = GetWorld()) {
			UGameplayMessageSubsystem& MessageSubsystem = UGameplayMessageSubsystem::Get(World);
			MessageHandle = MakeUnique<FGCFMessageSubscription>(
				World,
				MessageSubsystem.RegisterListener(
				GCFGameplayTags::Message_RequestRespawn,
				this,
				&ThisClass::OnRespawnRequestMessage));
		}
	}
}


void UGCFPlayerSpawningManagerComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	MessageHandle.Reset();
	Super::EndPlay(EndPlayReason);
}


void UGCFPlayerSpawningManagerComponent::OnRespawnRequestMessage(FGameplayTag Channel, const FGCFRespawnRequestMessage& Message)
{
	APlayerController* PC = Message.Controller;

	if (!PC || !GetOwner()->HasAuthority()) {
		return;
	}

	if (PendingRespawnTimers.Contains(PC)) {
		return;
	}

	TWeakObjectPtr<APlayerController> WeakPC(PC);
	FTimerHandle Handle;
	GetWorld()->GetTimerManager().SetTimer(
		Handle,
		FTimerDelegate::CreateUObject(this, &ThisClass::ExecuteRespawn, WeakPC),
		MinRespawnDelay,
		false);

	PendingRespawnTimers.Add(WeakPC, Handle);
}


void UGCFPlayerSpawningManagerComponent::ExecuteRespawn(TWeakObjectPtr<APlayerController> WeakPC)
{
	PendingRespawnTimers.Remove(WeakPC);

	if (APlayerController* PC = WeakPC.Get()) {
		if (AGameModeBase* GameMode = GetWorld()->GetAuthGameMode()) {
			UGameplayMessageSubsystem& MessageSubsystem = UGameplayMessageSubsystem::Get(this);
			{
				FGCFPlayerRespawningMessage Message;
				Message.PlayerState = PC->GetPlayerState<APlayerState>();
				MessageSubsystem.BroadcastMessage(GCFGameplayTags::Message_PlayerRespawning, Message);
			}

			// A listener may have destroyed the old pawn (see UGCFCorpseManagerComponent). If not, leave it:
			// RestartPlayer does not spawn a pawn while the player still has one.
			if (PC->GetPawn()) {
				PC->UnPossess();
			}
			GameMode->RestartPlayer(PC);
		}
	}
}