// Copyright (c) 2026 munimaru62o. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "System/Binder/GCFContextBinder.h"
#include "System/Binder/GCFControllerPossessionBinder.h"
#include "System/Lifecycle/GCFStateTypes.h"

class UGameFrameworkComponentManager;
class FGCFDelegateHandle;
class AController;
class APawn;

/**
 * A dynamic binder that tracks the "Ready State" of whatever Pawn is currently possessed by a specific Controller.
 *
 * Mechanism (Chain Reaction):
 * 1. Follows the pawn of the controller with an FGCFControllerPossessionBinder. See there for what the controller needs.
 * 2. When a Pawn is possessed, it automatically creates a scoped binding to that Pawn's Ready State.
 * 3. When unpossessed (or swapped), it releases the old binding and reports the old pawn with EGCFPawnReadyState::None.
 *    The state of the pawn itself is not enough, because another player can already have the pawn.
 * - Persistent: keeps listening after resolving to follow later possession changes (e.g., respawn).
 *
 * Use Case:
 * - Essential for HUDs or Input Systems that need to initialize ONLY when the "Body" (Pawn) is fully ready,
 * but must survive through respawns or possessing another pawn.
 */
class GAMECOREFRAMEWORK_API FGCFPossessedPawnReadyStateBinder final : public FGCFContextBinder
{
public:
	/**
	 * Creates a binder that persists across pawn possession changes.
	 *
	 * @param InGFCM        The GameFrameworkComponentManager instance.
	 * @param InController  The controller to monitor.
	 * @param InDelegate    The callback executed when the CURRENT pawn's state changes.
	 * @param bAutoActivate If true, starts monitoring immediately.
	 */
	static TUniquePtr<FGCFPossessedPawnReadyStateBinder> CreateBinder(UGameFrameworkComponentManager* InGFCM, AController* InController, FGCFOnPawnReadyStateChangedNative::FDelegate&& InDelegate, bool bAutoActivate = true)
	{
		TUniquePtr<FGCFPossessedPawnReadyStateBinder> Binder (new FGCFPossessedPawnReadyStateBinder(InGFCM, InController, MoveTemp(InDelegate)));
		if (bAutoActivate) {
			Binder->Activate();
		}
		return Binder;
	}
private:
	FGCFPossessedPawnReadyStateBinder(UGameFrameworkComponentManager* InGFCM, AController* InController, FGCFOnPawnReadyStateChangedNative::FDelegate&& InDelegate);

	/** Stops listening to the controller and its pawn. */
	virtual void Deactivate() override;

	/**
	 * Starts listening to the controller. If it already has a pawn, binds to it.
	 * @return true if bound to the current pawn's ready state.
	 */
	virtual bool TryResolveImmediate() override;

	void HandlePossessionChanged(AActor* Actor, bool bPossessed);

private:
	TWeakObjectPtr<AController> Controller;

	/** The pawn whose ready state is followed. */
	TWeakObjectPtr<APawn> Pawn;

	/** RAII handle for the currently possessed pawn's ready state delegate. */
	TUniquePtr<FGCFDelegateHandle> TrackerHandle;

	FGCFOnPawnReadyStateChangedNative::FDelegate Delegate;

	/** Follows which pawn the controller has. */
	TUniquePtr<FGCFControllerPossessionBinder> PossessionBinder;
};
