// Copyright (c) 2026 munimaru62o. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "AbilitySystem/GCFGameplayAbility.h"
#include "Abilities/GameplayAbilityTargetTypes.h"
#include "GCFGameplayAbility_Interact.generated.h"

class AGameplayAbilityTargetActor;

/**
 * @brief Base Gameplay Ability for Interactions.
 *
 * [Workflow]
 * 1. Activated via Input Tag (e.g., 'InputTag.Ability.Player.Interact') or a Gameplay Event carrying a Target.
 * 2. Input-driven: the target is gathered by a TargetActor (default: AGCFGameplayAbilityTargetActor_Interaction)
 *    that reads the controller's UGCFInteractionComponent on the local machine.
 * 3. UAbilityTask_WaitTargetData replicates the target to the server via the standard GAS TargetData
 *    pipeline (no custom RPC). Host / standalone players produce the data locally without networking.
 * 4. The server validates the target (interface + distance) and executes the interaction exactly once.
 *    Clients never call OnInteract themselves.
 *
 * Event-driven activation (TriggerEventData->Target) skips the TargetActor; the server still validates.
 */
UCLASS(Abstract)
class GCFINTERACTION_API UGCFGameplayAbility_Interact : public UGCFGameplayAbility
{
	GENERATED_BODY()

public:
	UGCFGameplayAbility_Interact();

protected:
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;

	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;

	/** Starts UAbilityTask_WaitTargetData with TargetActorClass to gather (client) or receive (server) the target. */
	void StartWaitingForTargetData();

	/** Called when TargetData is available (locally produced, or replicated from the owning client on the server). */
	UFUNCTION()
	void OnTargetDataReady(const FGameplayAbilityTargetDataHandle& Data);

	/** Called when targeting was cancelled (locally or by the owning client). */
	UFUNCTION()
	void OnTargetDataCancelled(const FGameplayAbilityTargetDataHandle& Data);

	/**
	 * Server: validates InteractionTarget and executes the interaction.
	 * Client: does nothing but end the predicted ability (the server performs the interaction).
	 */
	void ProcessInteraction();

	/**
	 * Calls the 'OnInteract' interface function on the target actor.
	 * Should only be called with authority.
	 */
	UFUNCTION(BlueprintCallable, Category = "GCF|Interaction")
	void TriggerTargetInteraction();

	/**
	 * Checks if the target is valid, implements the interface, and is within range.
	 */
	UFUNCTION(BlueprintCallable, Category = "GCF|Interaction")
	bool ValidateInteractionTarget() const;

protected:
	/** TargetActor class used to gather the interaction target on the locally controlled side. */
	UPROPERTY(EditDefaultsOnly, Category = "GCF|Interaction")
	TSubclassOf<AGameplayAbilityTargetActor> TargetActorClass;

	/**
	 * Maximum pivot-to-pivot distance between the avatar and the target for the interaction to be accepted.
	 * A coarse server-side guard against forged TargetData, not a precise gameplay range
	 * (the client-side trace distance defines the actual reach).
	 * Keep it generous enough for large targets whose pivot is far from their edges (e.g., vehicles).
	 * 0 disables the check.
	 */
	UPROPERTY(EditDefaultsOnly, Category = "GCF|Interaction", meta = (ClampMin = "0.0", Units = "Centimeters"))
	float MaxInteractionDistance = 1000.0f;

	/** The actor we intend to interact with. Resolved during activation. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Interaction")
	TObjectPtr<AActor> InteractionTarget;
};
