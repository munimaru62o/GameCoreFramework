// Copyright (c) 2026 munimaru62o. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Movement/Mover/Mode/GCFMovementMode_Disabled.h"


const FName UGCFMovementMode_Disabled::ModeName(TEXT("Disabled"));

void UGCFMovementMode_Disabled::GenerateMove_Implementation(const FMoverSimContext& SimContext, const FMoverTickStartData& StartState, const FMoverTimeStep& TimeStep, UPARAM(ref) FProposedMove& OutProposedMove) const
{
	OutProposedMove = FProposedMove();
}


void UGCFMovementMode_Disabled::SimulationTick_Implementation(const FSimulationTickParams& Params, UPARAM(ref) FMoverTickEndData& OutputState)
{
	//OutputState.Velocity = FVector::ZeroVector;
	//OutputState.MoveDirection = FVector::ZeroVector;
	//OutputState.Location = StartState.SyncState.Location;
}