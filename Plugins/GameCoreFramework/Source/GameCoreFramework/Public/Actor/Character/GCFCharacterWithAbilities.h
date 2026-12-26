// Copyright Epic Games, Inc. All Rights Reserved.
// Portions Copyright (c) 2026 munimaru62o. All rights reserved.

#pragma once

#include "Actor/Character/GCFCharacter.h"
#include "AbilitySystemInterface.h"
#include "GameplayCueInterface.h"
#include "GameplayTagAssetInterface.h"
#include "GCFCharacterWithAbilities.generated.h"


class UGCFAbilitySystemComponent;
class UGCFPawnInputBridgeComponent;

/**
 * @brief Base character class that self-manages its Ability System Component (ASC).
 *
 * Unlike standard player characters that rely on PlayerState for ASC persistence,
 * this class owns the ASC directly.
 *
 * [Use Cases]
 * - AI Characters (Mobs, Bosses, NPCs)
 * - Summons / Minions
 * - Vehicles or dynamic objects with health/abilities
 */
UCLASS()
class GAMECOREFRAMEWORK_API AGCFCharacterWithAbilities : public AGCFCharacter, public IAbilitySystemInterface, public IGameplayTagAssetInterface, public IGameplayCueInterface
{
	GENERATED_BODY()

public:
	AGCFCharacterWithAbilities(const FObjectInitializer& ObjectInitializer);

	//~IAbilitySystemInterface interface
	UFUNCTION(BlueprintCallable, Category = "GCF|Character")
	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;
	//~End of IAbilitySystemInterface interface

	//~IGameplayTagAssetInterface interface
	virtual void GetOwnedGameplayTags(FGameplayTagContainer& TagContainer) const override;
	virtual bool HasMatchingGameplayTag(FGameplayTag TagToCheck) const override;
	virtual bool HasAllMatchingGameplayTags(const FGameplayTagContainer& TagContainer) const override;
	virtual bool HasAnyMatchingGameplayTags(const FGameplayTagContainer& TagContainer) const override;
	//~End of IGameplayTagAssetInterface interface

protected:
	virtual void OnAbilitySystemInitialized();
	virtual void OnAbilitySystemUninitialized();

	void InitializeGameplayTags();

	void UninitAndDestroy();

	void SetMovementModeTag(EMovementMode MovementMode, uint8 CustomMovementMode, bool bTagEnabled);
	virtual void OnMovementModeChanged(EMovementMode PrevMovementMode, uint8 PreviousCustomMode) override;

	virtual void OnStartCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust) override;
	virtual void OnEndCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust) override;

	virtual bool CanJumpInternal_Implementation() const;

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "GCF|Character")
	TObjectPtr<UGCFAbilitySystemComponent> AbilitySystemComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "GCF|Character")
	TObjectPtr<UGCFPawnInputBridgeComponent> PawnInputBridgeComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "GCF|Character", Meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UGCFHealthComponent> HealthComponent;

	// Health attribute set used by this actor.
	UPROPERTY()
	TObjectPtr<const class UGCFHealthAttributeSet> HealthSet;
	// Combat attribute set used by this actor.
	UPROPERTY()
	TObjectPtr<const class UGCFCombatAttributeSet> CombatSet;
};
