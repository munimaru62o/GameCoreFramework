// Copyright (c) 2026 munimaru62o. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "GCFAIController.generated.h"

class APawn;
class AController;

/**
 * AGCFAIController
 *
 * Base AI Controller used by AI-controlled pawns within the framework.
 * It automatically retrieves and executes the Behavior Tree defined in the Pawn's data asset upon possession.
 */
UCLASS()
class GAMECOREFRAMEWORK_API AGCFAIController : public AAIController
{
	GENERATED_BODY()

public:
	AGCFAIController(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

protected:
	virtual void OnPossess(APawn* InPawn) override;
	virtual void OnUnPossess() override;
};