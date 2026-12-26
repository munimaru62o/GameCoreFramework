// Copyright Epic Games, Inc. All Rights Reserved.
// Portions Copyright (c) 2026 munimaru62o. All rights reserved.

#pragma once

#include "GameplayEffectExecutionCalculation.h"
#include "GCFHealExecution.generated.h"


/**
 * Execution calculation used by Gameplay Effects to apply healing.
 *
 * Designed to support a Dual ASC architecture (where the "Soul" is on the PlayerState and the "Body" is on the Pawn). 
 * Standard attribute captures can fail if the combat attributes only reside on the Pawn's ASC.
 * This execution bypasses standard capture to directly read the BaseHeal attribute from the Avatar's ASC.
 * It then scales this value by a SetByCaller multiplier and outputs it to the Heal meta-attribute.
 */
UCLASS()
class GAMECOREFRAMEWORK_API UGCFHealExecution : public UGameplayEffectExecutionCalculation
{
	GENERATED_BODY()

protected:
	virtual void Execute_Implementation(const FGameplayEffectCustomExecutionParameters& ExecutionParams, FGameplayEffectCustomExecutionOutput& OutExecutionOutput) const override;
};
