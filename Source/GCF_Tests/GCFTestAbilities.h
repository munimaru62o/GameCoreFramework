// Copyright (c) 2026 munimaru62o. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "AbilitySystem/Abilities/GCFGameplayAbility_CameraMode.h"
#include "AbilitySystem/GCFGameplayAbility.h"
#include "GCFTestCameraModes.h"
#include "GCFTestAbilities.generated.h"

/** Stays active until it is ended, and lets the tests call the functions for the ability itself. */
UCLASS()
class UGCFTestAbility : public UGCFGameplayAbility
{
	GENERATED_BODY()

public:
	using UGCFGameplayAbility::ClearCameraMode;
	using UGCFGameplayAbility::SetCameraMode;

	void Finish() { K2_EndAbility(); }
};

/** Uses the test camera mode until the input is pressed again. */
UCLASS()
class UGCFTestAbility_CameraToggle : public UGCFGameplayAbility_CameraMode
{
	GENERATED_BODY()

public:
	UGCFTestAbility_CameraToggle() { CameraModeRequest.CameraMode = UGCFTestCameraMode::StaticClass(); }
};

/** Uses the test camera mode until the input is released. */
UCLASS()
class UGCFTestAbility_CameraHold : public UGCFTestAbility_CameraToggle
{
	GENERATED_BODY()

public:
	UGCFTestAbility_CameraHold() { EndPolicy = EGCFCameraAbilityEndPolicy::OnInputReleased; }
};
