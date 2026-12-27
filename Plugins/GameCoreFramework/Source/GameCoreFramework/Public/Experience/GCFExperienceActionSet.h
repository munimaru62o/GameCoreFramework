// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "Engine/DataAsset.h"
#include "GCFExperienceActionSet.generated.h"

class UGameFeatureAction;

/**
 * Definition of a set of actions to perform as part of entering an experience
 */
UCLASS(BlueprintType, NotBlueprintable)
class UGCFExperienceActionSet : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UGCFExperienceActionSet();

	//~UObject interface
#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(class FDataValidationContext& Context) const override;
#endif
	//~End of UObject interface

	//~UPrimaryDataAsset interface
#if WITH_EDITORONLY_DATA
	virtual void UpdateAssetBundleData() override;
#endif
	//~End of UPrimaryDataAsset interface

	/** Returns false if this build has to ignore the set. */
	bool IsUsedInThisBuild() const
	{
#if UE_BUILD_SHIPPING
		return !bExcludeFromShipping;
#else
		return true;
#endif
	}

public:
	/** Ignores the whole set in Shipping builds. Use it for sets that only contain debug features. */
	UPROPERTY(EditAnywhere, Category="Build")
	bool bExcludeFromShipping = false;

	// List of actions to perform as this experience is loaded/activated/deactivated/unloaded
	UPROPERTY(EditAnywhere, Instanced, Category="Actions to Perform")
	TArray<TObjectPtr<UGameFeatureAction>> Actions;

	// List of Game Feature Plugins this experience wants to have active
	UPROPERTY(EditAnywhere, Category="Feature Dependencies")
	TArray<FString> GameFeaturesToEnable;
};
