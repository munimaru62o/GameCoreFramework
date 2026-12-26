// Copyright (c) 2026 munimaru62o. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "GCFAbilityTypes.generated.h"


class UGameplayEffect;


USTRUCT(BlueprintType)
struct FGCFEffectPayload
{
	GENERATED_USTRUCT_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GCF|Ability|Payload")
	TSubclassOf<UGameplayEffect> EffectClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GCF|Ability|Payload", meta = (Categories = "SetByCaller"))
	TMap<FGameplayTag, float> SetByCallerMagnitudes;
};