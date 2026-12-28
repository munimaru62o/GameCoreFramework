// Copyright (c) 2026 munimaru62o. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "CoreMinimal.h"

class UGameFrameworkComponentManager;
struct FComponentRequestHandle;

/**
 * Defines whether a binder keeps listening for GFCM extension events after it has resolved.
 */
enum class EGCFBinderLifetime : uint8
{
	/** Stops reacting to GFCM events once resolved (fast or slow path). For binders that hand off to another notifier or wait for a one-shot condition. */
	UntilResolved,

	/** Keeps reacting to GFCM events after resolving. For binders that must follow changes (e.g., possession changes). */
	Persistent,
};

/**
 *   Base class for managing the lifecycle of GameFrameworkComponentManager (GFCM) extension events.
 * * Features:
 * - RAII Pattern: Automatically unregisters the extension handler when this object is destroyed.
 * - Fast Path: Checks if the condition is already met (TryResolveImmediate) before registering a listener.
 * - Lifetime: Whether to keep listening after resolving is decided by EGCFBinderLifetime, not by the resolve result.
 *   The fast path and the slow path follow the same rule.
 * - Safety: Prevents pure virtual function calls during destruction by providing default implementations.
 *
 * [Contract]
 * Do not destroy or Deactivate a binder from inside its own callback (any delegate invoked while resolving).
 * The binder and the GFCM handler list are still in use at that point. An UntilResolved binder stops by itself,
 * so there is usually no need to reset it there; if it must be released, defer it (e.g., to the next tick).
 * Violations are detected by a check in Deactivate() when checks are enabled (DO_CHECK).
 */
class GAMECOREFRAMEWORK_API FGCFContextBinder
{
public:
	/**
	 * Destructor.
	 * Automatically calls Deactivate() to unregister from GFCM.
	 */
	virtual ~FGCFContextBinder() { Deactivate(); }

	/**
	 * Starts monitoring the target actor/class.
	 * 1. Tries to resolve immediately (Fast Path).
	 * 2. Registers an extension handler to GFCM (Slow Path), unless resolved with the UntilResolved lifetime.
	 */
	void Activate();

	/**
	 * Manually unregisters the extension handler and resets the resolved state.
	 * Called automatically by the destructor.
	 * Must not be called (directly or via destruction) from inside this binder's own callback.
	 */
	virtual void Deactivate();

protected:
	/**
	 * Constructor.
	 */
	FGCFContextBinder(UGameFrameworkComponentManager* InGFCM, const TSoftClassPtr<AActor>& InReceiverClass, EGCFBinderLifetime InLifetime);

	/**
	 * Checks if the condition is already met without waiting for an event.
	 * @return true if resolved. Whether monitoring continues is decided by the lifetime, not by this value.
	 */
	virtual bool TryResolveImmediate() { return false; }

	/**
	 * Resolves the condition based on the received actor and event.
	 * @return true if this event resolved the condition. Whether monitoring continues is decided by the lifetime.
	 * @note provided with an empty implementation to prevent "Pure Virtual Function Call" crashes
	 * if triggered during the destruction phase.
	 */
	virtual bool TryResolveEvent(AActor* Actor, FName EventName) { return false; };

	/**
	 * Internal callback invoked by the GameFrameworkComponentManager (GFCM).
	 * This serves as the target for the extension handler delegate registered via AddExtensionHandler.
	 *
	 * @param Actor     The actor instance associated with the extension event.
	 * @param EventName The specific event tag (e.g., "GameFeature.Player.Ready").
	 */
	virtual void HandleExtension(AActor* Actor, FName EventName);

	/** Marks the start / end of a callback, such as TryResolveImmediate / TryResolveEvent. No-op when checks are disabled. */
	void SetResolving(bool bValue)
	{
#if DO_CHECK
		bIsResolving = bValue;
#endif
	}

protected:
	TWeakObjectPtr<UGameFrameworkComponentManager> GFCM;
	TSoftClassPtr<AActor> ReceiverClass;
	TSharedPtr<FComponentRequestHandle> ExtensionHandle;

private:
	/** Whether to keep listening after resolving. Fixed per binder type. */
	EGCFBinderLifetime Lifetime;

	/** Set when an UntilResolved binder has resolved. Further events are ignored. */
	bool bCompleted = false;

#if DO_CHECK
	/** Debug only: true while resolving (including user callbacks). Used to detect destruction inside a callback. */
	bool bIsResolving = false;
#endif
};
