// Copyright Epic Games, Inc. All Rights Reserved.

#include "AbilitySystem/AttributeSet/GCFHealthAttributeSet.h"
#include "GameplayEffectExtension.h"
#include "GameplayEffectTypes.h"
#include "Net/UnrealNetwork.h"


UGCFHealthAttributeSet::UGCFHealthAttributeSet()
	: bOutOfHealth(false)
{
}


void UGCFHealthAttributeSet::GetLifetimeReplicatedProps(TArray< FLifetimeProperty >& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME_CONDITION_NOTIFY(UGCFHealthAttributeSet, Health, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UGCFHealthAttributeSet, MaxHealth, COND_None, REPNOTIFY_Always);
}

void UGCFHealthAttributeSet::OnRep_Health(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UGCFHealthAttributeSet, Health, OldValue);

	// Call the change callback, but without an instigator
	// This could be changed to an explicit RPC in the future
	// These events on the client should not be changing attributes

	const float CurrentHealth = GetHealth();
	const float EstimatedMagnitude = CurrentHealth - OldValue.GetCurrentValue();

	OnHealthChanged.Broadcast(nullptr, nullptr, nullptr, EstimatedMagnitude, OldValue.GetCurrentValue(), CurrentHealth);

	if (!bOutOfHealth && CurrentHealth <= 0.0f) {
		OnOutOfHealth.Broadcast(nullptr, nullptr, nullptr, EstimatedMagnitude, OldValue.GetCurrentValue(), CurrentHealth);
	}

	bOutOfHealth = (CurrentHealth <= 0.0f);
}

void UGCFHealthAttributeSet::OnRep_MaxHealth(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UGCFHealthAttributeSet, MaxHealth, OldValue);

	// Call the change callback, but without an instigator
	// This could be changed to an explicit RPC in the future
	OnMaxHealthChanged.Broadcast(nullptr, nullptr, nullptr, GetMaxHealth() - OldValue.GetCurrentValue(), OldValue.GetCurrentValue(), GetMaxHealth());
}


void UGCFHealthAttributeSet::PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue)
{
	Super::PreAttributeChange(Attribute, NewValue);
	ClampAttribute(Attribute, NewValue);
}

void UGCFHealthAttributeSet::PreAttributeBaseChange(const FGameplayAttribute& Attribute, float& NewValue) const
{
	Super::PreAttributeBaseChange(Attribute, NewValue);
	ClampAttribute(Attribute, NewValue);
}


void UGCFHealthAttributeSet::PostAttributeChange(const FGameplayAttribute& Attribute, float OldValue, float NewValue)
{
	Super::PostAttributeChange(Attribute, OldValue, NewValue);

	if (Attribute == GetMaxHealthAttribute()) {
		// Clients receive the adjusted health, and are told by OnRep_MaxHealth and OnRep_Health.
		const AActor* OwningActor = GetOwningActor();
		if (!OwningActor || !OwningActor->HasAuthority()) {
			return;
		}

		const float OldHealth = GetHealth();
		if (OldValue <= 0.0f && OldHealth <= 0.0f) {
			// The maximum health was set for the first time. Do not check only the health, which is also 0 after the death.
			SetHealth(NewValue);
		}
		else if (OldHealth > NewValue) {
			// Adjust health so that it does not exceed maxhealth.
			UAbilitySystemComponent* ASC = GetOwningAbilitySystemComponent();
			check(ASC);
			ASC->ApplyModToAttribute(GetHealthAttribute(), EGameplayModOp::Override, NewValue);
		}

		if (NewValue != OldValue) {
			OnMaxHealthChanged.Broadcast(nullptr, nullptr, nullptr, NewValue - OldValue, OldValue, NewValue);
		}

		const float CurrentHealth = GetHealth();
		if (CurrentHealth != OldHealth) {
			OnHealthChanged.Broadcast(nullptr, nullptr, nullptr, CurrentHealth - OldHealth, OldHealth, CurrentHealth);
		}
	}
}


void UGCFHealthAttributeSet::PostGameplayEffectExecute(const FGameplayEffectModCallbackData& Data)
{
	Super::PostGameplayEffectExecute(Data);

	const FGameplayEffectContextHandle& EffectContext = Data.EffectSpec.GetEffectContext();
	AActor* Instigator = EffectContext.GetOriginalInstigator();
	AActor* Causer = EffectContext.GetEffectCauser();

	const float OldHealthValue = GetHealth();
	const float MaxHealthValue = GetMaxHealth();

	if (Data.EvaluatedData.Attribute == GetDamageAttribute()) {
		SetHealth(FMath::Clamp(GetHealth() - GetDamage(), 0.0f, GetMaxHealth()));
		SetDamage(0.0f);
	}
	else if (Data.EvaluatedData.Attribute == GetHealAttribute()) {
		SetHealth(FMath::Clamp(GetHealth() + GetHeal(), 0.0f, GetMaxHealth()));
		SetHeal(0.0f);
	}

	const float CurrentHealthValue = GetHealth();
	if (CurrentHealthValue != OldHealthValue) {
		OnHealthChanged.Broadcast(Instigator, Causer, &Data.EffectSpec, Data.EvaluatedData.Magnitude, OldHealthValue, CurrentHealthValue);
	}

	if (CurrentHealthValue <= 0.0f) {
		OnOutOfHealth.Broadcast(Instigator, Causer, &Data.EffectSpec, Data.EvaluatedData.Magnitude, OldHealthValue, CurrentHealthValue);
	}
}


void UGCFHealthAttributeSet::ClampAttribute(const FGameplayAttribute& Attribute, float& NewValue) const
{
	if (Attribute == GetHealthAttribute()) {
		// Do not allow health to go negative or above max health.
		NewValue = FMath::Clamp(NewValue, 0.0f, GetMaxHealth());
	} else if (Attribute == GetMaxHealthAttribute()) {
		// Max health must be greater  than 1.0f.
		NewValue = FMath::Max(NewValue, 1.0f);
	}
}