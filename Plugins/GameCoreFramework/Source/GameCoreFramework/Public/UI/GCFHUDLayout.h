// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "GCFActivatableWidget.h"

#include "GCFHUDLayout.generated.h"

class UCommonActivatableWidget;
class UObject;

/**
 * UGCFHUDLayout
 *
 *	Widget used to lay out the player's HUD (typically specified by an Add Widgets action in the experience)
 */
UCLASS(Abstract, BlueprintType, Blueprintable, Meta = (DisplayName = "GCF HUD Layout", Category = "GCF|HUD"))
class GAMECOREFRAMEWORK_API UGCFHUDLayout : public UGCFActivatableWidget
{
	GENERATED_BODY()

public:

	UGCFHUDLayout(const FObjectInitializer& ObjectInitializer);

	virtual void NativeOnInitialized() override;

protected:
	void HandleEscapeAction();

	/**
	 * The menu to be displayed when the user presses the "Pause" or "Escape" button
	 */
	UPROPERTY(EditDefaultsOnly)
	TSoftClassPtr<UCommonActivatableWidget> EscapeMenuClass;
};
