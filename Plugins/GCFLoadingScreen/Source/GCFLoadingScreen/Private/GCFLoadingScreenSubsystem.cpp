// Copyright (c) 2026 munimaru62o. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "GCFLoadingScreenSubsystem.h"

#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Experience/GCFExperienceManagerComponent.h"
#include "GameFramework/GameStateBase.h"
#include "LoadingScreenManager.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(GCFLoadingScreenSubsystem)

bool UGCFLoadingScreenSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	// ULoadingScreenManager does not exist on dedicated servers.
	return Super::ShouldCreateSubsystem(Outer) && !CastChecked<UGameInstance>(Outer)->IsDedicatedServerInstance();
}

void UGCFLoadingScreenSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	if (ULoadingScreenManager* LoadingScreenManager = Collection.InitializeDependency<ULoadingScreenManager>())
	{
		LoadingScreenManager->RegisterLoadingProcessor(this);
	}
}

void UGCFLoadingScreenSubsystem::Deinitialize()
{
	if (ULoadingScreenManager* LoadingScreenManager = UGameInstance::GetSubsystem<ULoadingScreenManager>(GetGameInstance()))
	{
		LoadingScreenManager->UnregisterLoadingProcessor(this);
	}

	Super::Deinitialize();
}

bool UGCFLoadingScreenSubsystem::ShouldShowLoadingScreen(FString& OutReason) const
{
	const UWorld* World = GetGameInstance()->GetWorld();
	const AGameStateBase* GameState = World ? World->GetGameState() : nullptr;
	const UGCFExperienceManagerComponent* ExperienceManager = GameState ? GameState->FindComponentByClass<UGCFExperienceManagerComponent>() : nullptr;

	// Maps that do not use a GCF game state have no Experience to wait for.
	if (ExperienceManager && !ExperienceManager->IsExperienceLoaded())
	{
		OutReason = TEXT("Experience still loading");
		return true;
	}

	return false;
}
