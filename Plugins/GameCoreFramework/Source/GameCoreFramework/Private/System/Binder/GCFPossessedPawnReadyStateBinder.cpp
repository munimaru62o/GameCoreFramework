// Copyright (c) 2026 munimaru62o. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "System/Binder/GCFPossessedPawnReadyStateBinder.h"

#include "GCFShared.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/Controller.h"
#include "System/Lifecycle/GCFStateFunctionLibrary.h"


FGCFPossessedPawnReadyStateBinder::FGCFPossessedPawnReadyStateBinder(UGameFrameworkComponentManager* InGFCM, AController* InController, FGCFOnPawnReadyStateChangedNative::FDelegate&& InDelegate)
	: FGCFContextBinder(InGFCM, nullptr, EGCFBinderLifetime::Persistent) // No extension events
	, Controller(InController)
	, Delegate(MoveTemp(InDelegate))
{};


void FGCFPossessedPawnReadyStateBinder::Deactivate()
{
	PossessionBinder.Reset();
	TrackerHandle.Reset();
	Pawn.Reset();
	FGCFContextBinder::Deactivate();
}


bool FGCFPossessedPawnReadyStateBinder::TryResolveImmediate()
{
	if (!PossessionBinder) {
		PossessionBinder = FGCFControllerPossessionBinder::CreateBinder(
			GFCM.Get(), Controller.Get(), FGCFBooleanStateSignature::CreateRaw(this, &FGCFPossessedPawnReadyStateBinder::HandlePossessionChanged));
	}
	return TrackerHandle.IsValid();
}


void FGCFPossessedPawnReadyStateBinder::HandlePossessionChanged(AActor* Actor, bool bPossessed)
{
	APawn* ChangedPawn = Cast<APawn>(Actor);
	TrackerHandle.Reset();

	if (!bPossessed) {
		// The pawn is still possessed if another player has it, so its own state cannot tell that this controller lost it.
		Pawn.Reset();
		Delegate.ExecuteIfBound(FGCFPawnReadyStateSnapshot(ChangedPawn, EGCFPawnReadyState::None));
		return;
	}

	// Binding calls the delegate, which can switch pawns again. The handle of the newer pawn must be kept then.
	Pawn = ChangedPawn;
	TUniquePtr<FGCFDelegateHandle> NewHandle = UGCFStateFunctionLibrary::BindPawnReadyStateScoped(ChangedPawn, Delegate);
	if (Pawn == ChangedPawn) {
		TrackerHandle = MoveTemp(NewHandle);
	}
}
