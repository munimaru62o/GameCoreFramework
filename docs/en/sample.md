# Sample Project

English | [日本語](../ja/sample.md)

The sample project shows how the parts of GCF work together. To build and start it, see the [README](../../README.md#run-the-sample-project).

## Maps

| Map | Content |
| :--- | :--- |
| `L_GCF_Showcase` | Switch between a Mover character, two characters with abilities, a sphere and a car |
| `L_GCF_CombatDemo` | Health, damage, healing, death and respawning, with two bots |
| `L_GCF_CameraTest` | Add and remove camera modes, and blend between targets |

## Controls

| Key | Action | Available |
| :--- | :--- | :--- |
| W, A, S, D | Move | Always |
| Mouse | Look | Always |
| Mouse wheel | Zoom | Always |
| Left mouse button | Take control of the highlighted pawn | `L_GCF_Showcase`, `L_GCF_CombatDemo` |
| R | Respawn | `L_GCF_CombatDemo` |
| E, Q | Move up and down | Sphere |
| Space, C | Jump, crouch | Characters |
| 1 | Use an ability | Colored mannequins |
| Space, Left Ctrl | Handbrake, headlights | Car |

The target is the pawn at the center of the screen, or at the mouse cursor when the camera looks down from above.

### Camera Test

`L_GCF_CameraTest` has its own Experience, `BP_ExperienceCameraTest`, without abilities and without taking control of other pawns. These keys are also shown in the map. They are handled by `BP_CameraTest`, which uses the functions described in [Camera](architecture.md#camera).

| Key | Action |
| :--- | :--- |
| 1 | Look at the next target |
| 2 | Stop looking at the target |
| 3 | Add or remove a view from above, which has a higher priority |
| 4 | Choose if the view from above also changes the controls (`bApplyPolicy`) |
| 5 | Destroy the current target |
| 6 | Remove all added modes |

To see the difference that key 4 makes, turn the camera to the side, press 3, and walk forward. If the controls change, the cursor is shown and W always moves in the same direction of the map. If not, there is no cursor and W moves in the direction that the camera had before.

## Pawns

| Pawn | Movement |
| :--- | :--- |
| White mannequin in `L_GCF_Showcase` | `UGCFCharacterMoverComponent`, based on the engine's Mover plugin |
| Colored mannequins | `CharacterMovementComponent`. Each color has its own ability |
| Sphere | Mover, with a camera that looks down from above |
| Car | `ChaosWheeledVehicleMovementComponent` |

## Debug Display

`L_GCF_Showcase` shows this information on the screen:

- **Input**: the actions that are currently bound
- **State**: the initialization states of the components, and the current possession
- **Log**: possession changes, and the tags sent to abilities

It comes from the action set `DA_ActionSet_DebugHUD`, which is not used in Shipping builds, because **Exclude From Shipping** is turned on.

## Content

```text
Content
├── AI/             Behavior Trees and Blackboards
├── Assets/         Characters, vehicles, particles and textures
├── Blueprints/     Pawns, components and abilities
├── DataAssets/     Pawn data, input, ability sets and cameras
├── Experiences/    Experiences and action sets
├── Maps/           The maps above
└── UI/             Debug display, health bar and loading screen
```

Each map sets its Experience in **Default Gameplay Experience** of the **World Settings**. To see how a map is set up, start from that Experience.
There is no menu to change the Experience while playing.

## Network Test

https://github.com/user-attachments/assets/02d8277e-fecb-44cf-9352-5dcf10f7930d

This video shows a client connected to a listen server, with a round-trip latency of 200 ms and a packet loss of 10% in each direction.
The client switches between pawns, and the input and abilities change with them.
