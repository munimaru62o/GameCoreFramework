// Copyright (c) 2026 munimaru62o. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "AbilitySystem/AsyncActions/GCFAsyncAction_ListenAttributeChange.h"
#include "AbilitySystemComponent.h"

UGCFAsyncAction_ListenAttributeChange* UGCFAsyncAction_ListenAttributeChange::ListenForAttributeChange(UAbilitySystemComponent* ASC, FGameplayAttribute Attribute)
{
	if (!IsValid(ASC) || !Attribute.IsValid()) {
		return nullptr;
	}

	UGCFAsyncAction_ListenAttributeChange* Action = NewObject<UGCFAsyncAction_ListenAttributeChange>();
	Action->TargetASC = ASC;
	Action->TargetAttribute = Attribute;
	return Action;
}

void UGCFAsyncAction_ListenAttributeChange::Activate()
{
	if (IsValid(TargetASC)) {
		TargetASC->GetGameplayAttributeValueChangeDelegate(TargetAttribute).AddUObject(this, &ThisClass::OnAttributeChanged);
		float InitialValue = TargetASC->GetNumericAttribute(TargetAttribute);
		Changed.Broadcast(InitialValue, InitialValue);
	} else {
		SetReadyToDestroy();
	}
}

void UGCFAsyncAction_ListenAttributeChange::SetReadyToDestroy()
{
	if (IsValid(TargetASC)) {
		TargetASC->GetGameplayAttributeValueChangeDelegate(TargetAttribute).RemoveAll(this);
	}
	Super::SetReadyToDestroy();
}

void UGCFAsyncAction_ListenAttributeChange::OnAttributeChanged(const FOnAttributeChangeData& Data)
{
	Changed.Broadcast(Data.NewValue, Data.OldValue);
}

