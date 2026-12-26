// Copyright Epic Games, Inc. All Rights Reserved.

#include "AbilitySystem/Abilities/GCFGameplayAbility_RequestRespawn.h"

#include "Common/GCFGameplayTags.h"
#include "Messages/GCFGameplayMessages.h"
#include "AbilitySystem/GCFGameplayAbility.h"
#include "AbilitySystem/GCFAbilitySystemComponent.h"
#include "GameFramework/GameplayMessageSubsystem.h"
#include "GameFramework/PlayerState.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(GCFGameplayAbility_RequestRespawn)

UGCFGameplayAbility_RequestRespawn::UGCFGameplayAbility_RequestRespawn(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::ServerOnly;
}


bool UGCFGameplayAbility_RequestRespawn::CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags, const FGameplayTagContainer* TargetTags, FGameplayTagContainer* OptionalRelevantTags) const
{
	if (!Super::CanActivateAbility(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags)) {
		return false;
	}

	const APlayerState* PlayerState = Cast<APlayerState>(ActorInfo->OwnerActor.Get());
	if (!PlayerState) {
		return false;
	}

	if (const APawn* ControlledPawn = PlayerState->GetPawn()) {
		if (const IGameplayTagAssetInterface* TagInterface = Cast<IGameplayTagAssetInterface>(ControlledPawn)) {
			if (!TagInterface->HasMatchingGameplayTag(GCFGameplayTags::Status_Death_Dead)) {
				return false;
			}
		} else {
			return false;
		}
	}
	return true;
}


void UGCFGameplayAbility_RequestRespawn::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	check(ActorInfo);

	if (!HasAuthority(&ActivationInfo)) {
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	APlayerController* PC = ActorInfo->PlayerController.Get();
	if (!PC) {
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	UWorld* World = GetWorld();
	if (!World) {
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);

	UGameplayMessageSubsystem& MessageSubsystem = UGameplayMessageSubsystem::Get(World);
	{
		FGCFRespawnRequestMessage Message;
		Message.Controller = PC;
		MessageSubsystem.BroadcastMessage(GCFGameplayTags::Message_RequestRespawn, Message);
	}

	EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}
