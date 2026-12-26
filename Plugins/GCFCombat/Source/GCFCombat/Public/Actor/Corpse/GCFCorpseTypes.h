// Copyright (c) 2026 munimaru62o. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "CoreMinimal.h"
#include "GCFCorpseTypes.generated.h"

class APawn;
class APlayerState;

/**
 * @struct FGCFCorpseInfo
 *
 *	Runtime record of a registered corpse Pawn, tracked by UGCFCorpseManagerComponent.
 */
USTRUCT()
struct FGCFCorpseInfo
{
	GENERATED_BODY()

	/** The corpse Pawn actor. May become invalid if destroyed by some other means. */
	UPROPERTY()
	TWeakObjectPtr<APawn> CorpsePawn;

	/** The PlayerState that owned this Pawn at the time of death, if any (null for non-player Pawns). */
	UPROPERTY()
	TWeakObjectPtr<APlayerState> OwningPlayerState;

	/** World time (GetWorld()->GetTimeSeconds()) at which this corpse was registered. */
	UPROPERTY()
	double RegisteredTimeSeconds = 0.0;
};