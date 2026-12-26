// Copyright (c) 2026 munimaru62o. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Components/GameStateComponent.h"
#include "Actor/Corpse/GCFCorpseTypes.h"
#include "Messages/GCFMessageTypes.h"
#include "GCFCorpseManagerComponent.generated.h"

class APawn;
class APlayerState;
class UGCFCorpseDisposalPolicy;
struct FGCFCorpseCreatedMessage;
struct FGCFPlayerRespawningMessage;
struct FGameplayTag;

/**
 * @class UGCFCorpseManagerComponent
 *
 *	GameStateComponent responsible for tracking registered corpses (Pawn/PlayerState pairs)
 *	and delegating the decision of *when* to destroy them to a swappable UGCFCorpseDisposalPolicy.
 *
 *	Listens for:
 *	  - FGCFCorpseCreatedMessage    : broadcast when a Pawn finishes its death sequence.
 *	  - FGCFPlayerRespawningMessage : broadcast right before a player is restarted.
 *
 *	Not tied to player Pawns specifically; NPC corpses can be registered the same way as
 *	long as OwningPlayerState is left unset.
 *
 *	Server-only: all logic is guarded by GetOwner()->HasAuthority().
 */
UCLASS(Abstract)
class GAMECOREFRAMEWORK_API UGCFCorpseManagerComponent : public UGameStateComponent
{
	GENERATED_BODY()

public:
	UGCFCorpseManagerComponent(const FObjectInitializer& ObjectInitializer);

	/** UActorComponent */
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	/** ~UActorComponent */

	/** Destroys the given corpse Pawn and removes it from the tracked list. Safe to call with a stale/invalid pointer. */
	void DisposeCorpse(APawn* CorpsePawn);

	/** Read-only access for disposal policies that need to inspect currently tracked corpses. */
	const TArray<FGCFCorpseInfo>& GetActiveCorpses() const { return ActiveCorpses; }

protected:
	void OnCorpseCreatedMessage(FGameplayTag Channel, const FGCFCorpseCreatedMessage& Message);
	void OnPlayerRespawningMessage(FGameplayTag Channel, const FGCFPlayerRespawningMessage& Message);

protected:
	/**
	 * Strategy objects deciding when a corpse should be destroyed. Configure per-project/per-Experience.
	 * Multiple policies can coexist; use each policy's OwnershipFilter to scope it to a subset of
	 * corpses (e.g. one Timer policy for NPCs, one OnOwnerRespawn policy for players).
	 */
	UPROPERTY(EditDefaultsOnly, Instanced, Category = "Corpse")
	TArray<TObjectPtr<UGCFCorpseDisposalPolicy>> DisposalPolicies;

	UPROPERTY()
	TArray<FGCFCorpseInfo> ActiveCorpses;

	TUniquePtr<FGCFMessageSubscription> CorpseCreatedMessageHandle;
	TUniquePtr<FGCFMessageSubscription> PlayerRespawningMessageHandle;
};