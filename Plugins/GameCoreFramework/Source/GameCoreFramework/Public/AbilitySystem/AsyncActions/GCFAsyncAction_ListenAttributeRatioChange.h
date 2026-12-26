// Copyright (c) 2026 munimaru62o. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintAsyncActionBase.h"
#include "AttributeSet.h"
#include "GameplayEffectTypes.h"
#include "GCFAsyncAction_ListenAttributeRatioChange.generated.h"

class UAbilitySystemComponent;


DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnAttributeRatioChangedDelegate, float, CurrentValue, float, MaxValue, float, Ratio);


/**
 * Blueprint asynchronous action node to listen for changes to a pair of Gameplay Attributes (Current and Max).
 *
 * This node monitors both the base attribute (e.g., Health) and its maximum counterpart (e.g., MaxHealth).
 * It automatically calculates and broadcasts the normalized ratio (Current / Max) alongside the raw values.
 * Ideal for driving UI progress bars or circular gauges efficiently without needing manual calculations in Blueprint.
 */
UCLASS()
class GAMECOREFRAMEWORK_API UGCFAsyncAction_ListenAttributeRatioChange : public UBlueprintAsyncActionBase
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, meta = (BlueprintInternalUseOnly = "true"))
	static UGCFAsyncAction_ListenAttributeRatioChange* ListenForAttributeRatioChange(UAbilitySystemComponent* ASC, FGameplayAttribute Attribute, FGameplayAttribute MaxAttribute);

	virtual void Activate() override;
	virtual void SetReadyToDestroy() override;

	UPROPERTY(BlueprintAssignable)
	FOnAttributeRatioChangedDelegate Changed;

private:
	void OnAttributeChanged(const FOnAttributeChangeData& Data);

	void BroadcastValues();

	UPROPERTY()
	TObjectPtr<UAbilitySystemComponent> TargetASC;

	FGameplayAttribute TargetAttribute;
	FGameplayAttribute TargetMaxAttribute;
};

