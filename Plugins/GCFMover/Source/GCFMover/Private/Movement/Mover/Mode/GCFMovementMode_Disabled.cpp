// Copyright (c) 2026 munimaru62o. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Movement/Mover/Mode/GCFMovementMode_Disabled.h"

#include "MoveLibrary/MovementUtils.h"
#include "MoveLibrary/MoverBlackboard.h"
#include "MoverComponent.h"
#include "MoverDataModelTypes.h"


const FName UGCFMovementMode_Disabled::ModeName(TEXT("Disabled"));

void UGCFMovementMode_Disabled::GenerateMove_Implementation(const FMoverSimContext& SimContext, const FMoverTickStartData& StartState, const FMoverTimeStep& TimeStep, UPARAM(ref) FProposedMove& OutProposedMove) const
{
	OutProposedMove = FProposedMove();
}


void UGCFMovementMode_Disabled::SimulationTick_Implementation(const FSimulationTickParams& Params, UPARAM(ref) FMoverTickEndData& OutputState)
{
	const FMoverDefaultSyncState* StartingSyncState = Params.StartState.SyncState.SyncStateCollection.FindDataByType<FMoverDefaultSyncState>();
	if (!StartingSyncState) {
		return;
	}

	// Keep following a moving base only while Mover still knows it. The previous mode forgets it when the pawn loses its collision,
	// and Mover triggers an ensure if the state still refers to it.
	const bool bHasBase = GetMoverComponent()->GetSimBlackboard()->Contains(CommonBlackboard::LastFoundDynamicMovementBase);

	// Stay in place, but clear the velocity of the previous mode. Otherwise the pawn keeps reporting it, for example to the animation.
	FMoverDefaultSyncState& OutputSyncState = OutputState.SyncState.SyncStateCollection.FindOrAddMutableDataByType<FMoverDefaultSyncState>();
	OutputSyncState.MoveDirectionIntent = FVector::ZeroVector;
	OutputSyncState.SetTransforms_WorldSpace(
		StartingSyncState->GetLocation_WorldSpace(),
		StartingSyncState->GetOrientation_WorldSpace(),
		FVector::ZeroVector,
		FVector::ZeroVector,
		bHasBase ? StartingSyncState->GetMovementBase() : nullptr,
		bHasBase ? StartingSyncState->GetMovementBaseBoneName() : NAME_None);

	if (USceneComponent* UpdatedComponent = UMovementUtils::GetMovingComponentSet(Params.SimContext).UpdatedComponent.Get()) {
		UpdatedComponent->ComponentVelocity = FVector::ZeroVector;
	}
}