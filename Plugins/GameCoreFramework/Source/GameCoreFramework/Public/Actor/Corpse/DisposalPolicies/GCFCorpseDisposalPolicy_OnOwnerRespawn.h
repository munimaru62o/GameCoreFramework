// Copyright (c) 2026 munimaru62o. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Actor/Corpse/GCFCorpseDisposalPolicy.h"
#include "GCFCorpseDisposalPolicy_OnOwnerRespawn.generated.h"

/**
 * @class UGCFCorpseDisposalPolicy_OnOwnerRespawn
 *
 *	Destroys a corpse as soon as its owning PlayerState respawns.
 *	Only meaningful for player-owned corpses; corpses without an OwningPlayerState
 *	(e.g. NPCs) are left untouched by this policy.
 */
UCLASS(DisplayName = "On Owner Respawn")
class GAMECOREFRAMEWORK_API UGCFCorpseDisposalPolicy_OnOwnerRespawn : public UGCFCorpseDisposalPolicy
{
	GENERATED_BODY()

public:
	virtual void OnOwnerRespawning(UGCFCorpseManagerComponent* Manager, APlayerState* PlayerState) override;
};