# Architecture Overview

🌍 *Read this in other languages: [English](../../en/Architecture/overview.md) | [日本語 (Japanese)](../../ja/Architecture/overview.md)* *(Note: The English documentation is AI-translated from the original Japanese).*

## Overview

This project, "GameCoreFramework (GCF)," takes the modern architecture of Unreal Engine 5 (such as Lyra Starter Game), deconstructs it, and redesigns it as a **universal game framework** independent of any specific game genre.

Instead of merely extracting convenient features, it is built on the premise of conditions where design is most likely to break down in production: multiplayer, possession, late-joiners, and dynamic feature injection.
It aims to provide an architectural answer to questions like "Why does it break?" and "Where should the boundaries of responsibility be drawn?"

---

## Where GCF Fits

GCF assumes that a game is built from four layers, and provides the second one:

1. **Engine**: Unreal Engine.
2. **Core framework**: GCF. The parts that games of different genres share, such as input routing and the interfaces of pawns.
3. **Features**: Concrete features that follow the rules of the second layer, such as firearms or magic. They can be Game Feature plugins.
4. **Project and Experiences**: The combination of features that each map uses.

### Differences from Lyra

Lyra Starter Game is a good example of this design, but its core contains parts of a shooter, such as weapons, which have to be removed for a game of another genre.
GCF uses its approach and parts of its code without those parts. [NOTICE.md](../../../NOTICE.md) describes which code comes from Lyra.

---

## 🛑 Problems Solved and Objectives

In game development involving multiplayer and complex player behaviors, the following problems frequently occur:

- **Ambiguous Responsibilities:** Confusion over where to place logic (Pawn, Controller, or PlayerState) often leads to the creation of "God Classes."
- **Initialization Race Conditions:** Input, Ability, and Camera systems depend on each other, causing crashes due to inconsistent load orders.
- **State Desync:** Network latency and late-joiners cause discrepancies between the visual representation and the internal state.
- **Chain of Tight Coupling:** Direct coupling between inputs and abilities makes it difficult to swap out actors or playable characters.

The primary objective of this project is to create a structure that prevents these issues **through systemic architecture, rather than relying on operational care (the programmer's attentiveness).**

### 💡 Benefits of Adoption

By adopting this framework, development teams will reap the following benefits:

- Eliminates confusion about "where to write what" when dealing with possession and late-joiners.
- Frees developers from the hassle of individually tweaking initialization order bugs and complex dependencies between systems.
- Avoids changes to the core design when expanding gameplay mechanics like "riding vehicles" or "transforming into other characters."

---

## 📐 Core Design Philosophy

### 1. Clear Separation of "Soul" (Player) and "Body" (Pawn)
This framework clearly separates the responsibilities of persistent data and temporary vessels.

- **Player (Soul / Persistent):** Defines stats and persistent abilities that are maintained even when switching bodies (Pawns) (primarily handled by the PlayerState). Uses "Possession" of a body as a trigger to activate the features inherent to that body.
- **Pawn (Body / Temporary):** A physical entity that only defines the innate abilities and input bindings that its "shell" should possess (e.g., "accelerate/brake" for a car, "jump/walk" for a human).

This separation prevents logic from breaking in games involving possession and allows for the natural implementation of gameplay involving body-swapping.

### 2. Hybridization of Event-Driven and State-Based Models
Initially, the design was purely event-driven (using notifications via Delegates). However, we faced limitations unique to asynchronous multiplayer, such as "late-joiners missing past events" and "crashes caused by initialization order when relying on fleeting events like `OnPossessed`."

Therefore, we transitioned to a **hybrid architecture that treats these as "States" rather than events**, utilizing the `InitState` of the GameFrameworkComponentManager (GFCM). By implementing strict gate control that "prevents progressing to the next state until data, possession, and logic are all present," we achieved a robust structure where "the current situation can be accurately replicated at any time of joining, based on the state at that moment."

### 3. Gameplay Expansion via Data-Driven Design
We adopted a design where behaviors and abilities are not hardcoded in C++, but rather expanded through variations in DataAssets. Pawn and Ability configurations can be flexibly switched according to the gameplay.

### 4. Minimizing Baseline Overhead via Tickless Design
This framework is based on an **Event-Driven Model** and avoids per-frame `Tick` processing where possible.
The exceptions are the few parts that need Tick, such as detecting interactable targets (every 0.1 seconds), corpse management (only while corpses exist), and the GameState.
By deeply integrating with Gameplay Messages, Component Extension Events, and multicast delegates, unnecessary state polling is reduced.

This **keeps the framework's baseline CPU overhead low**, leaving more CPU time for gameplay logic and physics simulation.

---

## ✨ Unique Features of This Framework

### 1. Dual ASC Architecture and Tag-Based Routing
In standard Gameplay Ability System (GAS) design, it is customary to place the Ability System Component (ASC) on *either* the PlayerState or the Pawn. However, to clearly separate persistent abilities from swappable abilities, this framework adopts an architecture that **equips both the PlayerState (Soul) and the Pawn (Body) with an ASC (Dual ASC Architecture)**.

The greatest technical challenge in this unique setup is the input routing problem: "When a player presses a button, to which ASC (Soul or Body) should the input be dispatched?"
To eliminate tight coupling where inputs directly reference specific Ability classes or ASCs, this framework introduces the `InputBridge` and `AbilityRouter`.

The `UGCFAbilityInputRouterComponent` automatically dispatches inputs based on the hierarchy of the tag passed during input, following these rules:
- 🟢 When an `InputTag.Ability.Player.*` tag is received:
    - Routed to the **PlayerState's ASC** (Handled as a persistent ability of the soul, e.g., interaction).
- 🟠 When an `InputTag.Ability.Pawn.*` tag is received:
    - Routed to the **Pawn's ASC** (Handled as an ability dependent on the current body, e.g., shooting).

As a result, the input side (Controller or InputComponent) does not need to know "whose ASC it is." It becomes possible to **dynamically switch the execution target simply by throwing a "Tag."**

### 2. Next-Gen Movement System (Mover) Integration and Loosely Coupled Architecture
To maximize the potential of Unreal Engine 5's next-generation movement system, the "Mover" plugin, we have built a clean, lightweight `APawn`-based movement foundation that does not depend on the legacy `ACharacter`. It is in the optional `GCFMover` plugin.

- **The Intent "Bucket Relay" (Push ➔ Cache ➔ Pull):**
  Communication from the player's "movement intent" to "physical behavior" is clearly separated via interfaces. The input side throws the intent (Push) without caring about the target's class; the Pawn interprets and retains it based on its own body (Cache); and finally, the Mover's producer extracts it (Pull). This realizes a highly decoupled architecture. Consequently, even if a player's possession switches from a "jumping human" to a "non-jumping car," operations switch without changing the controller-side code.

- **Mixing CMC and Mover:**
  Pawns that use the legacy `CharacterMovementComponent` (CMC) and Pawns that use `Mover` can be used in the same game, and a player can switch between them. No special setup is needed on the Controller.

---

## 🛠 Developer Experience (DX): Simple Extensibility Encapsulating Complex Internals

Although this framework executes extremely complex asynchronous processing and routing internally, **it suppresses (encapsulates) this complexity to a minimum for the programmers and planners (users) who actually implement the gameplay.**

When adding new features, users do not need to modify existing core code. Safe expansion is possible through the following extremely simple steps.

### Example 1: Binding New Abilities and Inputs by Planners (Data-Driven)
There is no need to write new C++ code. By simply configuring two DataAssets that separate "ability definition" and "physical input," the system automatically determines the appropriate ASC (Soul or Body) and performs the routing.

#### 1. Assign an "Input Tag" to the Ability (`UGCFAbilitySet`)
Open the target ability set and configure the following elements:

- **Granted Gameplay Abilities:**
  - **Ability:** `GA_Fire` (The ability class to add)
  - **InputTag:** `InputTag.Ability.Pawn.Action` (Target domain automatically determined by the prefix)

#### 2. Bind Physical Operations (InputAction) to the Tag (`UGCFInputConfig`)
Open the input configuration and simply bind the standard Unreal InputAction to the tag defined above.

- **Ability Input Actions:**
  - **InputAction:** `IA_Action` (Physical input such as a mouse or gamepad button)
  - **InputTag:** `InputTag.Ability.Pawn.Action`

> Movement operations such as jumping, crouching, and accelerating a car are handled by the [Actor Control System](control_system.md), not by abilities.

### Example 2: Adding a "New Vehicle" by Programmers (Interface-Driven Opt-In)
For example, if you want to add a "Hoverboard" with entirely new physics behavior, you do not need to rewrite the input processing (`Input_Move`, etc.) on the controller side.
Simply implement the `IGCFLocomotionInputHandler` interface in the new Pawn class, receive the universal "movement intent (vector)," and interpret it as its unique propulsion force.

```cpp
// AGCFHoverboardPawn.cpp
// Just by overriding the interface function, it receives universal operations "pushed" from the controller.
void AGCFHoverboardPawn::HandleMoveInput_Implementation(const FVector2D& InputValue, const FRotator& MovementRotation)
{
    // Cache the "desired direction intent" calculated by the controller,
    // and convert it into physics thruster processing specific to the hoverboard.
    CachedMoveInput = InputValue;
    CachedMoveRotation = MovementRotation;
    UpdateHoverThrusters();
}
```

By simply operating "inside the rules of the architecture" like this, we provide a foundation where anyone can safely and rapidly mass-produce features.

---

## 🎯 Non-Goals and Target Scope

### Design Philosophy: Robustness over Speed

Rather than the initial speed of prototyping, this framework makes ensuring **"Mid-to-Long-Term Scalability"** and **"Deterministic Behavior"** its top design priorities.

To add a single button, it requires explicit procedures (rules) such as "creating a DataAsset" and "assigning a tag." Therefore, initial setup and learning require a certain cost. However, because of this enforced structure, **"adding the 100th ability" can be done with the exact same safety and order as "adding the 1st."**

When entering mid-to-long-term specification changes or a mass-production phase with a team of dozens, I believe this foundation leads to a stable iteration speed.

**[Projects Where It Delivers the Most Value]**
- Large-scale multiplayer games or long-term live-service titles planned for years of operation.
- Teams wanting to drastically reduce programmer QA (debugging) costs during content mass production.
- Games where "boarding vehicles" or "dynamic character changes (Possession)" are core mechanics.

**[Projects Where It Might Be Over-Engineering]**
- Mockup development intended to be thrown away in a few weeks without considering scalability.
- Small-scale games completed with only a single Pawn and single perspective, without any multiplayer or state transitions expected.

### ⚠️ About Performance Trade-offs
While this framework's "tickless design" is a powerful approach to lowering baseline CPU overhead, it relies heavily on event and state-monitoring driven models like `GameplayMessageRouter` and `GameFrameworkComponentManager (GFCM)`. 
Because of this, **if these systems are abused for extremely high-frequency processing that fires every frame (e.g., as a complete replacement for Tick), the overhead of delegate calls can conversely lead to an overall decrease in performance**. This is an architectural pitfall to be aware of. It is crucial to maintain a balance: use these systems appropriately, while ensuring that processes which genuinely need to Tick (such as physics calculations or per-frame camera updates) continue to be handled via Tick.

---

*Note: This project is currently in a state of evolution, and the current design is not the final answer. The design and form of separation of responsibilities are expected to evolve further through future implementation and validation.*