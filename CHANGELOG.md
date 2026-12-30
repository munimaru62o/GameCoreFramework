# Changelog

Notable changes to GameCoreFramework are recorded in this file.
The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/).
While the version is below 1.0.0, minor releases may contain breaking changes.

Versions up to 0.10.2 were developed in a different repository. See [Previous Versions](#previous-versions) for how to get them.

## [Unreleased]

### Added

- `UGCFCameraComponent` can use other camera modes for a while, for example to aim or to look at another actor. Use `AddCameraModeScoped` in C++, or `AddCameraMode` and `RemoveCameraMode` in Blueprint. A request can have a target, a priority, and can keep the cursor and the direction of the movement. See [Camera](docs/en/architecture.md#camera).
- `UGCFGameplayAbility` has `SetCameraMode` and `ClearCameraMode`. The mode is removed when the ability ends.
- `UGCFGameplayAbility_CameraMode`, an ability that uses a camera mode until its key is pressed again, or while the key is held. A Blueprint only has to set the properties.

### Changed

- `UGCFCameraComponent` now chooses the mode at the top of its stack when modes are added or removed, and when a player gets the pawn. A subclass that calls `PushCameraMode` on the stack itself should use `AddCameraMode` instead.
  - `PolicyData` is now read from the defaults of the camera mode class. Changing it on an instance at runtime has no effect.
  - `HandleCameraModeStackChanged` was removed.
- `FGCFControllerPossessionBinder` and `FGCFPossessedPawnReadyStateBinder` now follow the controller itself instead of the possession events of the pawns. The controller needs a `UGCFControllerPossessionComponent`, which `AGCFPlayerController` has. Without it, a warning is logged.
  - `FGCFPossessedPawnReadyStateBinder` now always reports `EGCFPawnReadyState::None` when the controller loses its pawn.
- `UGCFControllerPossessionComponent` now reports the changes of all controllers in order:
  - A pawn is reported only when the pawn and the controller refer to each other.
  - A switch is always reported as a loss followed by a gain, also on clients. If a pawn moves to another local player, the old player loses it before the new player gets it.
  - If a listener changes the pawn of a controller, this is reported after all listeners know the current change. Before, it was reported immediately, and other listeners received the changes in the wrong order.

### Fixed

- The cursor and the direction of the movement did not change if the new camera mode had the same tag as the old one.
- The view jumped if a camera mode returned to the top of the stack while it, and a mode above it, were still blending.
- A camera mode that added another one in `OnDeactivation` could remove the visible mode from the stack.
- On clients with split screen, a pawn that moved to another player could be reported while it still had its old controller, so its input was registered for the old player.
- A development build could stop with a failed check if a listener changed the pawn of a controller while a client received that pawn.
- The game froze if a listener switched the pawn of a controller every time a new pawn was reported. Now an error is logged after 8 pawns, and the controller is reported without a pawn until the next change of any controller.
- `AGCFCharacter` and `AGCFPawn` bound to the team of the player controller twice if it possessed a pawn that it already had. A development build reported a failed ensure.

## [0.11.0] - 2026-12-27

This is the first release in this repository. The optional features are now separate plugins, and many problems with multiplayer and with switching pawns are fixed.
To update a project from 0.10.2, start with the entries marked **Breaking**.

### Changed

- **Breaking:** Unreal Engine 5.9 or later is now required.
- The source code, the sample project and the documentation are now in this repository.
- `LICENSE` and `NOTICE.md` now state which parts are under the MIT License and which are under the Unreal Engine EULA. A copy of the EULA is included.
- The mannequin assets of the sample project were replaced with the ones from the Unreal Engine 5.9 templates and the Mover Examples plugin.
- **Breaking:** The vehicle classes (`AGCFModularVehicle`, `AGCFWheeledVehiclePawn` and `UGCFVehicleControlComponent`) moved to a new plugin, `GCFVehicles`, so GameCoreFramework no longer requires Chaos Vehicles.
  - Enable the plugin in your project, and add `GCFVehicles` to your `Build.cs` if you use the classes from C++. Core Redirects are included in the plugin.
  - In C++, `GCFGameplayTags::InputTag_Vehicle_HandBrake` and `InputTag_Vehicle_Light` are now in the `GCFVehiclesGameplayTags` namespace. The tag names are unchanged.
- `UGCFCorpseManagerComponent` ticks only while there are corpses, and `UGCFPlayerSpawningManagerComponent` can no longer tick.
- The plugins from Lyra are now unmodified copies of the Lyra 5.9 versions. The startup loading screen, which was a module of `CommonLoadingScreen`, is now the `CommonStartupLoadingScreen` plugin, as in Lyra.
- `CommonUser` adds `CanHostOnlineMode` and `CanJoinOnlineMode`, custom bucket IDs for lobbies, and login refresh with Online Services (OSSv2).
- `CommonLoadingScreen` shows the loading screen for each player when split-screen render targets are used, as in Lyra 5.9.
- **Breaking:** The loading screen support moved to a new plugin, `GCFLoadingScreen`, so GameCoreFramework no longer requires `CommonLoadingScreen`.
  - Enable the plugin in your project to keep the current behavior. Without it, the loading screen can close before the Experience is loaded, and no error is shown.
  - `UGCFExperienceManagerComponent` no longer implements `ILoadingProcessInterface`.
- **Breaking:** The `OwnerActor` of a pawn's ability system component is now always the pawn. It was the PlayerState while a player possessed the pawn.
  - The instigator of effects from a pawn's abilities, which is also passed to `OnHealthChanged` and the death event, is now the pawn. Use `UGCFVerbMessageHelpers::GetPlayerStateFromObject` to get the player. `Message.Elimination` still reports the PlayerState.
  - Attribute captures and source tag requirements now use the pawn's own attributes and tags.
  - `UGCFPawnExtensionComponent::InitializeAbilitySystem` no longer takes the owner.
- **Breaking:** Combat moved to a new plugin, `GCFCombat`: `UGCFHealthComponent`, the health and combat attribute sets, the damage and heal executions, the death and respawn request abilities, and the corpse management.
  - Enable the plugin in your project, and add `GCFCombat` to your `Build.cs` if you use the classes from C++. Core Redirects are included in the plugin, so assets that use the classes do not load correctly without it.
  - In C++, `GCFGameplayTags::GameplayEvent_Dead`, `Message_Elimination`, `SetByCaller_DamageMultiplier` and `SetByCaller_HealMultiplier` are now in the `GCFCombatGameplayTags` namespace. The tag names are unchanged.
- **Breaking:** Interaction moved to a new plugin, `GCFInteraction`: `UGCFInteractionComponent`, `UGCFInteractionConfig`, the interaction modes, `UGCFGameplayAbility_Interact` and its target actor, and `IGCFInteractable`.
  - Enable the plugin in your project, and add `GCFInteraction` to your `Build.cs` if you use the classes from C++. Core Redirects are included in the plugin, so assets that use the classes do not load correctly without it.
  - `Common/GCFChannles.h`, which defines `GCF_TRACE_CHANNEL_INTERACTION`, is now `Common/GCFInteractionChannels.h` in the plugin, and `GCFShared.h` no longer includes it.
  - `UGCFPossessableComponent` and `UGCFGameplayAbility_Possession` stay in GameCoreFramework.
- `UGCFInteractionComponent` no longer draws its traces by default. Turn on **Show Debug Trace** of the component to see them.
- **Breaking:** Mover support moved to a new plugin, `GCFMover`, so GameCoreFramework no longer requires the engine's `Mover` plugin: the Mover components, movement modes, inputs and input producers, `AGCFAvatarPawn`, `AGCFHumanoid` and their versions with abilities, and `UGCFAvatarAnimInstance`.
  - Enable the plugin in your project, and add `GCFMover` to your `Build.cs` if you use the classes from C++. Core Redirects are included in the plugin, so assets that use the classes do not load correctly without it.
  - If your own code uses Mover directly, also add `Mover` to your `Build.cs`, because `GameCoreFramework` no longer adds it.
  - `GetMoverComponent` and `MoverComponent` moved from `AGCFPawn` to `AGCFAvatarPawn`. `AGCFPawn` still works with a Mover component when `bUseMoverComponent` is set.
- **Breaking:** The base pawn classes with abilities (`AGCFCharacterWithAbilities`, `AGCFPawnWithAbilities`, `AGCFAvatarPawnWithAbilities` and `AGCFHumanoidWithAbilities`) no longer include health. Pawns that need it add `UGCFHealthComponent`.
  - Add the component to your pawn Blueprints and name it `HealthComponent`, so that existing nodes that use it keep working. Without it, the pawn takes no damage, and no error is shown.
  - The component adds the health and combat attribute sets to the pawn, and initializes itself.
  - Save your maps again if they contain such pawns, to remove the old attribute sets stored in them.
  - The `HealthComponent`, `HealthSet` and `CombatSet` members, `OnAbilitySystemUninitialized`, and `OnAbilitySystemInitialized` (except in `AGCFCharacterWithAbilities`) are removed.

### Added

- Each release has a zip with only the plugins, which is much smaller than the repository.
- `-GCFNonUnity` build option for the `GCF_SampleProject` target, which disables unity builds without recompiling everything each time.
- Automation tests for the ability system, health and input bindings of pawns, for interaction, and for the Core Redirects and Experiences of the project, in the `GCF_Tests` module of the sample project. `Source/GCF_Tests/GCFTestPawns.h` describes how to run them.
- **Exclude From Shipping** of `UGCFExperienceActionSet`, which ignores the action set in Shipping builds. The debug display of the sample project uses it.
- `IGCFDeathHandler`, an interface for actors that react to their own death. `AGCFCharacter`, `AGCFPawn` and `AGCFWheeledVehiclePawn` implement it.

### Removed

- `AI_POLICY.md`.
- **Breaking:** Unused cheat code: `ServerCheat`, `ServerCheatAll` and the `AddCheats` override of `AGCFPlayerController`, `ECheatExecutionTime::OnCheatManagerCreated`, and the `Cheat.GodMode` and `Cheat.UnlimitedHealth` tags.
- Unused DTLS code in `UGCFGameInstance`.
- **Breaking:** `UGCFLocalPlayer`. It only forwarded team changes of the player controller, which nothing used. Use `UCommonLocalPlayer` of the `CommonGame` plugin, or your own class derived from it.
  - Set `LocalPlayerClassName=/Script/CommonGame.CommonLocalPlayer` in the `[/Script/Engine.Engine]` section of your `DefaultEngine.ini`. A Core Redirect is included in the plugin, so projects with the old name still start.
  - To follow the team of the local player, use `IGCFTeamAgentInterface` of its player controller.
- **Breaking:** `UGCFSettingsLocal`, which was never used, and the unused audio device code of the local player. GameCoreFramework no longer depends on the `AudioMixer` module.
- **Breaking:** The unused tags `InputTag.AutoRun`, `Status.AutoRunning`, `GameplayEvent.Reset`, `GameplayEvent.RequestReset` and `InputTag.Interact`. Input for the interact ability uses a tag that starts with `InputTag.Ability.Player`, such as `InputTag.Ability.Player.Interact`.
- **Breaking:** Unused controller disconnect code in `UGCFHUDLayout`. It never displayed a screen.
- **Breaking:** `UGCFGameFeature_HotfixManager`, which did nothing.
- **Breaking:** `UGCFSettingsShared`, its enums, and the code that loaded it. There was no settings screen, and most of the settings had no effect. The overrides of `UGCFGameInstance::HandlerUserInitialized` and `AGCFPlayerController::SetPlayer` that served them are also removed.
  - Settings depend on the project, so create your own class for them. `ULocalPlayerSaveGame` saves settings for each player, `UGameUserSettings` covers graphics, and `UEnhancedInputUserSettings` covers key bindings.
  - The console variables `gpad.DefaultLeftStickInnerDeadZone` and `gpad.DefaultRightStickInnerDeadZone` are removed. They had no effect.
- **Breaking:** The bundled `GameSubtitles` plugin, which nothing used. If you need it, copy it from Lyra Starter Game.
- **Breaking:** `UGCFAbilitySystemFunctionLibrary::ResolveAbilitySystemComponentOwner`, which is no longer needed.
- **Breaking:** The dummy Mover component of `AGCFPlayerController`, with its `MoverComponent` and `MoverLiaisonComponent` members, and `UGCFDummyMovementMode`. It kept the network clock of Mover running while a player controlled a pawn without Mover, which is no longer needed on Unreal Engine 5.9.
- Code that was commented out, and overrides in `AGCFGameMode` that only called the parent class.
- **Breaking:** `DamageGameplayEffect_SetByCaller` and `HealGameplayEffect_SetByCaller` of `UGCFGameData`, which nothing used.
- Unused assets in the sample project.

### Fixed

- `UGCFGameplayAbility::GetControllerFromActorInfo` returned null for pawns controlled by AI.
- Damage and healing from a pawn's abilities used the attributes of the wrong pawn if the player switched pawns before the effect was applied.
- Clients that joined later saw full health on pawns that had already taken damage.
- Input configs added or removed after the first binding, for example by the `AddInputBinding` action of a Game Feature, had no effect. Removing a config also releases its ability inputs that are held.
- Input of the old pawn could be bound for the new pawn if the player switched pawns before the old pawn was ready.
- Input bindings were lost if the `InputComponent` of the player controller was recreated.
- Clients kept treating a pawn as possessed, with its input bindings and camera, after the server removed the player from it without giving a new pawn.
- With split screen on a client, a pawn that moved from one local player to another could be treated as no longer possessed.
- `AGCFCharacter` and `AGCFPlayerController` skipped the engine's handling when the controller or the pawn was replicated, so `ReceiveControllerChanged` was not called on clients for characters.
- Binders for a specific actor reacted to all actors after that actor was destroyed.
- Cameras that smooth the position of their target (`UGCFCameraMode_ThirdPerson` by default) started at the world origin or at an old position instead of at the target. This also happened when the player switched back to a pawn that had moved.
- The cursor and the movement direction did not change if a camera mode was pushed again before it was blended out.
- Pawns with Mover kept reporting their last velocity after they were stopped, for example on death, so their animation could keep moving.
- Ensure in Mover on clients when a pawn with Mover died.
- Link error when using `FGCFCameraModeView` from another module.
- Possible crash in `GCF_DumpInputBindings` when an object that requested bindings was destroyed.
- An error was logged for each native input tag that an input config does not contain, although a pawn or player can have several configs.
- `FGCFGameplayEffectContext` had no NetSerializer for Iris replication.
- Players whose reservation was already registered could not join a session (`CommonUser`, from Lyra 5.9).
- Link errors when using the binder classes (such as `FGCFPawnReadyStateBinder`) from another module.
- Duplicate `PawnInputBridgeComponent` in the sample vehicle (`BP_VehicleAdvSportsCar`).
- Outdated class names in the architecture documents and diagrams.
- Startup warning caused by a `GameplayCueNotifyPaths` entry that pointed to a folder that does not exist.
- `UGCFHealthComponent::OnMaxHealthChanged` was not called on the server or a listen server host when the maximum health changed, and passed the current health instead of the maximum health when the component was initialized.
- `UGCFHealthComponent::OnHealthChanged` was not called on the server or a listen server host when the health changed because of a new maximum health.
- A dead pawn got full health back when its maximum health changed.
- `UGCFGameplayAbility_RequestRespawn` ran the `ActivateAbility` event of a child Blueprint after the ability had ended. `UGCFGameplayAbility_Possession` did so if the possession ended the ability at once.
- The health bar of the sample project divided by zero and stayed hidden if it was created before the health was ready, and did not show the current health if it was created later.
- `AGCFPlayerController` told the UI about its pawn and player state only if the local player was a `UGCFLocalPlayer`. It now works with every `UCommonLocalPlayer`.
- The game stopped without a clear reason if an Experience could not be used, for example because it was a data asset instead of a Blueprint class. The reason is now in the log, and the game keeps running without an Experience.
- The editor did not start if the game data asset was missing, so the asset could not be created. It now starts and logs an error. Games and commandlets still stop.
- Projects with GameCoreFramework could not be built in the Shipping configuration.
- The packaged sample project did not contain `L_GCF_CombatDemo`.
- The sample project crashed on maps without an Experience in their World Settings.
- A player who respawned got the dead pawn back instead of a new one, unless a corpse manager removed it first.
- The combat sample created a corpse manager for each player. It now has one in the GameState.
- `UGCFGameplayAbility_Possession` pulled the player back to the original pawn when it ended, even if the player had moved on to another pawn. It also took pawns away from other controllers that had possessed them in the meantime.

## [0.10.2] - 2026-12-26

### Fixed

- Ensure in `-game` runs when reloading a level with `RestartLevel()`.
- Link errors when inheriting from GCF classes in C++ from another module.
- Crash when starting the sample project with `-game`.

### Removed

- Unused dependency on the `AudioModulation` plugin.

## [0.10.1] - 2026-11-17

### Changed

- **Breaking:** The `FGCFContextBinder` and `FGCFBooleanStateBinder` constructors require an `EGCFBinderLifetime` argument.
- **Breaking:** Destroying or deactivating a binder inside its own callback triggers a `checkf` when `DO_CHECK` is enabled.
- Interactions send their target to the server through GAS TargetData. The server validates the target and runs `OnInteract` once.

### Fixed

- Interactions running on both the client and the server without server validation.
- Pressing Interact with no focused target blocking all later interactions.
- Pawn ability input being lost depending on the initialization order.
- Use-after-free when a binder was destroyed inside its own callback.
- Build errors when using GameCoreFramework from another module.

## [0.10.0] - 2026-09-09

### Added

- Combat system foundation: health attributes, damage and healing, death and respawn, corpse management, a health bar and a demo map.
- `UGCFGameplayAbility_Possession` and `UGCFPossessableComponent` for possession driven by GAS.
- `GCFAbilitySystemGlobals` for project-wide GAS configuration.

### Changed

- **Breaking:** Unreal Engine 5.8 or later is required.
- Demo assets moved from the plugin to the `Content` folder of the project.

### Removed

- **Breaking:** Possession by calling `Controller->Possess()` directly from Blueprints. Use `UGCFGameplayAbility_Possession` instead.

## [0.9.1] - 2026-04-21

### Changed

- The required Lyra plugins are bundled with the project (in the distribution published on 2026-04-26).
- Interface pointers used by the locomotion input are cached.
- `GCFUtils.h` was split into `GCFBitmaskUtils.h` and `GCFContextUtils.h`.

### Fixed

- Wrong argument order in `HasFlagsChanged` calls.

## 0.9.0 - 2026-03-02

### Added

- Support for the Mover plugin through a pawn hierarchy based on `APawn` (`AGCFPawn`, `AGCFAvatarPawn`, `AGCFHumanoid`).
- Locomotion interfaces `IGCFLocomotionInputHandler` and `IGCFLocomotionInputProvider`.
- English documentation.

### Changed

- Many internal classes were renamed. Core Redirects are included in `DefaultEngine.ini`.
- Internal components such as `UGCFAbilityInputRouterComponent` are marked `final`.

## 0.8.2 - 2026-02-22

### Fixed

- Compile errors in standalone and non-unity builds, caused by a missing include and editor-only code.

## 0.8.1 - 2026-02-20

### Fixed

- Compile errors in standalone and non-unity builds, caused by missing includes.

## 0.8.0 - 2026-02-19

- Initial release for Unreal Engine 5.7.

[Unreleased]: https://github.com/munimaru62o/GameCoreFramework/compare/v0.11.0...main
[0.11.0]: https://github.com/munimaru62o/GameCoreFramework/releases/tag/v0.11.0
[0.10.2]: https://github.com/munimaru62o/UnrealEngine/tree/v0.10.2
[0.10.1]: https://github.com/munimaru62o/UnrealEngine/tree/v0.10.1
[0.10.0]: https://github.com/munimaru62o/UnrealEngine/tree/v0.10.0
[0.9.1]: https://github.com/munimaru62o/UnrealEngine/tree/v0.9.1

## Previous Versions

The versions below are in a private fork on Epic Games' GitHub network. To open it, link your GitHub account to your Epic Games account by following [Epic's instructions](https://www.unrealengine.com/ue-on-github).

| Version | Unreal Engine |
| :--- | :--- |
| [v0.10.2](https://github.com/munimaru62o/UnrealEngine/tree/v0.10.2) | 5.8 |
| [v0.10.1](https://github.com/munimaru62o/UnrealEngine/tree/v0.10.1) | 5.8 |
| [v0.10.0](https://github.com/munimaru62o/UnrealEngine/tree/v0.10.0) | 5.8 |
| [v0.9.1](https://github.com/munimaru62o/UnrealEngine/tree/v0.9.1) | 5.7 |

```bash
git clone -b v0.10.2 --single-branch --depth 1 https://github.com/munimaru62o/UnrealEngine.git
```
