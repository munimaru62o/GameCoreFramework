// Copyright (c) 2026 munimaru62o. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Templates/SubclassOf.h"
#include "UObject/WeakObjectPtr.h"
#include "GCFCameraModeRequest.generated.h"

class AActor;
class UGCFCameraMode;

/** Describes a camera mode that is used until it is removed again. See UGCFCameraComponent::AddCameraMode. */
USTRUCT(BlueprintType)
struct FGCFCameraModeRequest
{
	GENERATED_BODY()

	/** The mode to use. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GCF|Camera")
	TSubclassOf<UGCFCameraMode> CameraMode;

	/** The actor to look at. If not set, the camera looks at its owner. If this actor is destroyed, the request is removed. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GCF|Camera")
	TObjectPtr<AActor> TargetActor;

	/** The request with the highest priority is used. If several have the same priority, the last one is used. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GCF|Camera")
	int32 Priority = 0;

	/** If false, the mode only changes the view. The cursor and the direction of the movement stay as they are. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GCF|Camera")
	bool bApplyPolicy = true;
};

/** Identifies a request, to remove it again. */
USTRUCT(BlueprintType)
struct FGCFCameraModeHandle
{
	GENERATED_BODY()

	bool IsValid() const { return Id != 0; }

private:
	friend class UGCFCameraComponent;

	int32 Id = 0;
};

/** A request that was added to a camera. Does not keep the target alive. */
USTRUCT()
struct FGCFActiveCameraModeRequest
{
	GENERATED_BODY()

	UPROPERTY()
	TSubclassOf<UGCFCameraMode> CameraMode;

	/** Null if the camera looks at its owner. */
	TWeakObjectPtr<AActor> TargetActor;

	int32 Id = 0;
	int32 Priority = 0;
	bool bApplyPolicy = true;
};
