// Copyright (c) 2026 munimaru62o. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "LoadingProcessInterface.h"
#include "Subsystems/GameInstanceSubsystem.h"

#include "GCFLoadingScreenSubsystem.generated.h"

/**
 * @brief Keeps the loading screen of CommonLoadingScreen visible until the current Experience is loaded.
 *
 * Registers itself with ULoadingScreenManager when the game instance starts, so it is already in place
 * when a GameState is created or replicated.
 */
UCLASS()
class UGCFLoadingScreenSubsystem final : public UGameInstanceSubsystem, public ILoadingProcessInterface
{
	GENERATED_BODY()

public:
	//~USubsystem interface
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	//~End of USubsystem interface

	//~ILoadingProcessInterface interface
	virtual bool ShouldShowLoadingScreen(FString& OutReason) const override;
	//~End of ILoadingProcessInterface
};
