// Copyright Epic Games, Inc. All Rights Reserved.
// Portions Copyright (c) 2026 munimaru62o. All rights reserved.

#pragma once

#include "Camera/CameraComponent.h"
#include "Camera/GCFCameraModeRequest.h"
#include "Camera/Mode/GCFCameraMode.h"
#include "GameFramework/Actor.h"
#include "System/Lifecycle/GCFStateTypes.h"
#include "GameplayTagContainer.h"

#include "GCFCameraComponent.generated.h"

class UCanvas;
class UGCFCameraMode;
class UGCFCameraModeStack;
class UObject;
class FGCFContextBinder;
class FGCFDelegateHandle;
struct FFrame;
struct FGameplayTag;
struct FMinimalViewInfo;
struct FComponentRequestHandle;

/**
 * @brief Extended CameraComponent that manages a stack of CameraModes.
 *
 * Supports:
 * - Blending between multiple camera modes (Stack System).
 * - Automatic initialization based on Pawn Ready State.
 * - Adding and removing modes at any time, for example to aim or to look at another actor.
 *   The default mode of the pawn data is used when nothing else was added.
 * - broadcasting policy changes (Cursor, Rotation) via GameplayMessages.
 */
UCLASS()
class GAMECOREFRAMEWORK_API UGCFCameraComponent : public UCameraComponent
{
	GENERATED_BODY()

public:
	UGCFCameraComponent(const FObjectInitializer& ObjectInitializer);

	/** Helper to cast Owner to specific Pawn type. */
	template <class T>
	T* GetPawn() const
	{
		return Cast<T>(GetOwner());
	}

	// Returns the camera component if one exists on the specified actor.
	UFUNCTION(BlueprintPure, Category = "GCF|Camera")
	static UGCFCameraComponent* FindCameraComponent(const AActor* Actor) { return (Actor ? Actor->FindComponentByClass<UGCFCameraComponent>() : nullptr); }

	// Returns the target actor that the camera is looking at.
	virtual AActor* GetTargetActor() const { return GetOwner(); }

	/**
	 * Uses a camera mode until it is removed. The camera blends to it, and back to the next one when it is removed.
	 * Only affects the machine of the player who controls the pawn, so it can be called anywhere.
	 * @return Handle to remove the mode. Invalid if the request has no mode, or if its target is being destroyed.
	 */
	UFUNCTION(BlueprintCallable, Category = "GCF|Camera")
	FGCFCameraModeHandle AddCameraMode(const FGCFCameraModeRequest& Request);

	/** Removes a mode added by AddCameraMode. Modes can be removed in any order. */
	UFUNCTION(BlueprintCallable, Category = "GCF|Camera")
	void RemoveCameraMode(FGCFCameraModeHandle Handle);

	/** Same as AddCameraMode, but the mode is removed when the returned handle is destroyed. */
	TUniquePtr<FGCFDelegateHandle> AddCameraModeScoped(const FGCFCameraModeRequest& Request);

	// Add an offset to the field of view.  The offset is only for one frame, it gets cleared once it is applied.
	void AddFieldOfViewOffset(float FovOffset) { FieldOfViewOffset += FovOffset; }

	virtual void DrawDebug(UCanvas* Canvas) const;

	// Gets the tag associated with the top layer and the blend weight of it
	void GetBlendInfo(float& OutWeightOfTopLayer, FGameplayTag& OutTagOfTopLayer) const;

    void AddZoomRatio(float DeltaRatio) { TargetZoomRatio = FMath::Clamp(TargetZoomRatio + DeltaRatio, ZoomRatioMin, ZoomRatioMax); }
    float GetTargetZoomRatio() const { return TargetZoomRatio; }

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	virtual void OnRegister() override;
	virtual void GetCameraView(float DeltaTime, FMinimalViewInfo& DesiredView) override;

	/** Callback when Pawn reaches a new readiness state (e.g. GameplayReady). */
	void HandlePawnReadyStateChanged(const FGCFPawnReadyStateSnapshot& Snapshot);

	/** Broadcasts policy changes to other systems. */
	void NotifyCameraModeChanged(const FGCFCameraPolicyData& NewPolicy);

private:
	/** Activates the stack and uses the default mode or the added ones. */
	void AttemptInitialize();

	/** Pushes the mode that should be used now. Does nothing if it is at the top already, or if the pawn is not controlled by a local player. */
	void RefreshCameraMode();

	/** Removes the requests whose target was destroyed. Returns true if there were any. */
	bool RemoveLostRequests();

	/** Returns the request whose mode should be used now. This is the default one if no mode was added. */
	const FGCFActiveCameraModeRequest& GetCurrentRequest() const;

	/** Returns the request whose policy should be used now. Skips the added ones that do not apply their policy. */
	const FGCFActiveCameraModeRequest& GetPolicyRequest() const;

	/** Returns the policy that should be used now. Null if there is none. */
	const FGCFCameraPolicyData* GetDesiredPolicy() const;

	/**
	 * Notifies the desired policy if it differs from the last one.
	 * @param bForce Also notifies if it is the same, for example for a new controller.
	 */
	void UpdatePolicy(bool bForce = false);

protected:
	// Stack used to blend the camera modes.
	UPROPERTY()
	TObjectPtr<UGCFCameraModeStack> CameraModeStack;

	// Offset applied to the field of view.  The offset is only for one frame, it gets cleared once it is applied.
	float FieldOfViewOffset;

	UPROPERTY(EditAnywhere, Category = "Camera|Zoom")
	float TargetZoomRatio	= 1.0f;

	UPROPERTY(EditAnywhere, Category = "Camera|Zoom")
	float ZoomRatioMin		= 0.5f;

	UPROPERTY(EditAnywhere, Category = "Camera|Zoom")
	float ZoomRatioMax		= 2.0f;

private:
	/** Handles for various state observers. */
	TArray<TUniquePtr<FGCFContextBinder>> BinderList;

	/** Has the mode of the pawn data. Used if no mode was added. */
	UPROPERTY(Transient)
	FGCFActiveCameraModeRequest DefaultRequest;

	/** The added modes. Highest priority first, then newest first. */
	UPROPERTY(Transient)
	TArray<FGCFActiveCameraModeRequest> Requests;

	/** The policy that was notified last. */
	UPROPERTY(Transient)
	FGCFCameraPolicyData LastPolicy;

	bool bForcePolicyNotification = false;
	bool bIsNotifyingPolicy = false;

	EGCFPawnReadyState CachedPawnReadyState;
};
