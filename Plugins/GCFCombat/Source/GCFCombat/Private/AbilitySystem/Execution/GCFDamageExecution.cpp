// Copyright Epic Games, Inc. All Rights Reserved.
// Portions Copyright (c) 2026 munimaru62o. All rights reserved.

#include "AbilitySystem/Execution/GCFDamageExecution.h"
#include "AbilitySystem/AttributeSet/GCFHealthAttributeSet.h"
#include "AbilitySystem/AttributeSet/GCFCombatAttributeSet.h"
#include "AbilitySystem/GCFAbilitySystemFunctionLibrary.h"

#include "Common/GCFCombatGameplayTags.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(GCFDamageExecution)


void UGCFDamageExecution::Execute_Implementation(const FGameplayEffectCustomExecutionParameters& ExecutionParams, FGameplayEffectCustomExecutionOutput& OutExecutionOutput) const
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

	const FGameplayTagContainer* SourceTags = Spec.CapturedSourceTags.GetAggregatedTags();
	const FGameplayTagContainer* TargetTags = Spec.CapturedTargetTags.GetAggregatedTags();

	// 2. Direct Attribute Access
	// A captured attribute would not work for the player's abilities, because the PlayerState has no combat attributes.
	float BaseDamage = 0.0f;
	if (AvatarASC) {
		// GetNumericAttribute automatically includes all active modifiers (buffs/debuffs)
		BaseDamage = AvatarASC->GetNumericAttribute(UGCFCombatAttributeSet::GetBaseDamageAttribute());
	}

	// 3. Handle SetByCaller (Standard practice for dynamic damage values)
	float DamageMultiplier = Spec.GetSetByCallerMagnitude(GCFCombatGameplayTags::SetByCaller_DamageMultiplier, true, 0.0f);

	// 4. Final Calculation
	float FinalDamage = FMath::Max(BaseDamage * DamageMultiplier, 0.0f);

	if (FinalDamage > 0.0f)
	{
		// Apply a damage modifier, this gets turned into - health on the target
		OutExecutionOutput.AddOutputModifier(FGameplayModifierEvaluatedData(UGCFHealthAttributeSet::GetDamageAttribute(), EGameplayModOp::Additive, FinalDamage));
	}
#endif // #if WITH_SERVER_CODE
}