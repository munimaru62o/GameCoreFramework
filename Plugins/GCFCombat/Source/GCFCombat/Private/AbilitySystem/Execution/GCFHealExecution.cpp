// Copyright Epic Games, Inc. All Rights Reserved.
// Portions Copyright (c) 2026 munimaru62o. All rights reserved.

#include "AbilitySystem/Execution/GCFHealExecution.h"
#include "AbilitySystem/AttributeSet/GCFHealthAttributeSet.h"
#include "AbilitySystem/AttributeSet/GCFCombatAttributeSet.h"
#include "AbilitySystem/GCFAbilitySystemFunctionLibrary.h"

#include "Common/GCFCombatGameplayTags.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(GCFHealExecution)


void UGCFHealExecution::Execute_Implementation(const FGameplayEffectCustomExecutionParameters& ExecutionParams, FGameplayEffectCustomExecutionOutput& OutExecutionOutput) const
{
#if WITH_SERVER_CODE
	const FGameplayEffectSpec& Spec = ExecutionParams.GetOwningSpec();

	UAbilitySystemComponent* SourceASC = ExecutionParams.GetSourceAbilitySystemComponent();
	UAbilitySystemComponent* TargetASC = ExecutionParams.GetTargetAbilitySystemComponent();
	if (!SourceASC || !TargetASC) return;

	// 1. Get the ASC of the source Pawn. The source is the Pawn's own ASC for its abilities, or the ASC of the
	// PlayerState (whose avatar is the Pawn) for the player's abilities.
	AActor* SourceAvatar = SourceASC->GetAvatarActor();
	UAbilitySystemComponent* AvatarASC = UGCFAbilitySystemFunctionLibrary::GetAvatarAbilitySystemComponent(SourceAvatar);

	// 2. Direct Attribute Access
	// A captured attribute would not work for the player's abilities, because the PlayerState has no combat attributes.
	float BaseHeal = 0.0f;
	if (AvatarASC) {
		// GetNumericAttribute automatically includes all active modifiers (buffs/debuffs)
		BaseHeal = AvatarASC->GetNumericAttribute(UGCFCombatAttributeSet::GetBaseHealAttribute());
	}
	// 3. Handle SetByCaller (Standard practice for dynamic damage values)
	float HealMultiplier = Spec.GetSetByCallerMagnitude(GCFCombatGameplayTags::SetByCaller_HealMultiplier, true, 0.0f);

	// 4. Final Calculation
	float FinalHeal = FMath::Max(BaseHeal * HealMultiplier, 0.0f);

	if (FinalHeal > 0.0f)
	{
		// Apply a healing modifier, this gets turned into + health on the target
		OutExecutionOutput.AddOutputModifier(FGameplayModifierEvaluatedData(UGCFHealthAttributeSet::GetHealAttribute(), EGameplayModOp::Additive, FinalHeal));
	}
#endif // #if WITH_SERVER_CODE
}

