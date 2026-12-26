// Copyright (c) 2026 munimaru62o. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "UObject/Interface.h"
#include "GCFDeathHandler.generated.h"

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UGCFDeathHandler : public UInterface
{
	GENERATED_BODY()
};

/**
 * Implemented by actors that react to their own death, such as pawns that stop moving.
 * The health component of the GCFCombat plugin calls this on its owner, so the actor does not need to know about health.
 */
class GAMECOREFRAMEWORK_API IGCFDeathHandler
{
	GENERATED_BODY()

public:
	/** Called when the death sequence starts, on the server and on clients. */
	virtual void OnDeathStarted(AActor* OwningActor) = 0;

	/** Called when the death sequence ends, on the server and on clients. */
	virtual void OnDeathFinished(AActor* OwningActor) = 0;
};
