# Add Health to a Pawn

English | [日本語](../../ja/guides/add_health.md)

This page adds health, damage and death to a pawn. It needs the `GCFCombat` plugin, and a pawn with an ability system, such as `GCFCharacterWithAbilities`.

- [1. Add the Component](#1-add-the-component)
- [2. Set the Starting Values](#2-set-the-starting-values)
- [3. Apply Damage](#3-apply-damage)
- [4. Handle the Death](#4-handle-the-death)
- [Respawn](#respawn)

## 1. Add the Component

Add a `GCFHealthComponent` to the Blueprint of the pawn, or to its C++ constructor.

The component adds two attribute sets to the pawn:

| Attribute set | Attributes |
| :--- | :--- |
| `GCFHealthAttributeSet` | `Health`, `MaxHealth`, and `Damage` and `Heal`, which change the health |
| `GCFCombatAttributeSet` | `BaseDamage` and `BaseHeal`, the strength of this pawn |

Add it to the class, not to a pawn that is already spawned. The server and the clients have to create the attribute sets at the same time.

## 2. Set the Starting Values

All attributes start at 0, so the pawn has no health yet.

1. Create a Blueprint class with the parent `GameplayEffect`, named `GE_InitializeAttributes`. Set the **Duration Policy** to **Instant**.
2. Add two **Modifiers** with the operation **Override**:

   | Attribute | Magnitude |
   | :--- | :--- |
   | `GCFHealthAttributeSet.MaxHealth` | 100 |
   | `GCFCombatAttributeSet.BaseDamage` | 10 |

3. Create a data asset of the class `GCFAbilitySet`, named `DA_AbilitySet_BaseStatus`. Add the effect to **Granted Gameplay Effects**.
4. Add the ability set to **Ability Sets** of the pawn data.

When the maximum is set for the first time, the health is set to the same value.

## 3. Apply Damage

1. Create an instant `GameplayEffect`, named `GE_Damage`, and add `GCFDamageExecution` to its **Executions**.
2. When you apply it, set the magnitude of the tag `SetByCaller.DamageMultiplier` with **Assign Tag Set By Caller Magnitude**. Without it, there is no damage, and an error is logged.

The damage is `BaseDamage` of the attacking pawn, multiplied by this value.

Healing works in the same way, with `GCFHealExecution`, `SetByCaller.HealMultiplier` and `BaseHeal`.

To show the health in the UI, use the events `OnHealthChanged` and `OnMaxHealthChanged` of the component.

## 4. Handle the Death

When the health reaches 0, the component sends the gameplay event `Gameplay.Event.Dead` to the pawn. An ability has to react to it. Without the ability, the pawn stays alive with a health of 0.

1. Create a Blueprint class with the parent `GCFGameplayAbility_Death`, named `GA_Death`.
2. Implement **ActivateAbility**. For example, play an animation, wait for some seconds, and call **End Ability**.
3. Add it to **Granted Gameplay Abilities** of `DA_AbilitySet_BaseStatus`, without an input tag.

The death has two steps:

| Step | When | Result |
| :--- | :--- | :--- |
| Death started | The ability is activated | Other abilities are canceled. The pawn stops, and its collision is disabled |
| Death finished | The ability ends | The pawn becomes a corpse, and `Message.CorpseCreated` is sent |

The base classes of the pawns do this through `IGCFDeathHandler`. If your pawn has another base class, implement this interface.

A corpse is destroyed after five minutes. To destroy it earlier, create a Blueprint class with the parent `GCFCorpseManagerComponent`, and add it to `GCFGameState` with the **Add Components** action of the Experience, only on the server. Add these entries to its **Disposal Policies**:

| Policy | Destroys the corpse | Ownership Filter in the sample |
| :--- | :--- | :--- |
| `GCFCorpseDisposalPolicy_OnOwnerRespawn` | When its player respawns | `PlayerOwnedOnly` |
| `GCFCorpseDisposalPolicy_Timer` | After some seconds | `NonPlayerOwnedOnly` |

## Respawn

To let the player respawn with a key:

1. Add `GCFPlayerSpawningManagerComponent` to `GCFGameState` with the **Add Components** action, only on the server. **Min Respawn Delay** of a Blueprint derived from it changes the waiting time, which is 3 seconds by default.
2. Give the player the ability `GCFGameplayAbility_RequestRespawn` with an input tag that starts with `InputTag.Ability.Player`. See [Add an Ability](add_ability.md).
3. Put the key in a mapping context that is added by the **Add Input Mapping** action of the Experience, because the contexts of the pawn are removed with the pawn.

The player gets a new pawn, and the old one stays as a corpse. To remove it at the same time, use the policy `GCFCorpseDisposalPolicy_OnOwnerRespawn` described above.

`L_GCF_CombatDemo` of the [sample project](../sample.md) is a complete example. Its Experience is `BP_ExperienceCombat`.
