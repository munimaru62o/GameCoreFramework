// Copyright Epic Games, Inc. All Rights Reserved.
// Portions Copyright (c) 2026 munimaru62o. All rights reserved.

#include "Camera/GCFCameraModeStack.h"
#include "Camera/Mode/GCFCameraMode.h"
#include "Engine/Canvas.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(GCFCameraModeStack)

namespace
{
/** True if the modes below this one are not visible. */
bool IsFullyOpaque(const UGCFCameraMode* CameraMode)
{
	return CameraMode->GetBlendWeight() >= (1.0f - KINDA_SMALL_NUMBER);
}
}


UGCFCameraModeStack::UGCFCameraModeStack()
{
	bIsActive = false;
}

void UGCFCameraModeStack::ActivateStack()
{
	if (!bIsActive) {
		bIsActive = true;
		ResetInterpolation();

		// Notify camera modes that they are being activated.
		for (UGCFCameraMode* CameraMode : CameraModeStack) {
			check(CameraMode);
			CameraMode->OnActivation();
		}
	}
}

void UGCFCameraModeStack::DeactivateStack()
{
	if (bIsActive) {
		bIsActive = false;

		// Notify camera modes that they are being deactivated.
		for (UGCFCameraMode* CameraMode : CameraModeStack) {
			check(CameraMode);
			CameraMode->OnDeactivation();
		}
	}
}

void UGCFCameraModeStack::PushCameraMode(TSubclassOf<UGCFCameraMode> CameraModeClass, AActor* TargetActor)
{
	if (!CameraModeClass) {
		return;
	}

	UGCFCameraMode* CameraMode = GetCameraModeInstance(CameraModeClass, TargetActor);
	check(CameraMode);

	// If already at the top, do nothing.
	if (GetTopStackMode() == CameraMode) {
		return;
	}

	// A mode that is in the stack already continues from its current share of the view, so that the view does not jump.
	const int32 ExistingIndex = CameraModeStack.Find(CameraMode);
	const bool bIsNew = ExistingIndex == INDEX_NONE;
	const float StartWeight = bIsNew ? 0.0f : TakeOutOfStack(ExistingIndex);

	const bool bShouldBlend = CameraMode->GetBlendTime() > 0.0f && !CameraModeStack.IsEmpty();
	CameraMode->SetBlendWeight(bShouldBlend ? StartWeight : 1.0f);

	// Insert at the Top (Index 0)
	CameraModeStack.Insert(CameraMode, 0);

	// Ensure the bottom-most mode is always fully opaque (weight 1.0)
	CameraModeStack.Last()->SetBlendWeight(1.0f);

	// Only trigger activation if it wasn't already in the stack.
	if (bIsNew) {
		CameraMode->ResetInterpolation();
		CameraMode->OnActivation();
	}

	// The top mode changed in both cases.
	OnStackChanged.Broadcast();
}

float UGCFCameraModeStack::TakeOutOfStack(int32 StackIndex)
{
	// Each mode covers the ones below it, so its share of the view is its weight in the part that the modes above it leave.
	float TakenShare = CameraModeStack[StackIndex]->GetBlendWeight();
	for (int32 Index = 0; Index < StackIndex; ++Index) {
		TakenShare *= 1.0f - CameraModeStack[Index]->GetBlendWeight();
	}

	// When the mode returns to the top, it leaves less to the modes that were above it. Raise their weights to keep their shares.
	// The modes below are covered by the same modes as before, so their shares stay the same.
	float OldRest = 1.0f;
	float NewRest = 1.0f - TakenShare;
	for (int32 Index = 0; Index < StackIndex && NewRest > KINDA_SMALL_NUMBER; ++Index) {
		UGCFCameraMode* CoveringMode = CameraModeStack[Index];
		const float Share = OldRest * CoveringMode->GetBlendWeight();
		CoveringMode->SetBlendWeight(Share / NewRest);
		OldRest -= Share;
		NewRest -= Share;
	}

	CameraModeStack.RemoveAt(StackIndex);
	return TakenShare;
}

void UGCFCameraModeStack::ResetInterpolation()
{
	for (UGCFCameraMode* CameraMode : CameraModeStack) {
		check(CameraMode);
		CameraMode->ResetInterpolation();
	}
}

bool UGCFCameraModeStack::EvaluateStack(float DeltaTime, FGCFCameraModeView& OutCameraModeView)
{
	if (!bIsActive) {
		return false;
	}

	UpdateStack(DeltaTime);
	BlendStack(OutCameraModeView);

	return true;
}

UGCFCameraMode* UGCFCameraModeStack::GetCameraModeInstance(TSubclassOf<UGCFCameraMode> CameraModeClass, AActor* TargetActor)
{
	check(CameraModeClass);

	// Reuse existing instance from pool. One that is still in the stack keeps its target, so that it can be blended out.
	UGCFCameraMode* UnusedCameraMode = nullptr;
	for (UGCFCameraMode* CameraMode : CameraModeInstances) {
		if ((CameraMode != nullptr) && (CameraMode->GetClass() == CameraModeClass)) {
			if (CameraMode->HasTargetActor(TargetActor)) {
				return CameraMode;
			}
			if (!CameraModeStack.Contains(CameraMode)) {
				UnusedCameraMode = CameraMode;
			}
		}
	}
	if (UnusedCameraMode) {
		UnusedCameraMode->SetTargetActor(TargetActor);
		return UnusedCameraMode;
	}

	// Create new instance if not found
	UGCFCameraMode* NewCameraMode = NewObject<UGCFCameraMode>(GetOuter(), CameraModeClass, NAME_None, RF_NoFlags);
	check(NewCameraMode);

	NewCameraMode->SetTargetActor(TargetActor);
	CameraModeInstances.Add(NewCameraMode);

	return NewCameraMode;
}

void UGCFCameraModeStack::UpdateStack(float DeltaTime)
{
	const int32 StackSize = CameraModeStack.Num();
	for (int32 StackIndex = 0; StackIndex < StackSize; ++StackIndex) {
		UGCFCameraMode* CameraMode = CameraModeStack[StackIndex];
		check(CameraMode);

		CameraMode->UpdateCameraMode(DeltaTime);

		if (IsFullyOpaque(CameraMode)) {
			break; // The modes below are hidden.
		}
	}

	RemoveHiddenModes();
}

int32 UGCFCameraModeStack::GetNumHiddenModes() const
{
	const int32 OpaqueIndex = CameraModeStack.IndexOfByPredicate(&IsFullyOpaque);
	return OpaqueIndex != INDEX_NONE ? CameraModeStack.Num() - (OpaqueIndex + 1) : 0;
}

void UGCFCameraModeStack::RemoveHiddenModes()
{
	const int32 NumModesToRemove = GetNumHiddenModes();
	if (NumModesToRemove == 0) {
		return;
	}

	// OnDeactivation can add other modes, so check the stack again before each removal.
	// Modes that are hidden by these are removed in the next update. Otherwise, modes that add each other would freeze the game.
	for (int32 NumRemoved = 0; NumRemoved < NumModesToRemove && GetNumHiddenModes() > 0; ++NumRemoved) {
		UGCFCameraMode* HiddenMode = CameraModeStack.Pop();
		HiddenMode->OnDeactivation();
	}

	OnStackChanged.Broadcast();
}

void UGCFCameraModeStack::BlendStack(FGCFCameraModeView& OutCameraModeView) const
{
	const int32 StackSize = CameraModeStack.Num();
	if (StackSize <= 0) {
		return;
	}

	// Start blending from the bottom (oldest) up to the top.
	const UGCFCameraMode* CameraMode = CameraModeStack[StackSize - 1];
	check(CameraMode);

	OutCameraModeView = CameraMode->GetCameraModeView();

	for (int32 StackIndex = (StackSize - 2); StackIndex >= 0; --StackIndex) {
		CameraMode = CameraModeStack[StackIndex];
		check(CameraMode);

		OutCameraModeView.Blend(CameraMode->GetCameraModeView(), CameraMode->GetBlendWeight());
	}
}

void UGCFCameraModeStack::DrawDebug(UCanvas* Canvas) const
{
	check(Canvas);

	FDisplayDebugManager& DisplayDebugManager = Canvas->DisplayDebugManager;

	DisplayDebugManager.SetDrawColor(FColor::Green);
	DisplayDebugManager.DrawString(FString(TEXT("   --- Camera Modes (Begin) ---")));

	for (const UGCFCameraMode* CameraMode : CameraModeStack) {
		check(CameraMode);
		CameraMode->DrawDebug(Canvas);
	}

	DisplayDebugManager.SetDrawColor(FColor::Green);
	DisplayDebugManager.DrawString(FString::Printf(TEXT("   --- Camera Modes (End) ---")));
}

void UGCFCameraModeStack::GetBlendInfo(float& OutWeightOfTopLayer, FGameplayTag& OutTagOfTopLayer) const
{
	UGCFCameraMode* TopEntry = GetTopStackMode();
	if (TopEntry) {
		OutWeightOfTopLayer = TopEntry->GetBlendWeight();
		OutTagOfTopLayer = TopEntry->GetCameraTypeTag();
	} else {
		OutWeightOfTopLayer = 1.0f;
		OutTagOfTopLayer = FGameplayTag::EmptyTag;
	}
}

UGCFCameraMode* UGCFCameraModeStack::GetTopStackMode() const
{
	return (CameraModeStack.Num() > 0) ? CameraModeStack[0] : nullptr;
}