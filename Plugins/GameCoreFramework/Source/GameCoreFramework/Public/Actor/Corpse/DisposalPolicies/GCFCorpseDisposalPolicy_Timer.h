// Copyright (c) 2026 munimaru62o. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Actor/Corpse/GCFCorpseDisposalPolicy.h"
#include "GCFCorpseDisposalPolicy_Timer.generated.h"

/**
 * @class UGCFCorpseDisposalPolicy_Timer
 *
 *	Destroys a corpse LifeTimeSeconds after it was registered, regardless of ownership.
 *	Works for both player and non-player (NPC) corpses. Suitable as the sole policy for
 *	NPC-heavy modes where corpses should simply fade away after a while.
 */
UCLASS(DisplayName = "Timer")
class GAMECOREFRAMEWORK_API UGCFCorpseDisposalPolicy_Timer : public UGCFCorpseDisposalPolicy
{
	GENERATED_BODY()

public:
	virtual void Tick(UGCFCorpseManagerComponent* Manager, float DeltaTime) override;
	virtual bool RequiresTick() const override { return true; }

protected:
	/** Seconds a corpse remains before being automatically destroyed. */
	UPROPERTY(EditAnywhere, Category = "Corpse", meta = (ClampMin = "0.0"))
	float LifeTimeSeconds = 10.0f;
};