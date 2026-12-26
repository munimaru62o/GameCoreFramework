// Copyright (c) 2026 munimaru62o. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Actor/Corpse/DisposalPolicies/GCFCorpseDisposalPolicy_Timer.h"

#include "Actor/Corpse/GCFCorpseManagerComponent.h"
#include "GameFramework/Pawn.h"
#include "Engine/World.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(GCFCorpseDisposalPolicy_Timer)

void UGCFCorpseDisposalPolicy_Timer::Tick(UGCFCorpseManagerComponent* Manager, float DeltaTime)
{
	if (!Manager) {
		return;
	}

	const UWorld* World = Manager->GetWorld();
	if (!World) {
		return;
	}

	const double Now = World->GetTimeSeconds();

	// Collect expired corpses first: Manager->DisposeCorpse() mutates the array returned by
	// GetActiveCorpses(), so we must not remove elements while iterating over it directly.
	TArray<APawn*> ExpiredCorpses;
	for (const FGCFCorpseInfo& Info : Manager->GetActiveCorpses()) {
		if (ShouldHandleCorpse(Info) && (Now - Info.RegisteredTimeSeconds) >= LifeTimeSeconds) {
			if (APawn* Corpse = Info.CorpsePawn.Get()) {
				ExpiredCorpses.Add(Corpse);
			}
		}
	}

	for (APawn* Corpse : ExpiredCorpses) {
		Manager->DisposeCorpse(Corpse);
	}
}