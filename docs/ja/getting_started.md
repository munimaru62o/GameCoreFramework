# Getting Started

[English](../en/getting_started.md) | 日本語

このページでは、ご自身のプロジェクトに GCF を追加し、動かせるキャラクターを作成します。
GCF を試すだけであれば、代わりに[サンプルプロジェクトを実行](../../README_ja.md#サンプルプロジェクトの実行)してください。

- [要件](#要件)
- [1. プラグインのコピー](#1-プラグインのコピー)
- [2. アセットの作成](#2-アセットの作成)
- [3. 設定ファイル（Config）の編集](#3-設定ファイルconfigの編集)
- [4. プレイ](#4-プレイ)
- [オプション設定](#オプション設定)
- [トラブルシューティング](#トラブルシューティング)

## 要件

- Unreal Engine 5.9 以降
- プラグインをソースからビルドするため、C++ プロジェクトであること。Blueprint のみのプロジェクトの場合は、先に C++ クラスを追加してください。

## 1. プラグインのコピー

[最新のリリース](https://github.com/munimaru62o/GameCoreFramework/releases/latest)から `GameCoreFramework-<version>.zip` をダウンロードし、その中の `Plugins` フォルダから、以下のフォルダをプロジェクトの `Plugins` フォルダにコピーします。

- `GameCoreFramework`
- `CommonGame`
- `CommonUser`
- `GameplayMessageRouter`
- `ModularGameplayActors`
- `UIExtension`

必要に応じて、以下のオプションプラグインもコピーしてください。

| プラグイン | 追加される機能 | 追加で必要なプラグイン |
| :--- | :--- | :--- |
| `GCFCombat` | 体力、ダメージと回復、死亡、死体のクリーンアップ、リスポーン | - |
| `GCFInteraction` | カメラ前方またはカーソル下のオブジェクトの検索と、それらにインタラクトするアビリティ | - |
| `GCFMover` | エンジンの `Mover` プラグインを使用した移動（`AGCFAvatarPawn`、`AGCFHumanoid` およびそれらのコンポーネント）。`CharacterMovementComponent` を使用するキャラクターには不要 | エンジンの `Mover` プラグイン。実験的機能（Experimental）であり、`NetworkPrediction` や `PoseSearch` などの他プラグインも有効化されます |
| `GCFVehicles` | ビークル（車両） | エンジンの `ChaosVehiclesPlugin` |
| `GCFLoadingScreen` | Experience のロードが完了するまで表示されるローディングスクリーン | `CommonLoadingScreen` および `CommonStartupLoadingScreen` |

`.uproject` ファイルに `GameCoreFramework` と使用するオプションプラグインを追加します。依存しているプラグインは自動的に有効になります。

```json
"Plugins": [
	{ "Name": "GameCoreFramework", "Enabled": true },
	{ "Name": "GCFCombat", "Enabled": true }
]
```

C++ からこれらのクラスを使用する場合は、`Build.cs` の依存モジュールにも追加してください。GCF のポーン、コントローラー、PlayerState、GameMode、アビリティを継承するには、以下のリストで十分です。

```csharp
PrivateDependencyModuleNames.AddRange(new string[]
{
	"GameCoreFramework",
	"AIModule",
	"EnhancedInput",
	"GameplayAbilities",
	"GameplayTags",
	"GameplayTasks",
	"ModularGameplay",
	"ModularGameplayActors",
});
```

- `GCFCombat` など、使用するオプションプラグインの名前も追加してください。
- `UGCFGameInstance` や `UGCFActivatableWidget` を継承する場合は、`CommonGame`、`CommonUI`、`CommonUser`、`UMG` も追加してください。

モジュールが不足していると、ゲームビルドは成功してもエディタビルドが `unresolved external symbol` で失敗します。リストに漏れがないかエディタをビルドして確認してください。

プロジェクトをビルドし、エディタを開きます。

## 2. アセットの作成

以下のアセットを `Content/GCF` に作成します。別のフォルダや名前を使用する場合は、ステップ 3 のパスも変更してください。
データアセットを作成するには、**Miscellaneous > Data Asset** を選択し、対象のクラスを指定します。

### Game Data

`GCFGameData` クラスのデータアセットを `DA_GameData` という名前で作成します。中身は空のままで構いません。

### Input（入力）

1. 値型（Value Type）が **Axis2D (Vector2D)** の Input Action を2つ（`IA_Move`、`IA_Look`）と、**Digital (bool)** のものを1つ（`IA_Jump`）作成します。
2. 以下のキー設定で Input Mapping Context `IMC_Default` を作成します。

   | アクション | キー | Modifiers（修飾子） |
   | :--- | :--- | :--- |
   | `IA_Move` | W | - |
   | `IA_Move` | S | Negate |
   | `IA_Move` | D | Swizzle Input Axis Values (YXZ) |
   | `IA_Move` | A | Negate, Swizzle Input Axis Values (YXZ) |
   | `IA_Look` | Mouse XY 2D-Axis | - |
   | `IA_Jump` | Space Bar | - |

   `IA_Move` では、X が前後（Forward）、Y が左右（Right）です。

3. `GCFInputConfig` クラスのデータアセットを2つ作成します。これらはアクションとゲームプレイタグを紐づけます。**Native Input Actions** に以下の項目を追加してください。

   | アセット | Input Action | Input Tag |
   | :--- | :--- | :--- |
   | `DA_InputConfig_Player` | `IA_Move` | `InputTag.Move` |
   | `DA_InputConfig_Player` | `IA_Look` | `InputTag.Look.Mouse` |
   | `DA_InputConfig_Pawn` | `IA_Jump` | `InputTag.Jump` |

   前者はすべてのポーンで共通の入力用、後者は特定のポーン固有の入力用です。

### Character（キャラクター）

1. `GCFCameraMode_ThirdPerson` を親クラスとする Blueprint クラスを作成し、`BP_CameraMode` と名付けます。**Target Offset X**、**Y**、**Z** でカメラ位置を設定します。サンプルでは X = -400、Z = 50 を使用しています。
2. `GCFCharacterWithAbilities` を親クラスとする Blueprint クラスを作成し、`BP_Character` と名付けます。ジャンプやしゃがみを処理する `GCFLocomotionActionComponent` を追加します。メッシュがあれば設定してください。
3. `GCFPawnData` クラスのデータアセットを作成し、`DA_PawnData` と名付けます。

   | プロパティ | 値 |
   | :--- | :--- |
   | Pawn Class | `BP_Character` |
   | Default Mapping Contexts | `IMC_Default` |
   | Input Config | `DA_InputConfig_Pawn` |
   | Default Camera Mode | `BP_CameraMode` |

### Experience（エクスペリエンス）

Experience はマップで使用される構成を定義します。

1. `GCFExperienceDefinition` を親クラスとする **Blueprint クラス** を作成し、`BP_Experience` と名付けます。このクラスのデータアセットは使用できません。
2. **Default Pawn Data** に `DA_PawnData` を設定します。
3. **Actions** に以下の2つのエントリを追加します。
   - **Add Components**: 以下の2つのコンポーネントを `GCFPlayerController` に追加します（クライアントのみ）。
     - `GCFLocomotionDirectionComponent`（移動入力を処理）
     - `GCFCameraControlComponent`（カメラ入力を処理）
   - **Add Input Binds**: `DA_InputConfig_Player` を追加します。

## 3. 設定ファイル（Config）の編集

エディタを閉じ、プロジェクトの `Config` フォルダ内にある各ファイルに以下の設定を追加します。すでにセクションが存在する場合は、そのセクション内に追記してください。

`DefaultEngine.ini`:

```ini
[/Script/EngineSettings.GameMapsSettings]
GameInstanceClass=/Script/GameCoreFramework.GCFGameInstance
GlobalDefaultGameMode=/Script/GameCoreFramework.GCFGameMode

[/Script/Engine.Engine]
AssetManagerClassName=/Script/GameCoreFramework.GCFAssetManager
LocalPlayerClassName=/Script/CommonGame.CommonLocalPlayer
WorldSettingsClassName=/Script/GameCoreFramework.GCFWorldSettings
GameViewportClientClassName=/Script/GameCoreFramework.GCFGameViewportClient
```

`DefaultInput.ini`:

```ini
[/Script/Engine.InputSettings]
DefaultPlayerInputClass=/Script/EnhancedInput.EnhancedPlayerInput
DefaultInputComponentClass=/Script/GameCoreFramework.GCFInputComponent
```

`DefaultGame.ini`:

```ini
[/Script/Engine.AssetManagerSettings]
+PrimaryAssetTypesToScan=(PrimaryAssetType="GCFGameData",AssetBaseClass="/Script/GameCoreFramework.GCFGameData",bHasBlueprintClasses=False,bIsEditorOnly=False,Directories=((Path="/Game/GCF")),Rules=(CookRule=AlwaysCook))
+PrimaryAssetTypesToScan=(PrimaryAssetType="GCFExperienceDefinition",AssetBaseClass="/Script/GameCoreFramework.GCFExperienceDefinition",bHasBlueprintClasses=True,bIsEditorOnly=False,Directories=((Path="/Game/GCF")),Rules=(CookRule=AlwaysCook))
+PrimaryAssetTypesToScan=(PrimaryAssetType="GCFExperienceActionSet",AssetBaseClass="/Script/GameCoreFramework.GCFExperienceActionSet",bHasBlueprintClasses=False,bIsEditorOnly=False,Directories=((Path="/Game/GCF")),Rules=(CookRule=AlwaysCook))
+PrimaryAssetTypesToScan=(PrimaryAssetType="GameFeatureData",AssetBaseClass="/Script/GameFeatures.GameFeatureData",bHasBlueprintClasses=False,bIsEditorOnly=False,Directories=,SpecificAssets=,Rules=(CookRule=AlwaysCook))

[/Script/GameplayAbilities.AbilitySystemGlobals]
AbilitySystemGlobalsClassName=/Script/GameCoreFramework.GCFAbilitySystemGlobals
GlobalGameplayCueManagerClass=/Script/GameCoreFramework.GCFGameplayCueManager
+GameplayCueNotifyPaths="/Game"

[/Script/GameCoreFramework.GCFAssetManager]
GCFGameDataPath=/Game/GCF/DA_GameData.DA_GameData

[/Script/GameCoreFramework.GCFGameMode]
GCFDefaultExperience=GCFExperienceDefinition:BP_Experience
```

各クラスは、それを継承したご自身のカスタムクラスに置き換えることができます。

| 設定項目 | 用途 |
| :--- | :--- |
| `GameInstanceClass` | GCF のコンポーネントが待機する初期化ステートを登録します |
| `GlobalDefaultGameMode` | Experience を選択し、そこで定義されたポーンをスポーンします |
| `AssetManagerClassName` | Game Data をロードします |
| `LocalPlayerClassName` | プレイヤーのコントローラーとポーンの情報を UI に通知します |
| `WorldSettingsClassName` | World Settings に **Default Gameplay Experience** を追加します |
| `GameViewportClientClassName` | 入力を Common UI に渡します |
| `DefaultInputComponentClass` | ゲームプレイタグで入力をバインドします |
| `PrimaryAssetTypesToScan` | Game Data と Experience を検索します。これらが配置されているすべてのフォルダを追加してください |
| `GCFGameDataPath` | Game Data アセットのパス |
| `GCFDefaultExperience` | 個別に設定を持たないマップで使用されるデフォルトの Experience |

## 4. プレイ

床と Player Start があるマップを開いてプレイします。W, A, S, D で移動、マウスで視点操作、スペースキーでジャンプできます。

マップごとに別の Experience を使用するには、そのマップの **World Settings** にある **Default Gameplay Experience** を設定します。

次のステップ:

- [アビリティを追加する](guides/add_ability.md)
- [ポーンを追加する](guides/add_pawn.md)
- [ポーンに体力を追加する](guides/add_health.md)
- [コンポーネントで入力をバインドする](guides/bind_input.md)
- [サンプルプロジェクト](sample.md)の構成を確認する

## オプション設定

### UI

Experience の **Add Widgets** アクションでウィジェットを表示するには、UI ポリシーを作成し `DefaultGame.ini` に設定します。サンプルプロジェクトの `Content/UI/BP_UIPolicy` と `WBP_OverallUILayout` が例となります。

```ini
[/Script/GameCoreFramework.GCFUIManagerSubsystem]
DefaultUIPolicyClass=/Game/UI/BP_UIPolicy.BP_UIPolicy_C
```

### Interaction（インタラクション）

`GCFInteraction` プラグインの `UGCFInteractionComponent` は、最初のカスタムトレースチャンネルを使用して対象を検索します。これを使用する場合は、`DefaultEngine.ini` に以下のチャンネルを追加してください。

```ini
[/Script/Engine.CollisionProfile]
+DefaultChannelResponses=(Channel=ECC_GameTraceChannel1,DefaultResponse=ECR_Block,bTraceType=True,bStaticObject=False,Name="Interact")
```

すでにプロジェクトでこのチャンネルを使用している場合は、コンポーネントの **Interact Trace Channel** で別のチャンネルを指定してください。

## トラブルシューティング

| 問題 | 原因 |
| :--- | :--- |
| ログに `Failed to load GameData asset` と出力され、起動時にゲームが停止する | `GCFGameDataPath` に指定されたアセットが存在しません。エディタは起動できるため、そこで作成してください |
| ログに `EXPERIENCE: Cannot use ...` と出力され、ポーンがスポーンしない | Experience が Blueprint クラスではなくデータアセットになっているか、`PrimaryAssetTypesToScan` に登録されたフォルダ内にありません |
| エディタビルドが `unresolved external symbol` で失敗する | `Build.cs` にモジュールが不足しています。[プラグインのコピー](#1-プラグインのコピー)を参照してください |
| ゲームが `Cast of LocalPlayer ... to CommonLocalPlayer failed` で停止する | `LocalPlayerClassName` の設定が不足しています |
