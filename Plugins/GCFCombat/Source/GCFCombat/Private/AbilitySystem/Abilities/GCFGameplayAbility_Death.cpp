// Copyright Epic Games, Inc. All Rights Reserved.

#include "AbilitySystem/Abilities/GCFGameplayAbility_Death.h"

#include "Common/GCFCombatGameplayTags.h"
#include "Common/GCFGameplayTags.h"
#include "Common/GCFLogChannels.h"
#include "AbilitySystem/GCFGameplayAbility.h"
#include "AbilitySystem/GCFAbilitySystemComponent.h"
#include "Actor/GCFHealthComponent.h"
#include UE_INLINE_GENERATED_CPP_BY_NAME(GCFGameplayAbility_Death)

UGCFGameplayAbility_Death::UGCFGameplayAbility_Death(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::ServerInitiated;

	bAutoStartDeath = true;

	if (HasAnyFlags(RF_ClassDefaultObject))
	{
		// Add the ability trigger tag as default to the CDO.
		FAbilityTriggerData TriggerData;
		TriggerData.TriggerTag = GCFCombatGameplayTags::GameplayEvent_Dead;
		TriggerData.TriggerSource = EGameplayAbilityTriggerSource::GameplayEvent;
		AbilityTriggers.Add(TriggerData);
	}
}

void UGCFGameplayAbility_Death::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	check(ActorInfo);

	UGCFAbilitySystemComponent* GCFASC = CastChecked<UGCFAbilitySystemComponent>(ActorInfo->AbilitySystemComponent.Get());

	FGameplayTagContainer AbilityTypesToIgnore;
	AbilityTypesToIgnore.AddTag(GCFGameplayTags::Ability_Behavior_SurvivesDeath);

	// Cancel all abilities and block others from starting.
	GCFASC->CancelAbilities(nullptr, &AbilityTypesToIgnore, this);

	SetCanBeCanceled(false);

	if (!ChangeActivationGroup(EGCFAbilityActivationGroup::Exclusive_Blocking))
	{
		UE_LOG(LogGCFAbilitySystem, Error, TEXT("UGCFGameplayAbility_Death::ActivateAbility: Ability [%s] failed to change activation group to blocking."), *GetName());
	}

	if (bAutoStartDeath)
	{
		StartDeath();
	}

	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);
}

void UGCFGameplayAbility_Death::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	check(ActorInfo);

	// Always try to finish the death when the ability ends in case the ability doesn't.
	// This won't do anything if the death hasn't been started.
	FinishDeath();

	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

void UGCFGameplayAbility_Death::StartDeath()
{
	if (UGCFHealthComponent* HealthComponent = UGCFHealthComponent::FindGCFHealthComponent(GetAvatarActorFromActorInfo())) {
		HealthComponent->StartDeath();
	}
}

void UGCFGameplayAbility_Death::FinishDeath()
{
	if (UGCFHealthComponent* HealthComponent = UGCFHealthComponent::FindGCFHealthComponent(GetAvatarActorFromActorInfo())) {
		HealthComponent->FinishDeath();
	}
}

