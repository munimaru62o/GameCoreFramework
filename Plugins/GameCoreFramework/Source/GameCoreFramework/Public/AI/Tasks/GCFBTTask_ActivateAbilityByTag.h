// Copyright (c) 2026 munimaru62o. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTTaskNode.h"
#include "GameplayTagContainer.h"
#include "GCFBTTask_ActivateAbilityByTag.generated.h"

/**
 * UGCFBTTask_ActivateAbilityByTag
 *
 * Behavior Tree task node used to trigger Gameplay Abilities on an AI pawn.
 * It takes an abstract AI Action Tag (e.g., AI.Action.Attack) and resolves it into a specific Ability Tag via the ActionMappings defined in the pawn's UGCFPawnData.
 */
UCLASS()
class GAMECOREFRAMEWORK_API UGCFBTTask_ActivateAbilityByTag : public UBTTaskNode
{
	GENERATED_BODY()

public:
	UGCFBTTask_ActivateAbilityByTag();

	virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;

protected:
	// The abstract AI action to execute. This will be mapped to a specific ability tag by the pawn data.
	UPROPERTY(EditAnywhere, Category = "GCF|AI", meta = (Categories = "AI"))
	FGameplayTag ActionTag;
};