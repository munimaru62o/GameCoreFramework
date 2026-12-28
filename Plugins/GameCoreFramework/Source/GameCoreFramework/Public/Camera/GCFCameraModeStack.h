// Copyright Epic Games, Inc. All Rights Reserved.
// Portions Copyright (c) 2026 munimaru62o. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/NoExportTypes.h"
#include "GCFCameraModeStack.generated.h"

class AActor;
class UGCFCameraMode;
struct FGCFCameraModeView;
struct FGameplayTag;

/**
 * @brief Manages a stack of active camera modes and handles blending between them.
 *
 * [How it works]
 * - Modes are pushed onto the stack (index 0 is top/active).
 * - Each frame, the stack is evaluated from bottom to top.
 * - Modes can have transition times, allowing smooth blending.
 * - Modes that become fully obscured (weight 1.0 above them) are automatically removed.
 */
UCLASS()
class GAMECOREFRAMEWORK_API UGCFCameraModeStack : public UObject
{
	GENERATED_BODY()

public:
	UGCFCameraModeStack();

	void ActivateStack();
	void DeactivateStack();
	bool IsStackActive() const { return bIsActive; }

	/**
	 * Adds a new camera mode to the top of the stack.
	 * If the mode already exists in the stack with the same target, it is moved to the top and the view does not jump.
	 * @param TargetActor The actor to look at. If null, the mode looks at the target of the camera component.
	 */
	void PushCameraMode(TSubclassOf<UGCFCameraMode> CameraModeClass, AActor* TargetActor = nullptr);

	/** Makes all modes start at the target in the next update. Call this if the stack was not updated for a while. */
	void ResetInterpolation();

	/**
	 * Updates all active modes and blends their results.
	 * @return True if the stack is active and evaluated successfully.
	 */
	bool EvaluateStack(float DeltaTime, FGCFCameraModeView& OutCameraModeView);

	void DrawDebug(UCanvas* Canvas) const;

	/** Gets the blend weight and tag of the top-most layer. */
	void GetBlendInfo(float& OutWeightOfTopLayer, FGameplayTag& OutTagOfTopLayer) const;

	/** Returns the instance of the camera mode currently at the top of the stack. */
	UGCFCameraMode* GetTopStackMode() const;

	/** Broadcasts whenever a mode is added, moved to the top, or removed from the stack. */
	FSimpleMulticastDelegate OnStackChanged;

protected:
	/** Finds or creates a camera mode instance for the given class and target. */
	UGCFCameraMode* GetCameraModeInstance(TSubclassOf<UGCFCameraMode> CameraModeClass, AActor* TargetActor = nullptr);

	/**
	 * Removes a mode that will be added at the top again, and adjusts the modes above it so that the view stays the same.
	 * @return The share of the view that the mode had. Use it as the weight at the top.
	 */
	float TakeOutOfStack(int32 StackIndex);

	/** Updates blend weights and removes hidden modes. */
	void UpdateStack(float DeltaTime);

	/** Returns the number of modes at the bottom that are not visible, because one above them is fully opaque. */
	int32 GetNumHiddenModes() const;

	/** Removes the modes that are not visible, starting at the bottom. */
	void RemoveHiddenModes();

	/** Blends the stack from bottom up. */
	void BlendStack(FGCFCameraModeView& OutCameraModeView) const;

protected:
	bool bIsActive;

	/** Pool of instantiated camera modes. Reused to avoid GC churn. */
	UPROPERTY()
	TArray<TObjectPtr<UGCFCameraMode>> CameraModeInstances;

	/** The active stack. Index 0 is the Top (most active) mode. */
	UPROPERTY()
	TArray<TObjectPtr<UGCFCameraMode>> CameraModeStack;
};