// Copyright (c) 2026 munimaru62o. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintAsyncActionBase.h"
#include "AttributeSet.h"
#include "GameplayEffectTypes.h"
#include "GCFAsyncAction_ListenAttributeChange.generated.h"

class UAbilitySystemComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnAttributeChangedDelegate, float, NewValue, float, OldValue);


/**
 * Blueprint asynchronous action node to listen for changes to a specific Gameplay Attribute.
 *
 * This node allows Blueprint graphs (such as UMG Widgets) to bind to an Ability System Component
 * and receive execution events whenever the specified attribute's value changes.
 * Useful for dynamically updating UI elements like status text or simple counters.
 */
UCLASS()
class GAMECOREFRAMEWORK_API UGCFAsyncAction_ListenAttributeChange : public UBlueprintAsyncActionBase
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, meta = (BlueprintInternalUseOnly = "true"))
	static UGCFAsyncAction_ListenAttributeChange* ListenForAttributeChange(UAbilitySystemComponent* ASC, FGameplayAttribute Attribute);

	virtual void Activate() override;
	virtual void SetReadyToDestroy() override;

	UPROPERTY(BlueprintAssignable)
	FOnAttributeChangedDelegate Changed;

private:
	void OnAttributeChanged(const FOnAttributeChangeData& Data);

	UPROPERTY()
	TObjectPtr<UAbilitySystemComponent> TargetASC;

	FGameplayAttribute TargetAttribute;
};

