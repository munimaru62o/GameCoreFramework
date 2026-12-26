// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "Components/GameFrameworkComponent.h"
#include "GameplayAbilitySpecHandle.h"
#include "GCFHealthComponent.generated.h"

class UGCFHealthComponent;

class UAbilitySystemComponent;
class UAttributeSet;
class UGCFHealthAttributeSet;
class UObject;
struct FFrame;
struct FGameplayEffectSpec;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FHealth_DeathEvent, AActor*, OwningActor);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_FourParams(FHealth_AttributeChanged, UGCFHealthComponent*, GCFHealthComponent, float, OldValue, float, NewValue, AActor*, Instigator);

/**
 * EDeathState
 *
 *	Defines current state of death.
 */
UENUM(BlueprintType)
enum class EDeathState : uint8
{
	NotDead = 0,
	DeathStarted,
	DeathFinished
};


/**
 * UGCFHealthComponent
 *
 *	An actor component used to handle anything related to health.
 *
 *	Add it to the class of an actor that has an ability system component, in Blueprint or in the C++ constructor.
 *	It adds the attribute sets to the actor. On pawns with UGCFPawnExtensionComponent it is initialized automatically;
 *	on other actors, call InitializeWithAbilitySystem. If the actor implements IGCFDeathHandler, it is told about its death.
 */
UCLASS(Blueprintable, Meta=(BlueprintSpawnableComponent))
class GAMECOREFRAMEWORK_API UGCFHealthComponent : public UGameFrameworkComponent
{
	GENERATED_BODY()

public:

	UGCFHealthComponent(const FObjectInitializer& ObjectInitializer);

	// Returns the health component if one exists on the specified actor.
	UFUNCTION(BlueprintPure, Category = "|Health")
	static UGCFHealthComponent* FindGCFHealthComponent(const AActor* Actor) { return (Actor ? Actor->FindComponentByClass<UGCFHealthComponent>() : nullptr); }

	// Initialize the component using an ability system component.
	UFUNCTION(BlueprintCallable, Category = "|Health")
	void InitializeWithAbilitySystem(UAbilitySystemComponent* InASC);

	// Uninitialize the component, clearing any references to the ability system.
	UFUNCTION(BlueprintCallable, Category = "|Health")
	void UninitializeFromAbilitySystem();

	// Returns the current health value.
	UFUNCTION(BlueprintCallable, Category = "|Health")
	float GetHealth() const;

	// Returns the current maximum health value.
	UFUNCTION(BlueprintCallable, Category = "|Health")
	float GetMaxHealth() const;

	// Returns the current health in the range [0.0, 1.0].
	UFUNCTION(BlueprintCallable, Category = "|Health")
	float GetHealthNormalized() const;

	UFUNCTION(BlueprintCallable, Category = "|Health")
	EDeathState GetDeathState() const { return DeathState; }

	UFUNCTION(BlueprintCallable, BlueprintPure = false, Category = "|Health", Meta = (ExpandBoolAsExecs = "ReturnValue"))
	bool IsDeadOrDying() const { return (DeathState > EDeathState::NotDead); }

	// Begins the death sequence for the owner.
	virtual void StartDeath();

	// Ends the death sequence for the owner.
	virtual void FinishDeath();

public:

	// Delegate fired when the health value has changed. This is called on the client but the instigator may not be valid
	UPROPERTY(BlueprintAssignable)
	FHealth_AttributeChanged OnHealthChanged;

	// Delegate fired when the max health value has changed. This is called on the client but the instigator may not be valid
	UPROPERTY(BlueprintAssignable)
	FHealth_AttributeChanged OnMaxHealthChanged;

	// Delegate fired when the death sequence has started.
	UPROPERTY(BlueprintAssignable)
	FHealth_DeathEvent OnDeathStarted;

	// Delegate fired when the death sequence has finished.
	UPROPERTY(BlueprintAssignable)
	FHealth_DeathEvent OnDeathFinished;

protected:

	virtual void InitializeComponent() override;
	virtual void OnUnregister() override;

	/** Creates the attribute sets on the owner and registers them with its ability system component. */
	void CreateAttributeSets();

	void HandleAbilitySystemInitialized();

	void ClearGameplayTags();

	virtual void HandleHealthChanged(AActor* DamageInstigator, AActor* DamageCauser, const FGameplayEffectSpec* DamageEffectSpec, float DamageMagnitude, float OldValue, float NewValue);
	virtual void HandleMaxHealthChanged(AActor* DamageInstigator, AActor* DamageCauser, const FGameplayEffectSpec* DamageEffectSpec, float DamageMagnitude, float OldValue, float NewValue);
	virtual void HandleOutOfHealth(AActor* DamageInstigator, AActor* DamageCauser, const FGameplayEffectSpec* DamageEffectSpec, float DamageMagnitude, float OldValue, float NewValue);

	UFUNCTION()
	virtual void OnRep_DeathState(EDeathState OldDeathState);

protected:

	/**
	 * Attribute sets that this component adds to the owner, unless the owner already has one of the same class.
	 * They are created on both the server and clients, so they must not be changed at runtime.
	 */
	UPROPERTY(EditDefaultsOnly, Category = "Health")
	TArray<TSubclassOf<UAttributeSet>> AttributeSets;

	// Ability system used by this component.
	UPROPERTY()
	TObjectPtr<UAbilitySystemComponent> AbilitySystemComponent;

	// Health set used by this component.
	UPROPERTY()
	TObjectPtr<const UGCFHealthAttributeSet> HealthSet;

	// Replicated state used to handle dying.
	UPROPERTY(ReplicatedUsing = OnRep_DeathState)
	EDeathState DeathState;
};
