// Copyright (c) 2026 munimaru62o. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "AbilitySystem/GCFGameplayAbility.h"
#include "GCFGameplayAbility_CameraMode.generated.h"

/** Defines which input ends the ability. */
UENUM(BlueprintType)
enum class EGCFCameraAbilityEndPolicy : uint8
{
	// Ends when the input is pressed again.
	OnInputPressed,

	// Ends when the input is released, for example to aim while a key is held.
	OnInputReleased
};

/**
 * UGCFGameplayAbility_CameraMode
 *
 *	Uses a camera mode while it is active. To use it, derive a Blueprint and set the properties. No graph is needed.
 */
UCLASS(Abstract)
class GAMECOREFRAMEWORK_API UGCFGameplayAbility_CameraMode : public UGCFGameplayAbility
{
	GENERATED_BODY()

protected:
	//~UGameplayAbility interface
	/** Also commits the cost and the cooldown, if there are any. */
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	virtual void InputPressed(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo) override;
	virtual void InputReleased(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo) override;
	//~End of UGameplayAbility interface

	// The camera mode to use.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "GCF|Camera")
	FGCFCameraModeRequest CameraModeRequest;

	// Defines which input ends the ability.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "GCF|Camera")
	EGCFCameraAbilityEndPolicy EndPolicy = EGCFCameraAbilityEndPolicy::OnInputPressed;
};
