// Copyright (c) 2026 munimaru62o. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Actor/Corpse/DisposalPolicies/GCFCorpseDisposalPolicy_OnOwnerRespawn.h"

#include "Actor/Corpse/GCFCorpseManagerComponent.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerState.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(GCFCorpseDisposalPolicy_OnOwnerRespawn)

void UGCFCorpseDisposalPolicy_OnOwnerRespawn::OnOwnerRespawning(UGCFCorpseManagerComponent* Manager, APlayerState* PlayerState)
{
	if (!Manager || !PlayerState) {
		return;
	}

	// Collect matches first: Manager->DisposeCorpse() mutates the array returned by
	// GetActiveCorpses(), so we must not remove elements while iterating over it directly.
	TArray<APawn*> CorpsesToDispose;
	for (const FGCFCorpseInfo& Info : Manager->GetActiveCorpses()) {
		if (ShouldHandleCorpse(Info) && Info.OwningPlayerState.Get() == PlayerState) {
			if (APawn* Corpse = Info.CorpsePawn.Get()) {
				CorpsesToDispose.Add(Corpse);
			}
		}
	}

	for (APawn* Corpse : CorpsesToDispose) {
		Manager->DisposeCorpse(Corpse);
	}
}