// Copyright (c) 2026 munimaru62o. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "AI/Tasks/GCFBTTask_ActivateAbilityByTag.h"
#include "AIController.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystem/GCFAbilitySystemFunctionLibrary.h"
#include "Actor/GCFActorFunctionLibrary.h"
#include "Actor/Data/GCFPawnData.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(GCFBTTask_ActivateAbilityByTag)

UGCFBTTask_ActivateAbilityByTag::UGCFBTTask_ActivateAbilityByTag()
{
	NodeName = TEXT("GCF Execute AI Action");
}

EBTNodeResult::Type UGCFBTTask_ActivateAbilityByTag::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	AAIController* AIController = OwnerComp.GetAIOwner();
	if (!AIController) {
		return EBTNodeResult::Failed;
	}

	APawn* Pawn = AIController->GetPawn();
	if (!Pawn) {
		return EBTNodeResult::Failed;
	}

	UAbilitySystemComponent* ASC = UGCFAbilitySystemFunctionLibrary::GetAvatarAbilitySystemComponent(Pawn);
	if (!ASC) {
		return EBTNodeResult::Failed;
	}

	const UGCFPawnData* PawnData = UGCFActorFunctionLibrary::GetPawnDataFromActor(Pawn);
	if (!PawnData) {
		return EBTNodeResult::Failed;
	}

	FGameplayTag AbilityTag = PawnData->GetAbilityTagForAction(ActionTag);

	if (AbilityTag.IsValid()) {
		bool bSuccess = ASC->TryActivateAbilitiesByTag(FGameplayTagContainer(AbilityTag));
		return bSuccess ? EBTNodeResult::Succeeded : EBTNodeResult::Failed;
	}
	return EBTNodeResult::Failed;
}