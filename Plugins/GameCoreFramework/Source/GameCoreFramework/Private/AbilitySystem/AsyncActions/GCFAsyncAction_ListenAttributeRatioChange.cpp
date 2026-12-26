// Copyright (c) 2026 munimaru62o. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "AbilitySystem/AsyncActions/GCFAsyncAction_ListenAttributeRatioChange.h"
#include "AbilitySystemComponent.h"


UGCFAsyncAction_ListenAttributeRatioChange* UGCFAsyncAction_ListenAttributeRatioChange::ListenForAttributeRatioChange(UAbilitySystemComponent* ASC, FGameplayAttribute Attribute, FGameplayAttribute MaxAttribute)
{
	if (!IsValid(ASC) || !Attribute.IsValid() || !MaxAttribute.IsValid()) {
		return nullptr;
	}

	UGCFAsyncAction_ListenAttributeRatioChange* Action = NewObject<UGCFAsyncAction_ListenAttributeRatioChange>();
	Action->TargetASC = ASC;
	Action->TargetAttribute = Attribute;
	Action->TargetMaxAttribute = MaxAttribute;

	return Action;
}

void UGCFAsyncAction_ListenAttributeRatioChange::Activate()
{
	if (IsValid(TargetASC)) {
		TargetASC->GetGameplayAttributeValueChangeDelegate(TargetAttribute).AddUObject(this, &ThisClass::OnAttributeChanged);
		TargetASC->GetGameplayAttributeValueChangeDelegate(TargetMaxAttribute).AddUObject(this, &ThisClass::OnAttributeChanged);
		BroadcastValues();
	} else {
		SetReadyToDestroy();
	}
}

void UGCFAsyncAction_ListenAttributeRatioChange::SetReadyToDestroy()
{
	if (IsValid(TargetASC)) {
		TargetASC->GetGameplayAttributeValueChangeDelegate(TargetAttribute).RemoveAll(this);
		TargetASC->GetGameplayAttributeValueChangeDelegate(TargetMaxAttribute).RemoveAll(this);
	}
	Super::SetReadyToDestroy();
}

void UGCFAsyncAction_ListenAttributeRatioChange::OnAttributeChanged(const FOnAttributeChangeData& Data)
{
	BroadcastValues();
}

void UGCFAsyncAction_ListenAttributeRatioChange::BroadcastValues()
{
	if (IsValid(TargetASC)) {
		float CurrentValue = TargetASC->GetNumericAttribute(TargetAttribute);
		float MaxValue = TargetASC->GetNumericAttribute(TargetMaxAttribute);

		float Ratio = 0.0f;
		if (MaxValue > 0.0f) {
			Ratio = CurrentValue / MaxValue;
		}

		Changed.Broadcast(CurrentValue, MaxValue, Ratio);
	}
}