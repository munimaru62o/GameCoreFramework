// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "AbilitySystem/AttributeSet/GCFAttributeSet.h"
#include "AbilitySystemComponent.h"
#include "GCFHealthAttributeSet.generated.h"

struct FGameplayEffectSpec;
class AActor;


/**
 *
 */
UCLASS()
class GAMECOREFRAMEWORK_API UGCFHealthAttributeSet : public UGCFAttributeSet
{
	GENERATED_BODY()

public:
	UGCFHealthAttributeSet();

	ATTRIBUTE_ACCESSORS(UGCFHealthAttributeSet, Health);
	ATTRIBUTE_ACCESSORS(UGCFHealthAttributeSet, MaxHealth);
	ATTRIBUTE_ACCESSORS(UGCFHealthAttributeSet, Damage);
	ATTRIBUTE_ACCESSORS(UGCFHealthAttributeSet, Heal);

	// Delegate when health changes due to damage/healing, some information may be missing on the client
	mutable FGCFAttributeEvent OnHealthChanged;

	// Delegate when max health changes
	mutable FGCFAttributeEvent OnMaxHealthChanged;

	// Delegate to broadcast when the health attribute reaches zero
	mutable FGCFAttributeEvent OnOutOfHealth;

protected:
	UFUNCTION()
	void OnRep_Health(const FGameplayAttributeData& OldValue);

	UFUNCTION()
	void OnRep_MaxHealth(const FGameplayAttributeData& OldValue);

	virtual void GetLifetimeReplicatedProps(TArray< FLifetimeProperty >& OutLifetimeProps) const override;

	virtual void PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue) override;
	virtual void PreAttributeBaseChange(const FGameplayAttribute& Attribute, float& NewValue) const override;

	virtual void PostAttributeChange(const FGameplayAttribute& Attribute, float OldValue, float NewValue) override;
	virtual void PostGameplayEffectExecute(const struct FGameplayEffectModCallbackData& Data) override;

	void ClampAttribute(const FGameplayAttribute& Attribute, float& NewValue) const;

private:
	// Current health
	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_Health, Category = "GCF|Health", Meta = (HideFromModifiers, AllowPrivateAccess = true))
	FGameplayAttributeData Health;

	// Upper limit for health value
	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_MaxHealth, Category = "GCF|Health", Meta = (AllowPrivateAccess = true))
	FGameplayAttributeData MaxHealth;

	// Incoming healing. This is mapped directly to -Health
	UPROPERTY(BlueprintReadOnly, Category = "GCF|Health", Meta = (HideFromModifiers, AllowPrivateAccess = true))
	FGameplayAttributeData Damage;

	// Incoming healing. This is mapped directly to +Health
	UPROPERTY(BlueprintReadOnly, Category = "GCF|Health", Meta = (AllowPrivateAccess = true))
	FGameplayAttributeData Heal;

	bool bOutOfHealth;
};