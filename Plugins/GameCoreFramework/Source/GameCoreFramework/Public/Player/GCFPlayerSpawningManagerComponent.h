// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "Components/GameStateComponent.h"
#include "Messages/GCFMessageTypes.h"
#include "GCFPlayerSpawningManagerComponent.generated.h"

struct FGCFRespawnRequestMessage;

/**
 * @class UGCFPlayerSpawningManagerComponent
 *
 *	GameStateComponent responsible for handling player respawn requests.
 *	Listens for FGCFRespawnRequestMessage broadcasts (e.g. from a respawn-request ability),
 *	waits MinRespawnDelay before restarting the player via the authoritative GameMode.
 *	Server-only: all logic is guarded by GetOwner()->HasAuthority().
 */
UCLASS()
class GAMECOREFRAMEWORK_API UGCFPlayerSpawningManagerComponent : public UGameStateComponent
{
	GENERATED_BODY()

public:
	UGCFPlayerSpawningManagerComponent(const FObjectInitializer& ObjectInitializer);

	/** UActorComponent */
	virtual void InitializeComponent() override;
	virtual void BeginPlay();
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason);
	/** ~UActorComponent */

protected:
	void OnRespawnRequestMessage(FGameplayTag Channel, const FGCFRespawnRequestMessage& Message);
	void ExecuteRespawn(TWeakObjectPtr<APlayerController> WeakPC);

protected:
	UPROPERTY(EditDefaultsOnly, Category = "Respawn")
	float MinRespawnDelay = 3.0f;

protected:
	UPROPERTY()
	TMap<TWeakObjectPtr<APlayerController>, FTimerHandle> PendingRespawnTimers;

	TUniquePtr<FGCFMessageSubscription> MessageHandle;
};