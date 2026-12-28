// Copyright (c) 2026 munimaru62o. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Camera/Mode/GCFCameraMode.h"
#include "Common/GCFGameplayTags.h"
#include "GCFTestCameraModes.generated.h"

/** Puts the camera at its target, and blends linearly in one second. */
UCLASS()
class UGCFTestCameraMode : public UGCFCameraMode
{
	GENERATED_BODY()

public:
	UGCFTestCameraMode()
	{
		BlendTime = 1.0f;
		BlendFunction = EGCFCameraModeBlendFunction::Linear;
		PolicyData.CameraTypeTag = GCFGameplayTags::Camera_Mode_ThirdPerson;
	}
};

/** Has the same tag as UGCFTestCameraMode, but another policy. */
UCLASS()
class UGCFTestCameraMode_Cursor : public UGCFTestCameraMode
{
	GENERATED_BODY()

public:
	UGCFTestCameraMode_Cursor() { PolicyData.bShowCursor = true; }
};
