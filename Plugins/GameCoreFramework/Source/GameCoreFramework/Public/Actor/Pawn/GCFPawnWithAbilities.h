// Copyright Epic Games, Inc. All Rights Reserved.
// Portions Copyright (c) 2026 munimaru62o. All rights reserved.

#pragma once

#include "Actor/Pawn/GCFPawn.h"
#include "AbilitySystemInterface.h"
#include "GameplayTagAssetInterface.h"
#include "GameplayCueInterface.h"
#include "GCFPawnWithAbilities.generated.h"


class UGCFAbilitySystemComponent;

/**
 * @brief Base Pawn class that self-manages its Ability System Component (ASC).
 *
 * Designed for Non-Avatar actors that require GAS features but do not need
 * the complexity of ACharacter (Capsule/Walking Movement).
 *
 * [Use Cases]
 * - Drones / Flying Vehicles
 * - Turrets / Static Defenses
 * - Destructible Objects (add UGCFHealthComponent of the GCFCombat plugin)
 * - Simple AI Minions
 */
UCLASS()
class GAMECOREFRAMEWORK_API AGCFPawnWithAbilities : public AGCFPawn, public IAbilitySystemInterface, public IGameplayCueInterface
{
	GENERATED_BODY()

public:
	AGCFPawnWithAbilities(const FObjectInitializer& ObjectInitializer);

	//~IAbilitySystemInterface interface
	UFUNCTION(BlueprintCallable, Category = "GCF|Pawn")
	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;
	//~End of IAbilitySystemInterface interface

	//~IGameplayTagAssetInterface interface
	virtual void GetOwnedGameplayTags(FGameplayTagContainer& TagContainer) const override;
	virtual bool HasMatchingGameplayTag(FGameplayTag TagToCheck) const override;
	virtual bool HasAllMatchingGameplayTags(const FGameplayTagContainer& TagContainer) const override;
	virtual bool HasAnyMatchingGameplayTags(const FGameplayTagContainer& TagContainer) const override;
	//~End of IGameplayTagAssetInterface interface

protected:
	/** The Ability System Component owned by this pawn. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "GCF|Pawn")
	TObjectPtr<UGCFAbilitySystemComponent> AbilitySystemComponent;
};
