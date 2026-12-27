# Add a Pawn

[English](../../en/guides/add_pawn.md) | 日本語

このページでは、新しいポーンを追加し、プレイヤーがそれに切り替えられるようにする方法を説明します。
設計の背景については、[移動とカメラ](../architecture.md#移動とカメラ)を参照してください。

- [基底クラスの選択](#基底クラスの選択)
- [ポーンの作成](#ポーンの作成)
- [ポーンの使用](#ポーンの使用)
- [独自の移動処理の実装](#独自の移動処理の実装)
- [別の基底クラスを使用する場合](#別の基底クラスを使用する場合)

## 基底クラスの選択

| 基底クラス | 移動システム | プラグイン |
| :--- | :--- | :--- |
| `AGCFCharacterWithAbilities` | `CharacterMovementComponent` | `GameCoreFramework` |
| `AGCFPawnWithAbilities` | なし（移動コンポーネントを追加するか、独自に実装） | `GameCoreFramework` |
| `AGCFHumanoidWithAbilities` | Mover（カプセルとスケルタルメッシュ付き） | `GCFMover` |
| `AGCFAvatarPawnWithAbilities` | Mover（スケルタルメッシュと任意のコリジョン付き） | `GCFMover` |
| `AGCFWheeledVehiclePawn` | Chaos ビークル | `GCFVehicles` |

ビークルを除き、Ability System を持たないポーン向けに `WithAbilities` が付かないクラスも用意されています。

## ポーンの作成

1. 基底クラスから Blueprint クラスを作成します。
2. ジャンプやしゃがみを行うポーンの場合は、`GCFLocomotionActionComponent` を追加します。
3. `GCFPawnData` クラスのデータアセットを作成し、作成した Blueprint を **Pawn Class** に設定します。
4. Pawn Data で入力、カメラ、アビリティを設定します。これらのアセットは複数のポーンで共有できます。

   | プロパティ | 内容 |
   | :--- | :--- |
   | Ability Sets | このポーンの[アビリティ](add_ability.md) |
   | Default Mapping Contexts | このポーンを操作している間だけ有効になるキー |
   | Input Config | このポーンに属する入力のタグ |
   | Default Camera Mode | カメラ |
   | Movement Config | 速度や加速度（任意） |

移動と視点操作については、ここに Input Config を設定する必要はありません。これらはプレイヤーに属し、すべてのポーンで機能しますが、対応するキーが有効な Mapping Context に含まれている必要があります。

## ポーンの使用

ゲーム開始時からそのポーンを使用するには、その Pawn Data を Experience の **Default Pawn Data** に設定します。

プレイ中にそのポーンへ切り替える手順は以下の通りです。

1. マップ上にポーンを配置します。
2. ポーンの `GCFPawnExtensionComponent` を選択し、**Pawn Data** を設定します。Pawn Data がないポーンは入力もアビリティも受け取りません。
3. サーバー上で PlayerController の **Possess** を呼び出します。

ポーンの切り替えに合わせて、入力・アビリティ・カメラも切り替わります。

プレイ中にポーンをスポーンする場合は、手順 2 の代わりにサーバー上でコンポーネントの `SetPawnData` を呼び出してください。この処理は各ポーンにつき一度だけ機能します。

## 独自の移動処理の実装

`AGCFPawnWithAbilities` からクラスを派生させ、必要な `IGCFLocomotionInputHandler` の関数をオーバーライドします。コントローラー側で新しいクラスを意識する必要はありません。

この例では、プロジェクトの `Build.cs` に `GameCoreFramework`、`AIModule`、`EnhancedInput`、`GameplayAbilities`、`GameplayTags`、`ModularGameplay`、`ModularGameplayActors` の各モジュールが必要です。

```cpp
// Hoverboard.h
#pragma once

#include "Actor/Pawn/GCFPawnWithAbilities.h"
#include "Hoverboard.generated.h"

UCLASS()
class AHoverboard : public AGCFPawnWithAbilities
{
	GENERATED_BODY()

public:
	AHoverboard(const FObjectInitializer& ObjectInitializer);

	virtual void Tick(float DeltaSeconds) override;
	virtual void HandleMoveInput_Implementation(const FVector2D& InputValue, const FRotator& MovementRotation) override;

private:
	FVector MoveIntent = FVector::ZeroVector;
	FVector CurrentVelocity = FVector::ZeroVector;
};
```

```cpp
// Hoverboard.cpp
#include "Hoverboard.h"

AHoverboard::AHoverboard(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	// 基底クラスは Tick しません。
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = true;
}

void AHoverboard::HandleMoveInput_Implementation(const FVector2D& InputValue, const FRotator& MovementRotation)
{
	// X が前後（Forward）、Y が左右（Right）。キーが離されるとゼロベクトルになります。
	MoveIntent = MovementRotation.RotateVector(FVector(InputValue.X, InputValue.Y, 0.0));
}

void AHoverboard::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	// 浮遊物のように徐々に加減速します。
	CurrentVelocity = FMath::VInterpTo(CurrentVelocity, MoveIntent * 1200.0, DeltaSeconds, 1.5f);
	AddActorWorldOffset(CurrentVelocity * DeltaSeconds, true);
}
```

> [!IMPORTANT]
> `HandleMoveInput` はプレイヤーのマシン上でのみ呼び出されるため、この例ではそのマシン上でのみ移動します。エンジンの `FloatingPawnMovement` も同様の制限があります。マルチプレイヤーに対応させるには、移動処理をサーバーへ送信する `CharacterMovementComponent`、Mover、または Chaos ビークルを使用するか、通信処理を独自に実装してください。

## 別の基底クラスを使用する場合

ポーンを GCF のクラスから派生させられない場合は、以下の要素をポーンに追加してください。`GCFVehicles` プラグインの `AGCFWheeledVehiclePawn` が実装例となります。

| 要素 | 用途 |
| :--- | :--- |
| `UGCFPawnExtensionComponent`、`UGCFPawnReadyStateComponent` | Pawn Data、入力、アビリティ |
| `UGCFPawnInputBridgeComponent` | ポーンの入力 |
| `UGCFCameraComponent` | カメラモード |
| `IGCFLocomotionInputHandler` | 移動入力 |

また、ポーンから `UGCFPawnExtensionComponent` にコントローラーの状態を通知する必要があります。

| 関数内 | 呼び出す関数 |
| :--- | :--- |
| `PossessedBy`、`OnRep_Controller` | `OnControllerAssigned` |
| `UnPossessed` | `HandleControllerChanged` |
| `OnRep_PlayerState` | `HandlePlayerStateReplicated` |
