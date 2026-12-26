// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "AbilitySystem/GCFGameplayAbility.h"
#include "GCFGameplayAbility_Possession.generated.h"

class UObject;
struct FFrame;
struct FGameplayAbilityActorInfo;
struct FGameplayEventData;


/**
 * @struct FGCFPossessionSwapState
 *
 *	Bundles the information UGCFGameplayAbility_Possession needs to restore both sides
 *	of a possession swap once the ability ends.
 */
USTRUCT()
struct FGCFPossessionSwapState
{
	GENERATED_BODY()

	/** The Controller that initiated the takeover (i.e. whose Ability this is). */
	UPROPERTY()
	TWeakObjectPtr<AController> InstigatorController;

	/** The Pawn the instigator was possessing before the takeover. */
	UPROPERTY()
	TWeakObjectPtr<APawn> InstigatorOriginalPawn;

	/** The Controller the target Pawn was possessed by before the takeover (often an AIController). */
	UPROPERTY()
	TWeakObjectPtr<AController> TargetOriginalController;

	/** The Pawn being taken over. */
	UPROPERTY()
	TWeakObjectPtr<APawn> TargetPawn;

	/** True once Capture() has been called; guards against acting on a default-constructed/stale state. */
	UPROPERTY()
	bool bIsValid = false;

	void Capture(AController* InInstigatorController, APawn* InInstigatorOriginalPawn, AController* InTargetOriginalController, APawn* InTargetPawn)
	{
		InstigatorController = InInstigatorController;
		InstigatorOriginalPawn = InInstigatorOriginalPawn;
		TargetOriginalController = InTargetOriginalController;
		TargetPawn = InTargetPawn;
		bIsValid = true;
	}

	void Reset()
	{
		InstigatorController = nullptr;
		InstigatorOriginalPawn = nullptr;
		TargetOriginalController = nullptr;
		TargetPawn = nullptr;
		bIsValid = false;
	}
};

/**
 * UGCFGameplayAbility_Possession
 *
 *	Gameplay ability used to temporarily take control of another Pawn.
 *	Typically activated via a Gameplay Event (e.g., Ability.Possession.Activate) containing the target Pawn.
 *	It safely manages the transfer of the controller to the target, and automatically restores
 *	the original possession state (both for the instigator and the target) when the ability ends or the target is destroyed.
 */
UCLASS()
class GAMECOREFRAMEWORK_API UGCFGameplayAbility_Possession : public UGCFGameplayAbility
{
	GENERATED_BODY()

public:
	UGCFGameplayAbility_Possession(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

	UFUNCTION(BlueprintCallable, Category = "Ability")
	void ReleasePossession();

protected:
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;

	virtual bool ShouldAbilityRespondToEvent(const FGameplayAbilityActorInfo* ActorInfo, const FGameplayEventData* Payload) const;

	UFUNCTION()
	void HandleTargetPawnDestroyed(AActor* DestroyedActor);

protected:
	UPROPERTY()
	FGCFPossessionSwapState SwapState;
};