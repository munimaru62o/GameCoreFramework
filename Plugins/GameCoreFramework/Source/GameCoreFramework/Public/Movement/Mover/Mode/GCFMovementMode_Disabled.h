// Copyright (c) 2026 munimaru62o. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "CoreMinimal.h"
#include "MovementMode.h"
#include "GCFMovementMode_Disabled.generated.h"


UCLASS()
class UGCFMovementMode_Disabled : public UBaseMovementMode
{
	GENERATED_BODY()
public:
	static const FName ModeName;
	virtual void GenerateMove_Implementation(const FMoverSimContext& SimContext, const FMoverTickStartData& StartState, const FMoverTimeStep& TimeStep, UPARAM(ref) FProposedMove& OutProposedMove) const;
	virtual void SimulationTick_Implementation(const FSimulationTickParams& Params, UPARAM(ref) FMoverTickEndData& OutputState) override;
};