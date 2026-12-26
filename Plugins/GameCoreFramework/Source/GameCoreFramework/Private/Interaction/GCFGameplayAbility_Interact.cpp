// Copyright (c) 2026 munimaru62o. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Interaction/GCFGameplayAbility_Interact.h"
#include "Interaction/GCFInteractable.h"
#include "Interaction/GCFGameplayAbilityTargetActor_Interaction.h"
#include "Abilities/Tasks/AbilityTask_WaitTargetData.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystemLog.h"


UGCFGameplayAbility_Interact::UGCFGameplayAbility_Interact()
{
	// Interaction requires state tracking per actor/execution.
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;

	// Runs on the owning client (target gathering / prediction) and the server (validation / execution).
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalPredicted;

	TargetActorClass = AGCFGameplayAbilityTargetActor_Interaction::StaticClass();
}


void UGCFGameplayAbility_Interact::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);
	if (!IsActive()) {
		return;
	}

	// A: Event-driven activation (AI / direct Gameplay Event).
	// The payload is available on both the predicting client and the server, so no TargetData is needed.
	if (TriggerEventData && TriggerEventData->Target) {
		InteractionTarget = const_cast<AActor*>(TriggerEventData->Target.Get());
		ProcessInteraction();
		return;
	}

	// B: Input-driven activation.
	// The locally controlled side gathers the target; a remote server waits for the client's TargetData.
	StartWaitingForTargetData();
}


void UGCFGameplayAbility_Interact::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	InteractionTarget = nullptr;
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}


void UGCFGameplayAbility_Interact::StartWaitingForTargetData()
{
	if (!TargetActorClass) {
		ABILITY_LOG(Error, TEXT("%s: TargetActorClass is not set."), *GetPathName());
		CancelAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true);
		return;
	}

	UAbilityTask_WaitTargetData* Task = UAbilityTask_WaitTargetData::WaitTargetData(this, NAME_None, EGameplayTargetingConfirmation::Instant, TargetActorClass);

	// Bind before spawning: on the server the client's TargetData may already be buffered,
	// in which case the callbacks fire from inside BeginSpawningActor.
	Task->ValidData.AddDynamic(this, &ThisClass::OnTargetDataReady);
	Task->Cancelled.AddDynamic(this, &ThisClass::OnTargetDataCancelled);

	// Native equivalent of what the Blueprint latent node does automatically.
	// The actor is only spawned on the locally controlled side (see ShouldSpawnTargetActor).
	AGameplayAbilityTargetActor* SpawnedActor = nullptr;
	if (Task->BeginSpawningActor(this, TargetActorClass, SpawnedActor)) {
		Task->FinishSpawningActor(this, SpawnedActor);
	}

	// With Instant confirmation the task may already have completed (and ended the ability) above.
	if (IsValid(Task)) {
		Task->ReadyForActivation();
	}
}


void UGCFGameplayAbility_Interact::OnTargetDataReady(const FGameplayAbilityTargetDataHandle& Data)
{
	// NOTE: Do not return early on empty data (no focus).
	// The ability must always reach ProcessInteraction, which cancels on an invalid target.
	// Returning here would leave this InstancedPerActor ability active forever and block every later activation.
	InteractionTarget = nullptr;

	if (const FGameplayAbilityTargetData* TargetData = Data.Get(0)) {
		const TArray<TWeakObjectPtr<AActor>> Actors = TargetData->GetActors();
		if (!Actors.IsEmpty()) {
			InteractionTarget = Actors[0].Get();
		}
	}

	ProcessInteraction();
}


void UGCFGameplayAbility_Interact::OnTargetDataCancelled(const FGameplayAbilityTargetDataHandle& Data)
{
	CancelAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true);
}


void UGCFGameplayAbility_Interact::ProcessInteraction()
{
	// Runs on both sides with the same target.
	// On the server this is the authoritative check against forged / stale TargetData.
	if (!ValidateInteractionTarget()) {
		CancelAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true);
		return;
	}

	// Committed here (not at activation) so the client and the server commit under the same condition.
	// Inside the TargetData callback this is covered by the prediction key sent along with the data.
	if (!CommitAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo)) {
		CancelAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true);
		return;
	}

	// The interaction itself is executed exactly once, by the server.
	if (HasAuthority(&CurrentActivationInfo)) {
		TriggerTargetInteraction();
	}

	// Instant interaction: end on both sides.
	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
}


void UGCFGameplayAbility_Interact::TriggerTargetInteraction()
{
	if (!HasAuthority(&CurrentActivationInfo)) {
		return;
	}

	if (InteractionTarget && InteractionTarget->Implements<UGCFInteractable>()) {
		AActor* Avatar = GetAvatarActorFromActorInfo();

		// Execute the Blueprint Native Event on the target object.
		IGCFInteractable::Execute_OnInteract(InteractionTarget, Avatar);
	}
}


bool UGCFGameplayAbility_Interact::ValidateInteractionTarget() const
{
	if (!IsValid(InteractionTarget)) {
		return false;
	}

	// Ensure the actor actually implements the interface.
	if (!InteractionTarget->Implements<UGCFInteractable>()) {
		return false;
	}

	// Coarse sanity check against forged TargetData (not a precise gameplay range; the client trace defines that).
	// Pivot-to-pivot on purpose: actor bounds can be inflated by large trigger volumes, which would defeat the check.
	if (MaxInteractionDistance > 0.0f) {
		const AActor* Avatar = GetAvatarActorFromActorInfo();
		if (!Avatar) {
			return false;
		}

		const double DistSq = FVector::DistSquared(Avatar->GetActorLocation(), InteractionTarget->GetActorLocation());
		if (DistSq > FMath::Square(static_cast<double>(MaxInteractionDistance))) {
			return false;
		}
	}

	return true;
}
