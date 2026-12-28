// Copyright Epic Games, Inc. All Rights Reserved.
// Portions Copyright (c) 2026 munimaru62o. All rights reserved.

#pragma once

#include "Engine/World.h"
#include "GCFShared.h"
#include "Movement/GCFMovementTypes.h"
#include "GameplayTagContainer.h"

#include "GCFCameraMode.generated.h"

class AActor;
class UCanvas;
class UGCFCameraComponent;

/**
 * EGCFCameraModeBlendFunction
 *
 *	Blend function used for transitioning between camera modes.
 */
UENUM(BlueprintType)
enum class EGCFCameraModeBlendFunction : uint8
{
	// Does a simple linear interpolation.
	Linear,

	// Immediately accelerates, but smoothly decelerates into the target.  Ease amount controlled by the exponent.
	EaseIn,

	// Smoothly accelerates, but does not decelerate into the target.  Ease amount controlled by the exponent.
	EaseOut,

	// Smoothly accelerates and decelerates.  Ease amount controlled by the exponent.
	EaseInOut,

	COUNT	UMETA(Hidden)
};


/**
 * FGCFCameraModeView
 *
 *	View data produced by the camera mode that is used to blend camera modes.
 */
struct GAMECOREFRAMEWORK_API FGCFCameraModeView
{
public:

	FGCFCameraModeView();

	void Blend(const FGCFCameraModeView& Other, float OtherWeight);

public:

	FVector Location;
	FRotator Rotation;
	FRotator ControlRotation;
	float FieldOfView;
};

/**
 * @brief Data that defines how the camera interacts with the gameplay systems.
 * Broadcasted via GameplayMessages when the camera mode changes.
 */
USTRUCT(BlueprintType)
struct FGCFCameraPolicyData
{
	GENERATED_BODY()

	/** Tag identifying the camera type (e.g., Camera.Mode.ThirdPerson). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Meta = (Categories = "Camera.Mode"))
	FGameplayTag CameraTypeTag;

	/** Whether the mouse cursor should be visible in this mode. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	bool bShowCursor = false;

	/** How movement input and character rotation should be handled (e.g., FreeLook vs Locked). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	EGCFMovementRotationPolicy RotationPolicy = EGCFMovementRotationPolicy::CameraDriven;

	bool operator==(const FGCFCameraPolicyData& Other) const
	{
		return CameraTypeTag == Other.CameraTypeTag && bShowCursor == Other.bShowCursor && RotationPolicy == Other.RotationPolicy;
	}
};


/**
 * @brief Base class for all camera modes.
 *
 * A CameraMode calculates the 'View' (Location, Rotation, FOV) for a frame.
 * Modes are stacked in the CameraComponent and blended together.
 */
UCLASS(Abstract, BlueprintType, NotBlueprintable)
class GAMECOREFRAMEWORK_API UGCFCameraMode : public UObject
{
	GENERATED_BODY()

public:

	UGCFCameraMode();

	UGCFCameraComponent* GetGCFCameraComponent() const;

	virtual UWorld* GetWorld() const override;

	/** Returns the actor that this mode looks at. Null if it was destroyed. */
	AActor* GetTargetActor() const;

	/** Sets the actor that this mode looks at. If null, it looks at the target of the camera component. */
	void SetTargetActor(AActor* InTargetActor) { TargetActor = InTargetActor; }

	/** True if this is the actor passed to SetTargetActor. */
	bool HasTargetActor(const AActor* InTargetActor) const { return InTargetActor ? TargetActor.Get() == InTargetActor : TargetActor.IsExplicitlyNull(); }

	const FGCFCameraModeView& GetCameraModeView() const { return View; }

	// Called when this camera mode is activated on the camera mode stack.
	virtual void OnActivation() {};

	// Called when this camera mode is deactivated on the camera mode stack.
	virtual void OnDeactivation() {};

	void UpdateCameraMode(float DeltaTime);

	/** Makes the next update start at the target, instead of interpolating from the last location. */
	void ResetInterpolation() { bIsFirstUpdate = true; }

	float GetBlendTime() const { return BlendTime; }
	float GetBlendWeight() const { return BlendWeight; }
	void SetBlendWeight(float Weight);

	FGameplayTag GetCameraTypeTag() const { return PolicyData.CameraTypeTag; }
	const FGCFCameraPolicyData& GetPolicyData() const { return PolicyData; }

	virtual void DrawDebug(UCanvas* Canvas) const;

protected:
	/** Calculates the pivot point (target location) for the camera. Handles crouching offsets. */
	virtual FVector GetPivotLocation() const;

	/** 
	 * Returns the pivot location after applying per-axis smoothing interpolation.
	 * This prevents camera snapping during sudden state changes (e.g., crouching or walking up stairs).
	 */
	virtual FVector GetSmoothedPivotLocation(float DeltaTime);

	/** Calculates the pivot rotation (usually ControlRotation). */
	virtual FRotator GetPivotRotation() const;

	/** Main update logic. Should be overridden by subclasses to apply offsets. */
	virtual void UpdateView(float DeltaTime);

	/** Updates the blend alpha and weight. */
	virtual void UpdateBlending(float DeltaTime);

	/** helper to get current zoom ratio from the component. */
	virtual float GetCameraZoomRatio() const;

	/** Helper to evaluate the offset curves based on current Pitch. */
	FVector CalculateOffsetFromCurves(float Pitch) const;

protected:
	/** The same for all instances. The camera reads it from the defaults of the class, so changes at runtime have no effect. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	FGCFCameraPolicyData PolicyData;

	// View output produced by the camera mode.
	FGCFCameraModeView View;

	/** Each mode has its own target, so that a mode that is blended out keeps looking at the old one. */
	TWeakObjectPtr<AActor> TargetActor;

	// The horizontal field of view (in degrees).
	UPROPERTY(EditDefaultsOnly, Category = "View", Meta = (UIMin = "5.0", UIMax = "170", ClampMin = "5.0", ClampMax = "170.0"))
	float FieldOfView;

	// Minimum view pitch (in degrees).
	UPROPERTY(EditDefaultsOnly, Category = "View", Meta = (UIMin = "-89.9", UIMax = "89.9", ClampMin = "-89.9", ClampMax = "89.9"))
	float ViewPitchMin;

	// Maximum view pitch (in degrees).
	UPROPERTY(EditDefaultsOnly, Category = "View", Meta = (UIMin = "-89.9", UIMax = "89.9", ClampMin = "-89.9", ClampMax = "89.9"))
	float ViewPitchMax;

	// How long it takes to blend in this mode.
	UPROPERTY(EditDefaultsOnly, Category = "Blending")
	float BlendTime;

	// Function used for blending.
	UPROPERTY(EditDefaultsOnly, Category = "Blending")
	EGCFCameraModeBlendFunction BlendFunction;

	// Exponent used by blend functions to control the shape of the curve.
	UPROPERTY(EditDefaultsOnly, Category = "Blending")
	float BlendExponent;

	// Linear blend alpha used to determine the blend weight.
	float BlendAlpha;

	// Blend weight calculated using the blend alpha and function.
	float BlendWeight;

	/** 
	 * [Helper] Curve for camera offset based on Pitch.
	 * Intended to be used by subclasses (e.g. ThirdPersonMode).
	 */
	UPROPERTY(EditDefaultsOnly, Category = "Offset", Meta = (EditCondition = "bUseRuntimeFloatCurves"))
	FRuntimeFloatCurve TargetOffsetX;

	UPROPERTY(EditDefaultsOnly, Category = "Offset", Meta = (EditCondition = "bUseRuntimeFloatCurves"))
	FRuntimeFloatCurve TargetOffsetY;

	UPROPERTY(EditDefaultsOnly, Category = "Offset", Meta = (EditCondition = "bUseRuntimeFloatCurves"))
	FRuntimeFloatCurve TargetOffsetZ;

	/** Current interpolated location of the camera pivot. */
	UPROPERTY(Transient)
	FVector CurrentPivotLocation = FVector::ZeroVector;

	/** Enable interpolation for the X axis (Forward/Backward). */
	UPROPERTY(EditDefaultsOnly, Category = "GCF|Camera|Interpolation")
	bool bEnablePivotInterpX = false;

	/** Interpolation speed for the X axis. */
	UPROPERTY(EditDefaultsOnly, Category = "GCF|Camera|Interpolation", Meta = (EditCondition = "bEnablePivotInterpX"))
	float PivotInterpSpeedX = 10.0f;

	/** Enable interpolation for the Y axis (Left/Right). */
	UPROPERTY(EditDefaultsOnly, Category = "GCF|Camera|Interpolation")
	bool bEnablePivotInterpY = false;

	/** Interpolation speed for the Y axis. */
	UPROPERTY(EditDefaultsOnly, Category = "GCF|Camera|Interpolation", Meta = (EditCondition = "bEnablePivotInterpY"))
	float PivotInterpSpeedY = 10.0f;

	/** Enable interpolation for the Z axis (Up/Down). Recommended to be true to smooth out stairs and crouching. */
	UPROPERTY(EditDefaultsOnly, Category = "GCF|Camera|Interpolation")
	bool bEnablePivotInterpZ = true;

	/** Interpolation speed for the Z axis. */
	UPROPERTY(EditDefaultsOnly, Category = "GCF|Camera|Interpolation", Meta = (EditCondition = "bEnablePivotInterpZ"))
	float PivotInterpSpeedZ = 10.0f;

protected:
	/** If true, skips all interpolation and puts camera in ideal location.  Automatically set to false next frame. */
	UPROPERTY(transient)
	uint32 bIsFirstUpdate :1 = true;
};
