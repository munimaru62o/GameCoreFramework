// Copyright Epic Games, Inc. All Rights Reserved.

#include "AbilitySystem/GCFAbilitySystemGlobals.h"
#include "AbilitySystem/GCFGameplayEffectContext.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(GCFAbilitySystemGlobals)

struct FGameplayEffectContext;

UGCFAbilitySystemGlobals::UGCFAbilitySystemGlobals(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
}

FGameplayEffectContext* UGCFAbilitySystemGlobals::AllocGameplayEffectContext() const
{
	return new FGCFGameplayEffectContext();
}

