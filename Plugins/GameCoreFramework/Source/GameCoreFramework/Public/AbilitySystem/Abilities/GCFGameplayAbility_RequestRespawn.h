// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "AbilitySystem/GCFGameplayAbility.h"
#include "GCFGameplayAbility_RequestRespawn.generated.h"

struct FGameplayAbilityActorInfo;
struct FGameplayEventData;

/**
 * UGCFGameplayAbility_RequestRespawn
 *
 *	Gameplay ability used to request a respawn while the owning PlayerState has no possessed Pawn.
 *	Broadcasts a respawn request message and is intended to be granted persistently on the PlayerState
 *	so it remains activatable even after the avatar Pawn has been destroyed.
 */
UCLASS()
class GAMECOREFRAMEWORK_API UGCFGameplayAbility_RequestRespawn : public UGCFGameplayAbility
{
	GENERATED_BODY()

public:
	UGCFGameplayAbility_RequestRespawn(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

protected:
	virtual bool CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags, const FGameplayTagContainer* TargetTags, FGameplayTagContainer* OptionalRelevantTags) const override;
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
};
