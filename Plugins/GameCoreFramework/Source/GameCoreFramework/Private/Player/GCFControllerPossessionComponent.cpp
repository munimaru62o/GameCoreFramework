// Copyright (c) 2026 munimaru62o. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Player/GCFControllerPossessionComponent.h"

#include "Engine/World.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"


TArray<TWeakObjectPtr<UGCFControllerPossessionComponent>> UGCFControllerPossessionComponent::ChangedComponents;
bool UGCFControllerPossessionComponent::bIsReporting = false;


UGCFControllerPossessionComponent::UGCFControllerPossessionComponent(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	PrimaryComponentTick.bCanEverTick = false;
}


FDelegateHandle UGCFControllerPossessionComponent::RegisterAndExecuteDelegate(const FOnPossessedPawnChangedNative::FDelegate& Delegate, bool bExecuteImmediately)
{
	FDelegateHandle Handle;
	{
		// If the delegate switches pawns, report that after it was added. Otherwise it would miss the change.
		TGuardValue<bool> ReportingGuard(bIsReporting, true);
		if (bExecuteImmediately && CachedPawn.Pawn.IsValid()) {
			Delegate.ExecuteIfBound(nullptr, CachedPawn.Pawn.Get());
		}
		Handle = OnPawnChangedNative.Add(Delegate);
	}
	ReportChanges();
	return Handle;
}


void UGCFControllerPossessionComponent::RemoveDelegate(const FDelegateHandle& Handle)
{
	OnPawnChangedNative.Remove(Handle);
}


void UGCFControllerPossessionComponent::BeginPlay()
{
	Super::BeginPlay();

	AController* Controller = Cast<AController>(GetOwner());
	if (!Controller) {
		return;
	}

	InitNewPawnHandle(Controller);

	// Sync initial state
	SyncInitialPawn();
}

void UGCFControllerPossessionComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	NewPawnHandle.Reset();
	CachedPawn = FObservedPawn();
	LatestPawn = FObservedPawn();
	bLostPawn = false;

	Super::EndPlay(EndPlayReason);
}


void UGCFControllerPossessionComponent::InitNewPawnHandle(AController* Controller)
{
	if (Controller) {
		FDelegateHandle RawHandle = Controller->GetOnNewPawnNotifier().AddUObject(this, &ThisClass::HandleNewPawn);

		TWeakObjectPtr<AController> ControllerPtr(Controller);
		NewPawnHandle = MakeUnique<FGCFDelegateHandle>([ControllerPtr, RawHandle]() {
			if (ControllerPtr.IsValid()) {
				ControllerPtr->GetOnNewPawnNotifier().Remove(RawHandle);
			}
		});
	}
}


void UGCFControllerPossessionComponent::SyncInitialPawn()
{
	if (AController* Controller = GetController<AController>()) {
		APawn* CurrentPawn = Controller->GetPawn();
		HandleNewPawn(CurrentPawn);
	}
}


void UGCFControllerPossessionComponent::HandleNewPawn(APawn* NewPawn)
{
	// On clients, the pawn can receive its controller later.
	LatestPawn = ObservePawn(NewPawn);
	MarkChanged();
	ReportChanges();
}


void UGCFControllerPossessionComponent::HandleControllerOfPawnChanged(APawn* Pawn, AController* OldController, AController* NewController)
{
	MarkChanged();
	ReportChanges();
}


UGCFControllerPossessionComponent::FObservedPawn UGCFControllerPossessionComponent::ObservePawn(APawn* Pawn)
{
	if (!Pawn) {
		return FObservedPawn();
	}
	if (LatestPawn.Pawn == Pawn) {
		return LatestPawn;
	}
	if (CachedPawn.Pawn == Pawn) {
		return CachedPawn;
	}

	Pawn->ReceiveControllerChangedDelegate.AddUniqueDynamic(this, &ThisClass::HandleControllerOfPawnChanged);

	FObservedPawn Observed;
	Observed.Pawn = Pawn;
	Observed.Handle = MakeShared<FGCFDelegateHandle>([WeakThis = TWeakObjectPtr<ThisClass>(this), WeakPawn = Observed.Pawn]() {
		if (WeakThis.IsValid() && WeakPawn.IsValid()) {
			WeakPawn->ReceiveControllerChangedDelegate.RemoveDynamic(WeakThis.Get(), &ThisClass::HandleControllerOfPawnChanged);
		}
	});
	return Observed;
}


bool UGCFControllerPossessionComponent::IsLinked(const APawn* Pawn) const
{
	return Pawn && Pawn->GetController() == GetOwner();
}


bool UGCFControllerPossessionComponent::HasLostPawn() const
{
	if (CachedPawn.Pawn.IsExplicitlyNull()) {
		return false;
	}
	if (bLostPawn || !CachedPawn.Pawn.IsValid() || LatestPawn.Pawn.IsExplicitlyNull()) {
		return true;
	}

	const AController* ControllerOfPawn = CachedPawn.Pawn->GetController();

	// Keep the old pawn until the new one is ready to replace it, unless another controller already has the old pawn.
	const bool bNewPawnIsReady = LatestPawn.Pawn != CachedPawn.Pawn && IsLinked(LatestPawn.Pawn.Get());
	const bool bTakenByAnother = ControllerOfPawn && ControllerOfPawn != GetOwner();
	return bNewPawnIsReady || bTakenByAnother;
}


bool UGCFControllerPossessionComponent::HasGainedPawn() const
{
	return CachedPawn.Pawn.IsExplicitlyNull() && IsLinked(LatestPawn.Pawn.Get());
}


bool UGCFControllerPossessionComponent::HasReachedGainLimit() const
{
	// Usually a controller gains one pawn. It gains more only if listeners switch its pawn again after each gain.
	constexpr int32 MaxGains = 8;
	return NumReportedGains >= MaxGains;
}


UGCFControllerPossessionComponent* UGCFControllerPossessionComponent::FindPreviousHolder() const
{
	const APawn* Pawn = LatestPawn.Pawn.Get();
	for (FConstControllerIterator It = GetWorld()->GetControllerIterator(); It; ++It) {
		ThisClass* Component = FindGCFControllerPossessionComponent(It->Get());
		if (Component && Component != this && Component->GetCurrentPawn() == Pawn) {
			return Component;
		}
	}
	return nullptr;
}


void UGCFControllerPossessionComponent::MarkChanged()
{
	// Remember the loss, because the controller can have the pawn again when the change is reported.
	bLostPawn = HasLostPawn();
	ChangedComponents.AddUnique(this);
}


void UGCFControllerPossessionComponent::ReportChanges()
{
	if (bIsReporting) {
		return; // Reported by the outer call, after all listeners know the current change
	}
	TGuardValue<bool> ReportingGuard(bIsReporting, true);

	while (ReportNextChange()) {}
	FinishReporting();
}


void UGCFControllerPossessionComponent::FinishReporting()
{
	for (auto It = ChangedComponents.CreateIterator(); It; ++It) {
		ThisClass* Component = It->Get();
		if (Component) {
			Component->NumReportedGains = 0;
		}

		// Only a controller that reached the limit can still have a gain. Keep it, so that the next change of any controller reports it.
		if (Component && Component->HasGainedPawn()) {
			UE_LOG(LogGCFSystem, Error, TEXT("[%s] UGCFControllerPossessionComponent: [%s] stopped reporting its pawn, because listeners switch pawns endlessly. It is reported with the next change."),
				   *GetClientServerContextString(Component), *GetNameSafe(Component->GetOwner()));
		} else {
			It.RemoveCurrent();
		}
	}
}


bool UGCFControllerPossessionComponent::ReportNextChange()
{
	// Return after each report, because listeners can add more changes.
	// Losses first, so that a pawn is never reported by two controllers at the same time.
	for (const TWeakObjectPtr<ThisClass>& Item : ChangedComponents) {
		ThisClass* Component = Item.Get();
		if (Component && Component->HasLostPawn()) {
			Component->bLostPawn = false;
			Component->SetCurrentPawn(FObservedPawn());
			return true;
		}
	}

	for (const TWeakObjectPtr<ThisClass>& Item : ChangedComponents) {
		ThisClass* Component = Item.Get();
		if (Component && Component->HasGainedPawn() && !Component->HasReachedGainLimit()) {
			// The previous controller may not have been told yet, because the order in which a delegate calls its listeners is not defined.
			if (ThisClass* PreviousHolder = Component->FindPreviousHolder()) {
				PreviousHolder->MarkChanged();
			} else {
				++Component->NumReportedGains;
				Component->SetCurrentPawn(Component->LatestPawn);
			}
			return true;
		}
	}

	return false;
}


void UGCFControllerPossessionComponent::SetCurrentPawn(const FObservedPawn& NewPawn)
{
	// The latest pawn can change while listeners are called, so do not use the parameter then.
	APawn* OldPawnPtr = CachedPawn.Pawn.Get();
	APawn* NewPawnPtr = NewPawn.Pawn.Get();

	UE_LOG(LogGCFSystem, Log, TEXT("[%s] UGCFControllerPossessionComponent: SetCurrentPawn: %s"),
		   *GetClientServerContextString(this), *GetNameSafe(NewPawnPtr));

	// [Important] Update State BEFORE Broadcast.
	// This ensures that if a delegate calls GetCurrentPawn(), they get the NEW pawn.
	CachedPawn = NewPawn;
	OnPawnChangedNative.Broadcast(OldPawnPtr, NewPawnPtr);
}
