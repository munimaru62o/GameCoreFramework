// Copyright (c) 2026 munimaru62o. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbilityTargetActor.h"
#include "GCFGameplayAbilityTargetActor_Interaction.generated.h"

/**
 * @brief Target actor that produces TargetData from the controller's current interaction focus.
 *
 * [Design]
 * Target selection is already performed periodically by UGCFInteractionComponent on the local
 * controller (camera-mode aware: screen center for TPS, cursor for TopDown, etc.).
 * This actor does not trace on its own; it simply packages the focused target into
 * an FGameplayAbilityTargetData_ActorArray so that UAbilityTask_WaitTargetData can
 * replicate it to the server through the standard GAS TargetData pipeline.
 *
 * - Produced on the locally controlled side only (ShouldProduceTargetDataOnServer = false).
 * - Not replicated; spawned only on the local machine.
 * - The server must validate the received target (see UGCFGameplayAbility_Interact).
 */
UCLASS(Blueprintable, NotPlaceable)
class GAMECOREFRAMEWORK_API AGCFGameplayAbilityTargetActor_Interaction : public AGameplayAbilityTargetActor
{
	GENERATED_BODY()

public:
	AGCFGameplayAbilityTargetActor_Interaction(const FObjectInitializer& ObjectInitializer);

	virtual bool IsConfirmTargetingAllowed() override;
	virtual void ConfirmTargetingAndContinue() override;

protected:
	/** Returns the actor currently focused by the PrimaryPC's UGCFInteractionComponent, if any. */
	AActor* ResolveFocusedTarget() const;
};
