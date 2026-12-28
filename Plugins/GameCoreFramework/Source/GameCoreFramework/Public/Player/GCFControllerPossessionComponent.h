// Copyright (c) 2026 munimaru62o. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "CoreMinimal.h"

#include "GCFShared.h"
#include "System/Binder/GCFContextBinder.h"
#include "Components/ControllerComponent.h"
#include "GCFControllerPossessionComponent.generated.h"

class APawn;
class AController;

/**
 * @brief Component attached to AController to notify Possession/Unpossession events safely.
 *
 * [Features]
 * - Works for both PlayerController and AIController.
 * - Uses Native Multicast Delegates (No Dynamic overhead).
 * - **Safe Possession**: A pawn is reported only when the pawn and the controller refer to each other.
 *   If another controller takes the pawn, the loss is reported right away, before the other controller reports the pawn.
 * - **Ordered**: A switch is always reported as a loss (Old, null) followed by a gain (null, New).
 *   If a listener changes the pawn of any controller, that change is reported after all listeners know the current one.
 *   Intermediate changes are skipped then.
 * - **Limited**: If listeners switch pawns endlessly, an error is logged and the controller is reported without a pawn.
 *   The next change of any controller reports its pawn again.
 */
UCLASS(ClassGroup = (GCF), Within = Controller, HideCategories = (Tags, Activation, Cooking, AssetUserData, Collision, Networking, Replication), meta = (BlueprintSpawnableComponent, CollapseCategories))
class GAMECOREFRAMEWORK_API UGCFControllerPossessionComponent final : public UControllerComponent
{
	GENERATED_BODY()

public:
	UGCFControllerPossessionComponent(const FObjectInitializer& ObjectInitializer);

	/** Helper to find this component on an Actor (Controller). */
	UFUNCTION(BlueprintPure, Category = "GCF|Possession")
	static UGCFControllerPossessionComponent* FindGCFControllerPossessionComponent(const AActor* Actor) { return (Actor ? Actor->FindComponentByClass<UGCFControllerPossessionComponent>() : nullptr); }

	/**
	 * Registers a delegate and optionally executes it immediately with the current state.
	 * @return Handle to unregister later.
	 */
	FDelegateHandle RegisterAndExecuteDelegate(const FOnPossessedPawnChangedNative::FDelegate& Delegate, bool bExecuteImmediately = true);

	void RemoveDelegate(const FDelegateHandle& Handle);

	/** Returns the pawn that was reported last. While a change is being reported, the controller itself can already have another one. */
	APawn* GetCurrentPawn() const { return CachedPawn.Pawn.Get(); }

	/** 
	 * Called to notify the component of a potential Pawn change.
	 * Triggered by the Controller's OnNewPawnNotifier or explicitly via AcknowledgePossession.
	 */
	void HandleNewPawn(APawn* NewPawn);

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	/** A pawn, and the binding to the changes of its controller. The binding is removed when the last copy is gone. */
	struct FObservedPawn
	{
		TWeakObjectPtr<APawn> Pawn;
		TSharedPtr<FGCFDelegateHandle> Handle;
	};

	void InitNewPawnHandle(AController* Controller);

	/** Syncs initial state for late-join handling. */
	void SyncInitialPawn();

	UFUNCTION()
	void HandleControllerOfPawnChanged(APawn* Pawn, AController* OldController, AController* NewController);

	/** Shares the binding if the pawn is already observed, because the delegate accepts only one binding of this component. */
	FObservedPawn ObservePawn(APawn* Pawn);

	/** True if the pawn refers to this controller. */
	bool IsLinked(const APawn* Pawn) const;

	/** True if the loss of the current pawn has to be reported. */
	bool HasLostPawn() const;

	/** True if the latest pawn has to be reported. */
	bool HasGainedPawn() const;

	/**
	 * True if the controller must not gain another pawn before the current reports are finished. Without this limit, listeners could freeze the game.
	 * Losses are not limited, so the controller never keeps a pawn that another one has to report.
	 */
	bool HasReachedGainLimit() const;

	/** Finds another controller that has not reported the loss of the latest pawn yet. */
	UGCFControllerPossessionComponent* FindPreviousHolder() const;

	void MarkChanged();

	/** Reports the changes of all controllers one after another. */
	static void ReportChanges();

	/** Reports a single loss or gain, or adds a loss that has to be reported first. Returns false if there is nothing left to report. */
	static bool ReportNextChange();

	/** Resets the counters, and keeps only the controllers that were stopped by the limit. */
	static void FinishReporting();

	/** Commits the pawn and broadcasts the change. */
	void SetCurrentPawn(const FObservedPawn& NewPawn);

private:
	/** The pawn that was reported last. */
	FObservedPawn CachedPawn;

	/** The latest pawn of the controller. It may not refer to the controller yet. */
	FObservedPawn LatestPawn;

	/** The current pawn was lost, but this has not been reported yet. */
	bool bLostPawn = false;

	/** Number of pawns gained since the outer call of ReportChanges started. */
	int32 NumReportedGains = 0;

	/** Shared by all controllers, because a pawn can move from one to another. */
	static TArray<TWeakObjectPtr<UGCFControllerPossessionComponent>> ChangedComponents;
	static bool bIsReporting;

	TUniquePtr<FGCFDelegateHandle> NewPawnHandle;

	FOnPossessedPawnChangedNative OnPawnChangedNative;
};