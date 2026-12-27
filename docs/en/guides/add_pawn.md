# Add a Pawn

English | [日本語](../../ja/guides/add_pawn.md)

This page adds another pawn, and lets the player change to it.
For the design, see [Movement and Camera](../architecture.md#movement-and-camera).

- [Select a Base Class](#select-a-base-class)
- [Create the Pawn](#create-the-pawn)
- [Use the Pawn](#use-the-pawn)
- [Write Your Own Movement](#write-your-own-movement)
- [Use Another Base Class](#use-another-base-class)

## Select a Base Class

| Base class | Movement | Plugin |
| :--- | :--- | :--- |
| `AGCFCharacterWithAbilities` | `CharacterMovementComponent` | `GameCoreFramework` |
| `AGCFPawnWithAbilities` | None. Add a movement component, or write your own | `GameCoreFramework` |
| `AGCFHumanoidWithAbilities` | Mover, with a capsule and a skeletal mesh | `GCFMover` |
| `AGCFAvatarPawnWithAbilities` | Mover, with a skeletal mesh and a collision of your choice | `GCFMover` |
| `AGCFWheeledVehiclePawn` | Chaos vehicle | `GCFVehicles` |

Except for the vehicle, each class also exists without `WithAbilities`, for pawns without an ability system.

## Create the Pawn

1. Create a Blueprint class from the base class.
2. If the pawn can jump or crouch, add a `GCFLocomotionActionComponent`.
3. Create a data asset of the class `GCFPawnData`, and set the Blueprint as its **Pawn Class**.
4. Set the input, the camera and the abilities in the pawn data. Pawns can share these assets.

   | Property | Content |
   | :--- | :--- |
   | Ability Sets | [Abilities](add_ability.md) of this pawn |
   | Default Mapping Contexts | Keys that are active while the player controls this pawn |
   | Input Config | Tags of the input that belongs to this pawn |
   | Default Camera Mode | The camera |
   | Movement Config | The speed and the acceleration. Optional |

Moving and looking need no input config here. They belong to the player and work with every pawn, but their keys must be in an active mapping context.

## Use the Pawn

To start with the pawn, set its pawn data as **Default Pawn Data** of the Experience.

To change to the pawn while playing:

1. Place the pawn in the map.
2. Select its `GCFPawnExtensionComponent`, and set **Pawn Data**. A pawn without pawn data receives no input and no abilities.
3. Call **Possess** of the PlayerController on the server.

The input, the abilities and the camera change with the pawn.

If you spawn the pawn while playing, call `SetPawnData` of the component on the server instead of step 2. It works only once for each pawn.

## Write Your Own Movement

Derive a class from `AGCFPawnWithAbilities`, and override the functions of `IGCFLocomotionInputHandler` that it needs. The controller does not have to know the new class.

The example needs these modules in your `Build.cs`: `GameCoreFramework`, `AIModule`, `EnhancedInput`, `GameplayAbilities`, `GameplayTags`, `ModularGameplay` and `ModularGameplayActors`.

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
	// The base class does not tick.
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = true;
}

void AHoverboard::HandleMoveInput_Implementation(const FVector2D& InputValue, const FRotator& MovementRotation)
{
	// X is forward and Y is right. The vector is zero when the key is released.
	MoveIntent = MovementRotation.RotateVector(FVector(InputValue.X, InputValue.Y, 0.0));
}

void AHoverboard::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	// Speeds up and slows down gradually, like something that floats.
	CurrentVelocity = FMath::VInterpTo(CurrentVelocity, MoveIntent * 1200.0, DeltaSeconds, 1.5f);
	AddActorWorldOffset(CurrentVelocity * DeltaSeconds, true);
}
```

> [!IMPORTANT]
> `HandleMoveInput` is called only on the machine of the player, so this example moves only there. The engine's `FloatingPawnMovement` has the same limit. For multiplayer, use the `CharacterMovementComponent`, Mover or a Chaos vehicle, which send the movement to the server, or write this part yourself.

## Use Another Base Class

If the pawn cannot be derived from a class of GCF, add these parts to it. `AGCFWheeledVehiclePawn` in `GCFVehicles` is an example.

| Part | Needed for |
| :--- | :--- |
| `UGCFPawnExtensionComponent`, `UGCFPawnReadyStateComponent` | Pawn data, input and abilities |
| `UGCFPawnInputBridgeComponent` | Input of the pawn |
| `UGCFCameraComponent` | Camera modes |
| `IGCFLocomotionInputHandler` | Movement input |

The pawn also has to tell `UGCFPawnExtensionComponent` about its controller:

| In | Call |
| :--- | :--- |
| `PossessedBy`, `OnRep_Controller` | `OnControllerAssigned` |
| `UnPossessed` | `HandleControllerChanged` |
| `OnRep_PlayerState` | `HandlePlayerStateReplicated` |
