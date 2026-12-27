# Getting Started

English | [日本語](../ja/getting_started.md)

This page adds GCF to your own project and creates a character that you can move.
To only try GCF, [run the sample project](../../README.md#run-the-sample-project) instead.

- [Requirements](#requirements)
- [1. Copy the Plugins](#1-copy-the-plugins)
- [2. Create the Assets](#2-create-the-assets)
- [3. Edit the Config Files](#3-edit-the-config-files)
- [4. Play](#4-play)
- [Optional Settings](#optional-settings)
- [Troubleshooting](#troubleshooting)

## Requirements

- Unreal Engine 5.9 or later
- A C++ project, because the plugins are built from source. If your project has only Blueprints, add a C++ class to it first.

## 1. Copy the Plugins

Download `GameCoreFramework-<version>.zip` from the [latest release](https://github.com/munimaru62o/GameCoreFramework/releases/latest), and copy these folders from its `Plugins` folder to `Plugins` of your project:

- `GameCoreFramework`
- `CommonGame`
- `CommonUser`
- `GameplayMessageRouter`
- `ModularGameplayActors`
- `UIExtension`

Copy the optional plugins that you need as well:

| Plugin | Adds | Also needs |
| :--- | :--- | :--- |
| `GCFCombat` | Health, damage and healing, death, corpse cleanup and respawning | - |
| `GCFInteraction` | Finding objects in front of the camera or under the cursor, and an ability that interacts with them | - |
| `GCFMover` | Movement with the engine's `Mover` plugin: `AGCFAvatarPawn`, `AGCFHumanoid` and their components. Not needed for characters that use the `CharacterMovementComponent` | The engine's `Mover` plugin. It is experimental, and enables other plugins such as `NetworkPrediction` and `PoseSearch` |
| `GCFVehicles` | Vehicles | The engine's `ChaosVehiclesPlugin` |
| `GCFLoadingScreen` | A loading screen that stays until the Experience is loaded | `CommonLoadingScreen` and `CommonStartupLoadingScreen` |

Add `GameCoreFramework` and the optional plugins to your `.uproject`. The plugins they depend on are enabled automatically.

```json
"Plugins": [
	{ "Name": "GameCoreFramework", "Enabled": true },
	{ "Name": "GCFCombat", "Enabled": true }
]
```

If you use the classes from C++, also add modules to the dependencies in your `Build.cs`. This list is enough to derive from the pawns, controllers, player state, game mode and abilities of GCF:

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

- Add the names of the optional plugins that you use, such as `GCFCombat`.
- To derive from `UGCFGameInstance` or `UGCFActivatableWidget`, also add `CommonGame`, `CommonUI`, `CommonUser` and `UMG`.

If a module is missing, the editor build fails with `unresolved external symbol`, but the game build succeeds. Build the editor to check the list.

Build the project and open the editor.

## 2. Create the Assets

Create these assets in `Content/GCF`. If you use another folder or other names, change the paths in step 3 too.
For a data asset, select **Miscellaneous > Data Asset** and then the class.

### Game Data

Create a data asset of the class `GCFGameData`, named `DA_GameData`. It can stay empty.

### Input

1. Create two Input Actions of the value type **Axis2D (Vector2D)**, `IA_Move` and `IA_Look`, and one of the type **Digital (bool)**, `IA_Jump`.
2. Create an Input Mapping Context, `IMC_Default`, with these keys:

   | Action | Key | Modifiers |
   | :--- | :--- | :--- |
   | `IA_Move` | W | - |
   | `IA_Move` | S | Negate |
   | `IA_Move` | D | Swizzle Input Axis Values (YXZ) |
   | `IA_Move` | A | Negate, Swizzle Input Axis Values (YXZ) |
   | `IA_Look` | Mouse XY 2D-Axis | - |
   | `IA_Jump` | Space Bar | - |

   In `IA_Move`, X is forward and Y is right.

3. Create two data assets of the class `GCFInputConfig`. They connect the actions to gameplay tags. Add the entries to **Native Input Actions**:

   | Asset | Input Action | Input Tag |
   | :--- | :--- | :--- |
   | `DA_InputConfig_Player` | `IA_Move` | `InputTag.Move` |
   | `DA_InputConfig_Player` | `IA_Look` | `InputTag.Look.Mouse` |
   | `DA_InputConfig_Pawn` | `IA_Jump` | `InputTag.Jump` |

   The first is for input that works with every pawn, and the second for input that belongs to one pawn.

### Character

1. Create a Blueprint class with the parent `GCFCameraMode_ThirdPerson`, named `BP_CameraMode`. Set the camera position in **Target Offset X**, **Y** and **Z**. The sample uses X = -400 and Z = 50.
2. Create a Blueprint class with the parent `GCFCharacterWithAbilities`, named `BP_Character`. Add a `GCFLocomotionActionComponent` to it, which handles jumping and crouching. Set a mesh if you have one.
3. Create a data asset of the class `GCFPawnData`, named `DA_PawnData`:

   | Property | Value |
   | :--- | :--- |
   | Pawn Class | `BP_Character` |
   | Default Mapping Contexts | `IMC_Default` |
   | Input Config | `DA_InputConfig_Pawn` |
   | Default Camera Mode | `BP_CameraMode` |

### Experience

An Experience defines what is used in a map.

1. Create a **Blueprint class** with the parent `GCFExperienceDefinition`, named `BP_Experience`. A data asset of this class cannot be used.
2. Set **Default Pawn Data** to `DA_PawnData`.
3. Add two entries to **Actions**:
   - **Add Components**: add the two components below to `GCFPlayerController`, only on the client.
     - `GCFLocomotionDirectionComponent` handles the movement input.
     - `GCFCameraControlComponent` handles the camera input.
   - **Add Input Binds**: add `DA_InputConfig_Player`.

## 3. Edit the Config Files

Close the editor, and add these settings to the files in `Config` of your project. If a section already exists, add the lines to it.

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

You can replace each class with your own class derived from it.

| Setting | Used for |
| :--- | :--- |
| `GameInstanceClass` | Registers the initialization states that the components of GCF wait for |
| `GlobalDefaultGameMode` | Selects the Experience, and spawns the pawn defined in it |
| `AssetManagerClassName` | Loads the game data |
| `LocalPlayerClassName` | Tells the UI about the controller and the pawn of the player |
| `WorldSettingsClassName` | Adds **Default Gameplay Experience** to the World Settings |
| `GameViewportClientClassName` | Passes input to Common UI |
| `DefaultInputComponentClass` | Binds input by gameplay tag |
| `PrimaryAssetTypesToScan` | Finds the game data and the Experiences. Add every folder that contains them |
| `GCFGameDataPath` | The game data asset |
| `GCFDefaultExperience` | The Experience of maps that do not set their own |

## 4. Play

Open a map with a floor and a Player Start, and play. You can move with W, A, S and D, look around with the mouse, and jump with the space bar.

To use another Experience in a map, set **Default Gameplay Experience** in its **World Settings**.

Next steps:

- [Add an ability](guides/add_ability.md)
- [Add a pawn](guides/add_pawn.md)
- [Add health to a pawn](guides/add_health.md)
- [Bind input in a component](guides/bind_input.md)
- See how the [sample project](sample.md) is set up

## Optional Settings

### UI

To display widgets with the **Add Widgets** action of an Experience, create a UI policy and set it in `DefaultGame.ini`. `Content/UI/BP_UIPolicy` and `WBP_OverallUILayout` of the sample project are examples.

```ini
[/Script/GameCoreFramework.GCFUIManagerSubsystem]
DefaultUIPolicyClass=/Game/UI/BP_UIPolicy.BP_UIPolicy_C
```

### Interaction

`UGCFInteractionComponent` of the `GCFInteraction` plugin finds its targets with the first custom trace channel. If you use it, add the channel to `DefaultEngine.ini`:

```ini
[/Script/Engine.CollisionProfile]
+DefaultChannelResponses=(Channel=ECC_GameTraceChannel1,DefaultResponse=ECR_Block,bTraceType=True,bStaticObject=False,Name="Interact")
```

If your project already uses this channel, set another one in **Interact Trace Channel** of the component.

## Troubleshooting

| Problem | Cause |
| :--- | :--- |
| `Failed to load GameData asset` in the log, and the game stops at startup | The asset in `GCFGameDataPath` does not exist. The editor still starts, so you can create it there |
| `EXPERIENCE: Cannot use ...` in the log, and no pawn is spawned | The Experience is a data asset instead of a Blueprint class, or it is not in a folder listed in `PrimaryAssetTypesToScan` |
| The editor build fails with `unresolved external symbol` | A module is missing in your `Build.cs`. See [Copy the Plugins](#1-copy-the-plugins) |
| The game stops with `Cast of LocalPlayer ... to CommonLocalPlayer failed` | `LocalPlayerClassName` is missing |
