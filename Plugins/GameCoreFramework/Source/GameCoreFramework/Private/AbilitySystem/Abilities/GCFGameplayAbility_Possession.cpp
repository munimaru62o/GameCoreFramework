// Copyright Epic Games, Inc. All Rights Reserved.

#include "AbilitySystem/Abilities/GCFGameplayAbility_Possession.h"

#include "GCFShared.h"
#include "AbilitySystem/GCFGameplayAbility.h"
#include "AbilitySystem/GCFAbilitySystemComponent.h"
#include UE_INLINE_GENERATED_CPP_BY_NAME(GCFGameplayAbility_Possession)

UGCFGameplayAbility_Possession::UGCFGameplayAbility_Possession(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::ServerOnly;
	bRetriggerInstancedAbility = true;

	if (HasAnyFlags(RF_ClassDefaultObject)) {
		FAbilityTriggerData TriggerData;
		TriggerData.TriggerTag = GCFGameplayTags::Ability_Possession_Activate;
		TriggerData.TriggerSource = EGameplayAbilityTriggerSource::GameplayEvent;
		AbilityTriggers.Add(TriggerData);
	}
}

void UGCFGameplayAbility_Possession::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	check(ActorInfo);

	if (!HasAuthority(&ActivationInfo)) {
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	APawn* TargetPawn = TriggerEventData ? Cast<APawn>(const_cast<AActor*>(TriggerEventData->Target.Get())) : nullptr;
	if (!TargetPawn || TargetPawn->IsPlayerControlled()) {
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	APawn* OriginalPawn = Cast<APawn>(ActorInfo->AvatarActor.Get());
	AController* OriginalController = OriginalPawn ? OriginalPawn->GetController() : nullptr;
	if (!OriginalController) {
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	SwapState.Capture(OriginalController, OriginalPawn, TargetPawn->GetController(), TargetPawn);
	
	TargetPawn->OnDestroyed.AddDynamic(this, &ThisClass::HandleTargetPawnDestroyed);
	OriginalController->Possess(TargetPawn);

	// EndAbility was already called if the target was destroyed during Possess (see HandleTargetPawnDestroyed).
	// Do not run the Blueprint's ActivateAbility event on an ability that has ended.
	if (!IsActive()) {
		return;
	}

	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);
}

void UGCFGameplayAbility_Possession::ReleasePossession()
{
	if (IsActive()) {
		EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, false);
	}
}

void UGCFGameplayAbility_Possession::HandleTargetPawnDestroyed(AActor* DestroyedActor)
{
	ReleasePossession();
}

void UGCFGameplayAbility_Possession::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	if (HasAuthority(&ActivationInfo) && SwapState.bIsValid) {
		APawn* Target = SwapState.TargetPawn.Get();
		if (Target) {
			Target->OnDestroyed.RemoveAll(this);
		}

		// The possession may have changed since the takeover. Restore each side only if nobody else would lose a pawn.
		if (AController* OriginalController = SwapState.InstigatorController.Get()) {
			// The controller has no pawn if the target was destroyed. Another pawn means that the player has moved on.
			const APawn* CurrentPawn = OriginalController->GetPawn();
			if (!CurrentPawn || CurrentPawn == Target) {
				APawn* OriginalPawn = SwapState.InstigatorOriginalPawn.Get();
				if (OriginalPawn && !OriginalPawn->GetController()) {
					OriginalController->Possess(OriginalPawn);
				} else {
					OriginalController->UnPossess();
				}
			}
		}

		if (AController* OriginalController = SwapState.TargetOriginalController.Get()) {
			if (Target && !Target->IsActorBeingDestroyed() && !Target->GetController()) {
				OriginalController->Possess(Target);
			}
		}

		SwapState.Reset();
	}

	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}


bool UGCFGameplayAbility_Possession::ShouldAbilityRespondToEvent(const FGameplayAbilityActorInfo* ActorInfo, const FGameplayEventData* Payload) const
{
	if (!Super::ShouldAbilityRespondToEvent(ActorInfo, Payload)) {
		return false;
	}

	const APawn* TargetPawn = Payload ? Cast<APawn>(const_cast<AActor*>(Payload->Target.Get())) : nullptr;
	if (!TargetPawn) {
		return false;
	}

	if (TargetPawn->IsPlayerControlled()) {
		return false;
	}

	return true;
}