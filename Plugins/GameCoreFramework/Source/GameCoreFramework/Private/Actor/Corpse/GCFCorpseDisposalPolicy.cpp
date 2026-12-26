// Copyright (c) 2026 munimaru62o. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Actor/Corpse/GCFCorpseDisposalPolicy.h"

#include "Actor/Corpse/GCFCorpseTypes.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(GCFCorpseDisposalPolicy)

bool UGCFCorpseDisposalPolicy::ShouldHandleCorpse(const FGCFCorpseInfo& Info) const
{
	switch (OwnershipFilter) {
		case EGCFCorpseOwnershipFilter::PlayerOwnedOnly:
			return Info.OwningPlayerState.IsValid();
		case EGCFCorpseOwnershipFilter::NonPlayerOwnedOnly:
			return !Info.OwningPlayerState.IsValid();
		case EGCFCorpseOwnershipFilter::Any:
		default:
			return true;
	}
}