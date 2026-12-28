// Copyright (c) 2026 munimaru62o. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "System/Binder/GCFControllerPossessionBinder.h"

#include "GCFShared.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"
#include "Player/GCFControllerPossessionComponent.h"
#include "System/Lifecycle/GCFStateFunctionLibrary.h"


FGCFControllerPossessionBinder::FGCFControllerPossessionBinder(UGameFrameworkComponentManager * InGFCM, AController * InController, FGCFBooleanStateSignature && InDelegate)
	: FGCFContextBinder(InGFCM, nullptr, EGCFBinderLifetime::Persistent) // No extension events
	, Controller(InController)
	, Delegate(MoveTemp(InDelegate))
{};


void FGCFControllerPossessionBinder::Deactivate()
{
	PossessionHandle.Reset();
	Pawn.Reset();
	FGCFContextBinder::Deactivate();
}


bool FGCFControllerPossessionBinder::TryResolveImmediate()
{
	if (!PossessionHandle) {
		PossessionHandle = UGCFStateFunctionLibrary::BindPossessionScoped(
			Controller.Get(), FOnPossessedPawnChangedNative::FDelegate::CreateRaw(this, &FGCFControllerPossessionBinder::HandlePossessedPawnChanged));
		if (!PossessionHandle && Controller.IsValid()) {
			UE_LOG(LogGCFSystem, Warning, TEXT("FGCFControllerPossessionBinder: [%s] has no UGCFControllerPossessionComponent, so changes of its pawn are not reported."),
				   *GetNameSafe(Controller.Get()));
		}
	}
	return Pawn.IsValid();
}


void FGCFControllerPossessionBinder::HandlePossessedPawnChanged(APawn* OldPawn, APawn* NewPawn)
{
	// Another listener can switch pawns while the controller is still notifying. The newer change has been reported then.
	const UGCFControllerPossessionComponent* Tracker = UGCFControllerPossessionComponent::FindGCFControllerPossessionComponent(Controller.Get());
	if (!Tracker || Tracker->GetCurrentPawn() != NewPawn) {
		return;
	}

	// Also true if the pawn no longer exists.
	const bool bHadPawn = !Pawn.IsExplicitlyNull();
	if (NewPawn ? Pawn == NewPawn : !bHadPawn) {
		return; // Already reported
	}

	APawn* LostPawn = Pawn.Get();
	Pawn = NewPawn;

	SetResolving(true);
	if (bHadPawn) {
		Delegate.ExecuteIfBound(LostPawn, false);
	}
	if (NewPawn && Pawn == NewPawn) {
		Delegate.ExecuteIfBound(NewPawn, true);
	}
	SetResolving(false);
}
