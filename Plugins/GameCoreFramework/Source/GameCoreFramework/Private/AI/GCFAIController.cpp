// Copyright (c) 2026 munimaru62o. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "AI/GCFAIController.h"
#include "Actor/Data/GCFPawnData.h"
#include "Actor/GCFActorFunctionLibrary.h"
#include "BehaviorTree/BehaviorTree.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(GCFAIController)

AGCFAIController::AGCFAIController(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
}

void AGCFAIController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);

	if (!InPawn) {
		return;
	}

	if (const UGCFPawnData* PawnData = UGCFActorFunctionLibrary::GetPawnDataFromActor(InPawn)) {
		if (PawnData->BehaviorTree) {
			RunBehaviorTree(PawnData->BehaviorTree);
		}
	}
}

void AGCFAIController::OnUnPossess()
{
	UBehaviorTreeComponent* BTComp = Cast<UBehaviorTreeComponent>(BrainComponent);
	if (BTComp) {
		BTComp->StopTree();
	}

	Super::OnUnPossess();
}