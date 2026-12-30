# Architecture

English | [日本語](../ja/architecture.md)

This page describes the design of GCF and its reasons. For step-by-step instructions, see the guides:

- [Add an ability](guides/add_ability.md)
- [Add a pawn](guides/add_pawn.md)
- [Add health to a pawn](guides/add_health.md)
- [Bind input in a component](guides/bind_input.md)

Contents:

- [Where GCF Fits](#where-gcf-fits)
- [Player and Pawn](#player-and-pawn)
- [Structure](#structure)
- [Initialization](#initialization)
- [Input](#input)
- [Abilities](#abilities)
- [Movement and Camera](#movement-and-camera)
- [Performance](#performance)

## Where GCF Fits

GCF assumes that a game is built from four layers, and provides the second one:

1. **Engine**: Unreal Engine.
2. **Core framework**: GCF. The parts that games of different genres share, such as input routing and the interfaces of pawns.
3. **Features**: Concrete features that follow the rules of the second layer, such as firearms or magic. They can be Game Feature plugins.
4. **Project and Experiences**: The combination of features that each map uses.

It is made for games where the player changes pawns, features are added while the game runs, and players join late. These problems are common in such games:

- Input, abilities and cameras depend on each other, but are ready in a different order each time.
- Clients that join late miss events that were sent before.
- Input code refers to one pawn class, so it has to change for every new kind of pawn.
- It is unclear whether code belongs in the pawn, the controller or the PlayerState.

### When to Use GCF

GCF prefers clear rules over a quick start. Even one button needs an asset and a gameplay tag, but the hundredth ability is added in the same way as the first.

It suits:

- Games where the player changes pawns, such as entering vehicles or switching characters
- Multiplayer games that are developed over a long time
- Teams that add a lot of content without changing the core

It is probably too much for:

- Prototypes that are thrown away after a few weeks
- Single-player games with only one pawn and one camera

### Differences from Lyra

Lyra Starter Game is a good example of this design, but its core contains parts of a shooter, such as weapons, which have to be removed for a game of another genre.
GCF uses its approach and parts of its code without those parts. [NOTICE.md](../../NOTICE.md) describes which code comes from Lyra.

## Player and Pawn

GCF separates what belongs to the player from what belongs to the pawn. The comments in the code call them the "soul" and the "body".

| | Player ("soul") | Pawn ("body") |
| :--- | :--- | :--- |
| Actors | PlayerController, PlayerState | Pawn |
| Lifetime | As long as the player is connected | Until it is destroyed. The player can leave it and take another one |
| Input | Works with every pawn, such as moving and looking | Belongs to one pawn, such as jumping or a handbrake |
| Abilities | Kept when the pawn changes, such as interacting | Available only while the player controls the pawn, such as shooting |
| Defined in | The Experience | The pawn data |

When you add a feature, first decide which of the two it belongs to.

## Structure

```mermaid
flowchart LR
    Experience[Experience] -- adds components,<br/>input and abilities --> PC
    subgraph Player
        PC[PlayerController<br/>input, routing]
        PS[PlayerState<br/>abilities of the player]
    end
    PC -- InputTag.Ability.Player.* --> PS
    PC -- InputTag.Ability.Pawn.*<br/>movement input --> Pawn[Pawn<br/>movement, abilities of the pawn]
    PawnData[Pawn data] -- gives input, abilities,<br/>camera and movement --> Pawn
```

Most of the setup is in assets, not in C++:

| Asset | Content |
| :--- | :--- |
| `UGCFExperienceDefinition` | What a map uses: the default pawn, and actions that add components, abilities, input and widgets |
| `UGCFExperienceActionSet` | Actions that several Experiences share, or debug features that Shipping builds leave out |
| `UGCFPawnData` | The class, abilities, input, camera, movement and AI of a pawn |
| `UGCFAbilitySet` | Abilities, effects and attribute sets that are granted together |
| `UGCFInputConfig` | Which gameplay tag each Input Action has |

These classes connect the parts. The following sections describe what they do.

| Class | Owner | Role |
| :--- | :--- | :--- |
| `UGCFInputBindingManagerComponent` | PlayerController | Binds and removes input |
| `UGCFAbilityInputRouterComponent` | PlayerController | Sends ability input to the player or the pawn |
| `UGCFLocomotionDirectionComponent` | PlayerController, added by the Experience | Sends movement input to the pawn |
| `UGCFCameraControlComponent` | PlayerController, added by the Experience | Rotates and zooms the camera |
| `UGCFPlayerExtensionComponent` | PlayerState | Initializes the player |
| `UGCFPawnExtensionComponent` | Pawn | Initializes the pawn and applies its pawn data |
| `UGCFLocomotionActionComponent` | Pawn, added in its Blueprint | Sends jumping and crouching to the pawn |

## Initialization

An event such as `OnPossessed` can be missed, or can arrive before the data it needs. For this reason, GCF waits for states instead of events. A component that starts late reads the current state and continues from there.

`UGCFPawnExtensionComponent` moves the pawn through the initialization states of the engine's `UGameFrameworkComponentManager`:

| State | Meaning |
| :--- | :--- |
| `InitState.Spawned` | The pawn exists |
| `InitState.DataAvailable` | The pawn data is set. On clients, it has been replicated |
| `InitState.DataInitialized` | The abilities, the input config and the movement config of the pawn data are applied |
| `InitState.GameplayReady` | Other components can use the pawn |

`UGCFPlayerExtensionComponent` does the same for the PlayerState.

`UGCFPawnReadyStateComponent` and `UGCFPlayerReadyStateComponent` combine these states with other conditions, such as the possession. To run code when a pawn is ready, register a delegate with `RegisterAndExecuteDelegate`. It is called immediately with the current state, and again on every change.

## Input

`SetupPlayerInputComponent` of a pawn is called at a fixed moment. At that time, the pawn data may not have been replicated yet, and input that is added later by the Experience is missing.

In GCF, a component does not bind its input itself. It sends a binding request to the PlayerController, which binds it as soon as everything it needs is there.

```mermaid
sequenceDiagram
    participant C as Component
    participant M as UGCFInputBindingManagerComponent
    participant X as UGCFInputContextComponent
    participant I as UGCFInputComponent
    C->>M: Binding request
    Note over M: Keeps the request
    X->>M: The player and the pawn are ready
    M->>C: Calls the request with the input configs
    C->>I: Binds the actions of its tags
    Note over M,I: Later: the player leaves the pawn
    M->>I: Removes the bindings of the pawn
```

`UGCFInputContextComponent` allows input when the PlayerState and the possessed pawn are both ready. The component then finds its Input Actions by gameplay tag in the input configs.

The manager keeps a request after binding it. It binds the request again if an input config is added or removed, for example by a Game Feature, or if the `InputComponent` of the controller is created again.

### Input of the Player and of the Pawn

A request belongs to a pawn if the object that sends it is the pawn or is inside it, such as a component. All others belong to the player.

| | Player | Pawn |
| :--- | :--- | :--- |
| Input config is added by | The **Add Input Binds** action of the Experience | **Input Config** of the pawn data |
| Mapping context is added by | The **Add Input Mapping** action of the Experience | **Default Mapping Contexts** of the pawn data |
| Removed when the player leaves the pawn | No | Yes |

### Native and Ability Input

An input config has two lists:

- **Native Input Actions**: a component binds each tag in code, such as `InputTag.Move`.
- **Ability Input Actions**: all entries are bound automatically, and their tags are sent to an [ability system component](#abilities).

Only local players have bindings. To see all requests and whether they are waiting, call `UGCFInputBindingManagerComponent::DumpInputBindings`.

## Abilities

Usually, a game has one ability system component (ASC) for each player, either in the PlayerState or in the pawn. Both are difficult when the player changes pawns:

- **Only in the pawn**: effects and cooldowns of the player are lost when the pawn is destroyed.
- **Only in the PlayerState**: the abilities of every pawn have to be added and removed when the player changes pawns.

GCF uses both. Abilities that belong to the player stay in the PlayerState, and the abilities of a pawn stay in the pawn. When the player leaves a pawn, only the destination of the input changes.

```mermaid
flowchart LR
    Input[Input Action] --> Bridge[Input bridge<br/>of the player or the pawn]
    Bridge -- input tag --> Router[UGCFAbilityInputRouterComponent]
    Router -- InputTag.Ability.Player.* --> PS[ASC of the PlayerState]
    Router -- InputTag.Ability.Pawn.* --> Pawn[ASC of the possessed pawn]
```

1. The input config gives an Input Action a tag, such as `InputTag.Ability.Pawn.Action`.
2. When the key is pressed, the input bridge sends only this tag to `UGCFAbilityInputRouterComponent`.
3. The router selects the ASC by the beginning of the tag. The tag of the input decides this, not the input config it is in.
4. The ASC activates the abilities that were granted with the same tag.

The input does not know which ability it activates. Two pawns can use the same tag for different abilities.

`AGCFPlayerState` has an ASC. Pawns have one if their class ends with `WithAbilities`, such as `AGCFCharacterWithAbilities`.

Moving, jumping, crouching and driving are not abilities. They are described in [Movement and Camera](#movement-and-camera).

### Owner and Instigator

The `OwnerActor` of an ASC is always the actor that has the ASC, no matter who possesses the pawn. GAS uses it as the instigator of effects.

| ASC | `OwnerActor` and instigator | `AvatarActor` |
| :--- | :--- | :--- |
| PlayerState | PlayerState | The possessed pawn, or the PlayerState if there is none |
| Pawn | Pawn | Pawn |

- Effects from a pawn's ability use the attributes and tags of that pawn. This is still true if the player has changed pawns after attacking.
- To find the player who caused an effect, pass the instigator to `UGCFVerbMessageHelpers::GetPlayerStateFromObject`. It returns nothing if the player has left the pawn.
- The instigator of `Message.Elimination` is the PlayerState if there is a player, and the pawn otherwise.

## Movement and Camera

A character and a car have different base classes and different movement components. If the controller calls them directly, it needs new code for every kind of pawn.

In GCF, the controller sends only what the player wants to do, such as "move in this direction". Each pawn decides what that means.

```mermaid
flowchart LR
    Dir[UGCFLocomotionDirectionComponent<br/>on the controller] -- move --> Handler
    Act[UGCFLocomotionActionComponent<br/>on the pawn] -- jump, crouch --> Handler
    Handler[IGCFLocomotionInputHandler<br/>implemented by the pawn]
    Handler --> CMC[CharacterMovementComponent]
    Handler --> Vehicle[Vehicle movement]
    Handler --> Cache[Values stored in the pawn]
    Cache -- every simulation step --> Mover[Mover]
```

1. `UGCFLocomotionDirectionComponent` receives the movement input, and calculates the rotation it is relative to.
2. It calls `HandleMoveInput` of `IGCFLocomotionInputHandler`, which the pawn implements. Jumping and crouching arrive in the same way from `UGCFLocomotionActionComponent`.
3. The pawn passes the input to its movement component:
   - `AGCFCharacter` calls `AddMovementInput`, `Jump` and `Crouch`.
   - `AGCFWheeledVehiclePawn` sets the throttle, the brake and the steering.
   - `AGCFPawn` with **Use Mover Component** only stores it.

All functions of the interface have an empty default. A car does not need a function for crouching.

### Mover

Mover does not receive input when a key is pressed. It asks for the input at every simulation step, so that it can predict and repeat steps in multiplayer.

For this reason, the pawn stores the input, and `UGCFLocomotionInputProducer` reads it through `IGCFLocomotionInputProvider`. If your pawn needs more input than movement and jumping, derive a producer from it. `UGCFHumanoidInputProducer` adds crouching.

Pawns with Mover and pawns with the `CharacterMovementComponent` can be used in the same game, and the player can change between them. The controller needs no setup for this.

### Camera

The camera decides which direction "forward" is. Each camera mode has a **Rotation Policy**:

| Policy | Movement is relative to |
| :--- | :--- |
| `FreeLook`, `CameraDriven` | The camera |
| `Fixed` | The world, for example when the camera looks down from above |

When the camera mode changes, `UGCFCameraComponent` sends the policy as a gameplay message, and `UGCFLocomotionDirectionComponent` uses it for the next input. The two do not refer to each other.

The camera uses the **Default Camera Mode** of the pawn data. Other modes can be added for a while, for example to aim or to look at another actor:

```cpp
FGCFCameraModeRequest Request;
Request.CameraMode = AimCameraMode;
Request.Priority = 10;
CameraHandle = CameraComponent->AddCameraModeScoped(Request);

CameraHandle.Reset(); // Blends back
```

- The mode with the highest priority is used. If several have the same priority, the last one is used.
- Modes can be removed in any order. The camera blends to the next one, or back to the default mode.
- `TargetActor` makes the mode look at another actor. If that actor is destroyed, the mode is removed.
- If `bApplyPolicy` is false, only the view changes. The cursor and the direction of the movement stay as they are.

In Blueprint, use `AddCameraMode` and `RemoveCameraMode`. Added modes only affect the machine of the player who controls the pawn.

An ability derived from `UGCFGameplayAbility` can call `SetCameraMode` with the same request, in C++ and in Blueprint. The mode is removed when the ability ends or is canceled. To remove it earlier, call `ClearCameraMode`. An ability has one mode at a time, so calling `SetCameraMode` again blends directly to the new one.

If an ability only changes the camera, derive a Blueprint from `UGCFGameplayAbility_CameraMode` instead. It needs no graph. Set the mode in **Camera Mode Request**, and select in **End Policy** if the ability ends when the key is pressed again or when it is released.

### Movement Values

The pawn data can have a `UGCFMovementConfig` with the speed and the acceleration. A movement component receives it through `IGCFMovementConfigReceiver`, so the same asset works with Mover and with the `CharacterMovementComponent`.

### Multiplayer

The input functions are called only on the machine of the player. The movement component has to send the movement to the server.

## Performance

GCF reacts to events and state changes, and uses `Tick` only where it is needed:

- `UGCFInteractionComponent` of the `GCFInteraction` plugin looks for targets every 0.1 seconds.
- `UGCFCorpseManagerComponent` ticks only while there are corpses.
- `AGCFGameState` ticks.
- Movement, camera and ability input are updated every frame by their components and by the PlayerController.

Gameplay messages and extension events are not a replacement for `Tick`. Each of them calls delegates, so sending them every frame can cost more than ticking. Use `Tick` for work that has to run every frame, such as physics.
