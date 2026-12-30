// Copyright (c) 2026 munimaru62o. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "AbilitySystem/Abilities/GCFGameplayAbility_CameraMode.h"

#include "Common/GCFTypes.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(GCFGameplayAbility_CameraMode)

void UGCFGameplayAbility_CameraMode::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	if (!CommitAbility(Handle, ActorInfo, ActivationInfo)) {
		constexpr bool bReplicateEndAbility = true;
		constexpr bool bWasCancelled = true;
		EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
		return;
	}

	// The camera mode is removed when the ability ends.
	SetCameraMode(CameraModeRequest);

	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);
}

void UGCFGameplayAbility_CameraMode::InputPressed(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo)
{
	Super::InputPressed(Handle, ActorInfo, ActivationInfo);

	// The press that activates the ability does not arrive here.
	if (EndPolicy == EGCFCameraAbilityEndPolicy::OnInputPressed) {
		K2_EndAbility();
	}
}

void UGCFGameplayAbility_CameraMode::InputReleased(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo)
{
	Super::InputReleased(Handle, ActorInfo, ActivationInfo);

	if (EndPolicy == EGCFCameraAbilityEndPolicy::OnInputReleased) {
		K2_EndAbility();
	}
}
