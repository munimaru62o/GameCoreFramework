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
	APawn* Pawn = Cast<APawn>(Actor);
	TrackerHandle.Reset();

	if (bPossessed) {
		TrackerHandle = UGCFStateFunctionLibrary::BindPawnReadyStateScoped(Pawn, Delegate);
	} else {
		Delegate.ExecuteIfBound(FGCFPawnReadyStateSnapshot(Pawn, EGCFPawnReadyState::None));
	}
}
