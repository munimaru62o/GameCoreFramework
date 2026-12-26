// Copyright (c) 2026 munimaru62o. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "GCFCorpseDisposalPolicy.generated.h"

class APlayerState;
class UGCFCorpseManagerComponent;
struct FGCFCorpseInfo;

/**
 * @enum EGCFCorpseOwnershipFilter
 *
 *	Scopes a UGCFCorpseDisposalPolicy instance to a subset of corpses based on ownership,
 *	so multiple policies can coexist on the same UGCFCorpseManagerComponent
 *	(e.g. Timer for NPC corpses, OnOwnerRespawn for player corpses).
 */
UENUM(BlueprintType)
enum class EGCFCorpseOwnershipFilter : uint8
{
	/** This policy handles every corpse, regardless of ownership. */
	Any,
	/** This policy only handles corpses with a valid OwningPlayerState. */
	PlayerOwnedOnly,
	/** This policy only handles corpses without an OwningPlayerState (e.g. NPCs). */
	NonPlayerOwnedOnly
};

/**
 * @class UGCFCorpseDisposalPolicy
 *
 *	Abstract strategy object that decides *when* a registered corpse should be destroyed.
 *	Add one or more concrete subclass instances to UGCFCorpseManagerComponent::DisposalPolicies
 *	to control disposal behavior per-project (or per-Experience) without touching Manager code.
 *
 *	Multiple policies can be active at once; use OwnershipFilter (or override
 *	ShouldHandleCorpse for custom criteria) to scope each policy to the corpses it should
 *	act on, so e.g. NPC corpses and player corpses can be governed by different policies
 *	within the same Manager.
 *
 *	Concrete subclasses only need to override the callbacks relevant to their strategy
 *	(e.g. a timer-based policy only needs Tick(), a respawn-based policy only needs
 *	OnOwnerRespawning()).
 */
UCLASS(Abstract, EditInlineNew, DefaultToInstanced)
class GAMECOREFRAMEWORK_API UGCFCorpseDisposalPolicy : public UObject
{
	GENERATED_BODY()

public:
	/** Returns whether this policy is responsible for the given corpse. Checked by the Manager
	 *  (and by policies themselves when scanning GetActiveCorpses()) before acting on a corpse. */
	virtual bool ShouldHandleCorpse(const FGCFCorpseInfo& Info) const;

	/** Called by the Manager right after a corpse has been registered, if ShouldHandleCorpse() returns true. */
	virtual void OnCorpseRegistered(UGCFCorpseManagerComponent* Manager, const FGCFCorpseInfo& Info) {}

	/** Called by the Manager when the owning PlayerState of a corpse is about to respawn. */
	virtual void OnOwnerRespawning(UGCFCorpseManagerComponent* Manager, APlayerState* PlayerState) {}

	/** Called every frame by the Manager's TickComponent, only while the Manager has any active corpses. */
	virtual void Tick(UGCFCorpseManagerComponent* Manager, float DeltaTime) {}

	/** Whether this policy needs per-frame Tick() calls. Override to return true for time-based policies. */
	virtual bool RequiresTick() const { return false; }

protected:
	/** Restricts which corpses this policy instance applies to. Configurable per-instance in the Details panel. */
	UPROPERTY(EditAnywhere, Category = "Corpse")
	EGCFCorpseOwnershipFilter OwnershipFilter = EGCFCorpseOwnershipFilter::Any;
};