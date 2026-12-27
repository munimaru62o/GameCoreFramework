# Add an Ability

English | [日本語](../../ja/guides/add_ability.md)

This page adds an ability that is activated with a key. It continues from the project of [Getting Started](../getting_started.md), but the steps are the same in other projects.
For the design, see [Abilities](../architecture.md#abilities).

First decide who has the ability. The input tag has to match:

| Owner | When to use it | Input tag |
| :--- | :--- | :--- |
| Pawn | Only this kind of pawn can use it, such as shooting | `InputTag.Ability.Pawn.*` |
| Player | The player can use it with every pawn, such as interacting | `InputTag.Ability.Player.*` |

- [1. Create the Ability](#1-create-the-ability)
- [2. Create the Input Tag](#2-create-the-input-tag)
- [3. Grant the Ability](#3-grant-the-ability)
- [4. Assign a Key](#4-assign-a-key)
- [Troubleshooting](#troubleshooting)

## 1. Create the Ability

1. Create a Blueprint class with the parent `GCFGameplayAbility`, named `GA_Action`.
2. Implement the event **ActivateAbility**, and call **End Ability** at the end. For a first test, a **Print String** between them is enough.
3. Select the **Activation Policy**:

   | Value | The ability is activated |
   | :--- | :--- |
   | `OnInputTriggered` (default) | When the key is pressed |
   | `WhileInputActive` | Repeatedly while the key is held |
   | `OnSpawn` | When it is granted, without a key. Steps 2 and 4 are not needed |

## 2. Create the Input Tag

In **Project Settings > Gameplay Tags**, add the tag `InputTag.Ability.Pawn.Action`. For an ability of the player, add `InputTag.Ability.Player.Action`.

## 3. Grant the Ability

Create a data asset of the class `GCFAbilitySet`, and add an entry to **Granted Gameplay Abilities**:

| Property | Value |
| :--- | :--- |
| Ability | `GA_Action` |
| Input Tag | The tag of step 2 |

Then add the ability set to its owner:

- **Pawn**: add it to **Ability Sets** of the pawn data. The class of the pawn must have an ability system, such as `GCFCharacterWithAbilities`.
- **Player**: add the action **Add Abilities** to the Experience. Add an entry with `GCFPlayerState` as the **Actor Class**, and the ability set in **Granted Ability Sets**.

## 4. Assign a Key

1. Create an Input Action of the type **Digital (bool)**, named `IA_Action`.
2. Add it to the Input Mapping Context, `IMC_Default`, with a key.
3. Add an entry with `IA_Action` and the tag of step 2 to **Ability Input Actions** of an input config. Do not use **Native Input Actions**, which are only for components that bind the tag in code.
   - **Pawn**: `DA_InputConfig_Pawn`
   - **Player**: `DA_InputConfig_Player`

Play, and press the key.

If a key of the player should work with every pawn, put it in a mapping context of its own, and add that with the action **Add Input Mapping** of the Experience. The contexts in the pawn data are removed when the player leaves the pawn.

## Troubleshooting

| Problem | Cause |
| :--- | :--- |
| `GCFAbilityInputRouter: Invalid input tag` in the log | The tag does not start with `InputTag.Ability.Pawn` or `InputTag.Ability.Player` |
| Nothing happens, and there is no message | The key is not in an active mapping context, the entry is in **Native Input Actions**, or no ability was granted with the tag |
| The ability works only once | It does not call **End Ability** |
