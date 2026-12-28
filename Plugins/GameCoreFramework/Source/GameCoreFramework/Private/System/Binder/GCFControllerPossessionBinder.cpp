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
	const UGCFControllerPossessionComponent* Tracker = UGCFControllerPossessionComponent::FindGCFControllerPossessionComponent(Controller.Get());
	return Tracker && Tracker->GetCurrentPawn();
}


void FGCFControllerPossessionBinder::HandlePossessedPawnChanged(APawn* OldPawn, APawn* NewPawn)
{
	SetResolving(true);
	if (NewPawn) {
		Delegate.ExecuteIfBound(NewPawn, true);
	} else {
		Delegate.ExecuteIfBound(OldPawn, false);
	}
	SetResolving(false);
}
