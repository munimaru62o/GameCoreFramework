// Copyright Epic Games, Inc. All Rights Reserved.

#include "UI/GCFHUDLayout.h"

#include "GCFShared.h"
#include "CommonUIExtensions.h"
#include "Input/CommonUIInputTypes.h"
#include "UI/GCFActivatableWidget.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(GCFHUDLayout)

UGCFHUDLayout::UGCFHUDLayout(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
}

void UGCFHUDLayout::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	RegisterUIActionBinding(FBindUIActionArgs(FUIActionTag::ConvertChecked(GCFGameplayTags::UI_Action_Escape), false, FSimpleDelegate::CreateUObject(this, &ThisClass::HandleEscapeAction)));
}

void UGCFHUDLayout::HandleEscapeAction()
{
	if (ensure(!EscapeMenuClass.IsNull())) {
		UCommonUIExtensions::PushStreamedContentToLayer_ForPlayer(GetOwningLocalPlayer(), GCFGameplayTags::UI_Layer_Menu, EscapeMenuClass);
	}
}
