# Bind Input in a Component

[English](../../en/guides/bind_input.md) | 日本語

このページでは、ポーンの C++ コンポーネントでキー入力をバインドする方法を説明します。例としてライトのオン／オフを切り替えます。
設計の背景については、[入力](../architecture.md#入力)を参照してください。

キー入力でアビリティを発動するだけであればコードは不要です。[アビリティを追加する](add_ability.md)を参照してください。

- [1. コンポーネントの作成](#1-コンポーネントの作成)
- [2. キーの割り当て](#2-キーの割り当て)
- [コントローラー上のコンポーネント](#コントローラー上のコンポーネント)

## 1. コンポーネントの作成

コンポーネントはポーンが憑依され、準備が整うまで待機してからバインド要求を送信します。コントローラーが存在しない場合、要求は無視されます。

この例では、プロジェクトの `Build.cs` に `GameCoreFramework`、`EnhancedInput`、`GameplayTags`、`ModularGameplay` の各モジュールが必要です。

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
		// 現在のステートで即座に呼ばれ、以降ステートが変化するたびに呼ばれます。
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
	// ライトのオン／オフを切り替えます。
}
```

プレイヤーがポーンから離れると、バインドは自動的に解除されます。

## 2. キーの割り当て

1. ポーンにこのコンポーネントを追加します。
2. 値型が **Digital (bool)** の Input Action を作成し、キーとあわせて Pawn Data の Mapping Context に追加します。
3. ポーンの Input Config にある **Native Input Actions** に、作成したアクションと `InputTag.Light` タグのエントリを追加します。これがないとバインドされません。

## コントローラー上のコンポーネント

PlayerController 上のコンポーネントは待機する必要はありません。`UGCFLocomotionDirectionComponent` のように `BeginPlay` 内で要求を送信できます。受け取る Input Config は、Experience の **Add Input Binds** アクションによって追加されたプレイヤー側のものになります。
