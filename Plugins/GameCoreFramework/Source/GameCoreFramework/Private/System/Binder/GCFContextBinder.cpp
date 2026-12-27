// Copyright (c) 2026 munimaru62o. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "System/Binder/GCFContextBinder.h"
#include "GCFShared.h"
#include "Components/GameFrameworkComponentManager.h"


FGCFContextBinder::FGCFContextBinder(UGameFrameworkComponentManager * InGFCM, const TSoftClassPtr<AActor>&InReceiverClass, EGCFBinderLifetime InLifetime)
	: GFCM(InGFCM)
	, ReceiverClass(InReceiverClass)
	, Lifetime(InLifetime)
{}


void FGCFContextBinder::Activate()
{
	if (ExtensionHandle.IsValid() || bCompleted) {
		return;
	}

	// 1. Fast Path: Resolve against the current state.
	SetResolving(true);
	const bool bResolved = TryResolveImmediate();
	SetResolving(false);

	if (bResolved && Lifetime == EGCFBinderLifetime::UntilResolved) {
		bCompleted = true;
		return;
	}

	// 2. Slow Path: Register an extension handler with the GFCM and wait for the event.
	// Persistent binders always get here, even when the fast path resolved, to follow later changes.
	if (GFCM.IsValid() && !ReceiverClass.IsNull()) {
		ExtensionHandle = GFCM->AddExtensionHandler(
			ReceiverClass,
			UGameFrameworkComponentManager::FExtensionHandlerDelegate::CreateRaw(this, &FGCFContextBinder::HandleExtension)
		);
	}
}


void FGCFContextBinder::Deactivate()
{
#if DO_CHECK
	checkf(!bIsResolving, TEXT("FGCFContextBinder was destroyed or deactivated inside its own callback. This is not supported; defer the release instead."));
#endif

	ExtensionHandle.Reset();
	bCompleted = false;
}


void FGCFContextBinder::HandleExtension(AActor* Actor, FName EventName)
{
	if (!Actor || bCompleted) {
		return;
	}

	SetResolving(true);
	const bool bResolved = TryResolveEvent(Actor, EventName);
	SetResolving(false);

	if (bResolved && Lifetime == EGCFBinderLifetime::UntilResolved) {
		// Stop reacting, but keep the handle until Deactivate / destruction:
		// unregistering from inside the GFCM callback would modify the handler list while it is being dispatched.
		bCompleted = true;
	}
}