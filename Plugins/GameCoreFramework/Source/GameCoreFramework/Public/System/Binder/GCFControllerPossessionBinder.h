// Copyright (c) 2026 munimaru62o. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "GCFShared.h"
#include "System/Binder/GCFContextBinder.h"

class UGameFrameworkComponentManager;
class AController;
class APawn;

/**
 * A specialized binder that monitors possession changes for a specific Controller.
 *
 * Mechanism:
 * - It listens to the UGCFControllerPossessionComponent of the controller, which AGCFPlayerController has.
 *   Without that component, the delegate is never called, and a warning is logged.
 * - It does not use the possession events of the pawns. Those describe the pawn, which another player can already have
 *   when this controller loses it.
 *
 * It only tells which pawn the controller has. To also know if that pawn is ready, use FGCFPossessedPawnReadyStateBinder.
 *
 * Use Case:
 * - Useful for initializing UI or camera systems that need to react whenever the player's "Body" changes.
 * - Fires 'true' when the specific controller possesses a pawn.
 * - Fires 'false' when the specific controller unpossesses its pawn.
 * - When the controller switches pawns, it fires 'false' for the old pawn first, then 'true' for the new one.
 * - Persistent: keeps listening after resolving to follow later possession changes (e.g., respawn).
 */
class GAMECOREFRAMEWORK_API FGCFControllerPossessionBinder final : public FGCFContextBinder
{
public:
	/**
	 * Creates and activates a binder to track possession for the given controller.
	 *
	 * @param InGFCM        The GameFrameworkComponentManager instance.
	 * @param InController  The controller to monitor.
	 * @param InDelegate    The callback to execute on possession change (true=Possessed, false=Unpossessed). The actor is null if the old pawn no longer exists.
	 * @param bAutoActivate If true, starts monitoring immediately.
	 */
	static TUniquePtr<FGCFControllerPossessionBinder> CreateBinder(UGameFrameworkComponentManager* InGFCM, AController* InController, FGCFBooleanStateSignature&& InDelegate, bool bAutoActivate = true)
	{
		TUniquePtr<FGCFControllerPossessionBinder> Binder(new FGCFControllerPossessionBinder(InGFCM, InController, MoveTemp(InDelegate)));
		if (bAutoActivate) {
			Binder->Activate();
		}
		return Binder;
	}

	/** Stops listening to the controller. */
	virtual void Deactivate() override;

private:
	FGCFControllerPossessionBinder(UGameFrameworkComponentManager* InGFCM, AController* InController, FGCFBooleanStateSignature&& InDelegate);

	/**
	 * Starts listening to the controller.
	 * Fires 'true' immediately if it already has a pawn, because possession changes are not replayed.
	 * @return true if the controller already has a pawn.
	 */
	virtual bool TryResolveImmediate() override;

	/** True if this is the pawn that the controller has now. Pass null to check that it has none. */
	bool IsCurrentPawn(const APawn* InPawn) const;

	void HandlePossessedPawnChanged(APawn* OldPawn, APawn* NewPawn);

private:
	/** The pawn that was reported last. */
	TWeakObjectPtr<APawn> Pawn;

	/** The target controller to monitor. */
	TWeakObjectPtr<AController> Controller;

	/** Callback delegate. */
	FGCFBooleanStateSignature Delegate;

	/** RAII handle for the possession changes of the controller. */
	TUniquePtr<FGCFDelegateHandle> PossessionHandle;
};
