# Bind Input in a Component

English | [日本語](../../ja/guides/bind_input.md)

This page binds a key in a C++ component of a pawn. The example turns on a light.
For the design, see [Input](../architecture.md#input).

To activate an ability with a key, no code is needed. See [Add an Ability](add_ability.md).

- [1. Write the Component](#1-write-the-component)
- [2. Assign a Key](#2-assign-a-key)
- [Components of the Controller](#components-of-the-controller)

## 1. Write the Component

The component waits until the pawn is possessed and ready, and then sends a binding request. A request is ignored if there is no controller.

The example needs these modules in your `Build.cs`: `GameCoreFramework`, `EnhancedInput`, `GameplayTags` and `ModularGameplay`.

```cpp
// MyLightComponent.h
#pragma once

#include "Components/PawnComponent.h"
#include "Input/GCFInputTypes.h"
#include "System/Binder/GCFContextBinder.h"
#include "System/Lifecycle/GCFStateTypes.h"
#include "MyLightComponent.generated.h"

class IGCFInputConfigProvider;
class UGCFInputComponent;

UCLASS(meta = (BlueprintSpawnableComponent))
class UMyLightComponent : public UPawnComponent
{
	GENERATED_BODY()

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void HandlePawnReadyStateChanged(const FGCFPawnReadyStateSnapshot& Snapshot);
	TArray<FGCFBindingReceipt> BindInput(UGCFInputComponent* InputComponent, TScriptInterface<IGCFInputConfigProvider> Provider);
	void ToggleLight();

	TUniquePtr<FGCFContextBinder> ReadyStateBinder;
	EGCFPawnReadyState CachedState = EGCFPawnReadyState::None;
};
```

```cpp
// MyLightComponent.cpp
#include "MyLightComponent.h"

#include "Common/GCFBitmaskUtils.h"
#include "Common/GCFMacros.h"
#include "Components/GameFrameworkComponentManager.h"
#include "Input/GCFInputComponent.h"
#include "Input/GCFInputConfigProvider.h"
#include "NativeGameplayTags.h"
#include "System/Binder/GCFPawnReadyStateBinder.h"

UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_InputTag_Light, "InputTag.Light");

void UMyLightComponent::BeginPlay()
{
	Super::BeginPlay();

	if (UGameFrameworkComponentManager* Manager = UGameFrameworkComponentManager::GetForActor(GetOwner()))
	{
		// Calls the function with the current state, and again on every change.
		ReadyStateBinder = FGCFPawnReadyStateBinder::CreateBinder(Manager, GetPawn<APawn>(),
			FGCFOnPawnReadyStateChangedNative::FDelegate::CreateUObject(this, &ThisClass::HandlePawnReadyStateChanged));
	}
}

void UMyLightComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	ReadyStateBinder.Reset();
	Super::EndPlay(EndPlayReason);
}

void UMyLightComponent::HandlePawnReadyStateChanged(const FGCFPawnReadyStateSnapshot& Snapshot)
{
	const EGCFPawnReadyState Required = EGCFPawnReadyState::Possessed | EGCFPawnReadyState::GamePlay;
	if (GCF::Bitmask::HasFlagsChanged(CachedState, Snapshot.State, Required) && GCF::Bitmask::AreFlagsSet(Snapshot.State, Required))
	{
		GCF_REGISTER_INPUT_BINDING(this, &ThisClass::BindInput);
	}
	CachedState = Snapshot.State;
}

TArray<FGCFBindingReceipt> UMyLightComponent::BindInput(UGCFInputComponent* InputComponent, TScriptInterface<IGCFInputConfigProvider> Provider)
{
	TArray<FGCFBindingReceipt> Receipts;
	for (const UGCFInputConfig* Config : Provider->GetInputConfigList())
	{
		FGCFInputBinder Binder(InputComponent, Config, Receipts);
		Binder.Bind(TAG_InputTag_Light, ETriggerEvent::Started, this, &ThisClass::ToggleLight);
	}
	return Receipts;
}

void UMyLightComponent::ToggleLight()
{
	// Turn the light on or off.
}
```

The bindings are removed automatically when the player leaves the pawn.

## 2. Assign a Key

1. Add the component to the pawn.
2. Create an Input Action of the type **Digital (bool)**, and add it with a key to a mapping context of the pawn data.
3. Add an entry with the action and the tag `InputTag.Light` to **Native Input Actions** of the pawn's input config. Without it, nothing is bound.

## Components of the Controller

A component of the PlayerController does not have to wait. It can send the request in `BeginPlay`, like `UGCFLocomotionDirectionComponent`. It receives the input configs of the player, which the **Add Input Binds** action of the Experience adds.
