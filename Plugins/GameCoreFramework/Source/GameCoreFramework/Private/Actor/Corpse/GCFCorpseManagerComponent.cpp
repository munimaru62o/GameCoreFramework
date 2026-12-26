// Copyright (c) 2026 munimaru62o. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Actor/Corpse/GCFCorpseManagerComponent.h"

#include "GCFShared.h"
#include "Actor/Corpse/GCFCorpseDisposalPolicy.h"
#include "Messages/GCFGameplayMessages.h"
#include "GameFramework/GameplayMessageSubsystem.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerState.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(GCFCorpseManagerComponent)

UGCFCorpseManagerComponent::UGCFCorpseManagerComponent(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	SetIsReplicatedByDefault(false);
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
	PrimaryComponentTick.bAllowTickOnDedicatedServer = true;
}

void UGCFCorpseManagerComponent::BeginPlay()
{
	Super::BeginPlay();

	if (GetOwner()->HasAuthority()) {
		if (UWorld* World = GetWorld()) {
			UGameplayMessageSubsystem& MessageSubsystem = UGameplayMessageSubsystem::Get(World);

			CorpseCreatedMessageHandle = MakeUnique<FGCFMessageSubscription>(
				World,
				MessageSubsystem.RegisterListener(
				GCFGameplayTags::Message_CorpseCreated,
				this,
				&ThisClass::OnCorpseCreatedMessage));

			PlayerRespawningMessageHandle = MakeUnique<FGCFMessageSubscription>(
				World,
				MessageSubsystem.RegisterListener(
				GCFGameplayTags::Message_PlayerRespawning,
				this,
				&ThisClass::OnPlayerRespawningMessage));

			// Enable Tick only if at least one configured policy actually needs it (e.g. Timer policy).
			const bool bAnyPolicyRequiresTick = DisposalPolicies.ContainsByPredicate([](const UGCFCorpseDisposalPolicy* Policy) {
				return Policy && Policy->RequiresTick();
			});
			if (bAnyPolicyRequiresTick) {
				SetComponentTickEnabled(true);
			}
		}
	}
}

void UGCFCorpseManagerComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	CorpseCreatedMessageHandle.Reset();
	PlayerRespawningMessageHandle.Reset();

	Super::EndPlay(EndPlayReason);
}

void UGCFCorpseManagerComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (ActiveCorpses.IsEmpty()) {
		return;
	}

	for (UGCFCorpseDisposalPolicy* Policy : DisposalPolicies) {
		if (Policy && Policy->RequiresTick()) {
			Policy->Tick(this, DeltaTime);
		}
	}
}

void UGCFCorpseManagerComponent::OnCorpseCreatedMessage(FGameplayTag Channel, const FGCFCorpseCreatedMessage& Message)
{
	if (!GetOwner()->HasAuthority()) {
		return;
	}

	if (!Message.CorpsePawn) {
		return;
	}

	FGCFCorpseInfo Info;
	Info.CorpsePawn = Message.CorpsePawn;
	Info.OwningPlayerState = Message.OwningPlayerState;
	Info.RegisteredTimeSeconds = GetWorld()->GetTimeSeconds();

	ActiveCorpses.Add(Info);

	for (UGCFCorpseDisposalPolicy* Policy : DisposalPolicies) {
		if (!Policy || !Policy->ShouldHandleCorpse(Info)) {
			continue;
		}

		if (Policy->RequiresTick()) {
			SetComponentTickEnabled(true);
		}
		Policy->OnCorpseRegistered(this, Info);
	}
}

void UGCFCorpseManagerComponent::OnPlayerRespawningMessage(FGameplayTag Channel, const FGCFPlayerRespawningMessage& Message)
{
	if (!GetOwner()->HasAuthority()) {
		return;
	}

	for (UGCFCorpseDisposalPolicy* Policy : DisposalPolicies) {
		if (Policy) {
			Policy->OnOwnerRespawning(this, Message.PlayerState);
		}
	}
}

void UGCFCorpseManagerComponent::DisposeCorpse(APawn* CorpsePawn)
{
	if (!CorpsePawn) {
		return;
	}

	ActiveCorpses.RemoveAll([CorpsePawn](const FGCFCorpseInfo& Info) {
		return Info.CorpsePawn.Get() == CorpsePawn;
	});

	CorpsePawn->Destroy();

	// No corpses left to watch over; stop ticking until the next one is registered.
	if (ActiveCorpses.Num() == 0) {
		SetComponentTickEnabled(false);
	}
}