# Add Health to a Pawn

[English](../../en/guides/add_health.md) | 日本語

このページでは、ポーンに体力（Health）、ダメージ、死亡処理を追加します。`GCFCombat` プラグインと、`GCFCharacterWithAbilities` のような Ability System を持つポーンが必要です。

- [1. コンポーネントの追加](#1-コンポーネントの追加)
- [2. 初期値の設定](#2-初期値の設定)
- [3. ダメージの適用](#3-ダメージの適用)
- [4. 死亡処理の実装](#4-死亡処理の実装)
- [リスポーン](#リスポーン)

## 1. コンポーネントの追加

ポーンの Blueprint、または C++ コンストラクタに `GCFHealthComponent` を追加します。

このコンポーネントはポーンに2つの Attribute Set を追加します。

| Attribute Set | 属性（Attributes） |
| :--- | :--- |
| `GCFHealthAttributeSet` | `Health`、`MaxHealth`、および体力を変動させる `Damage` と `Heal` |
| `GCFCombatAttributeSet` | このポーンの威力を表す `BaseDamage` と `BaseHeal` |

すでにスポーン済みのポーンではなく、クラス側に追加してください。サーバーとクライアントで同時に Attribute Set を生成する必要があるためです。

## 2. 初期値の設定

すべての属性は初期値が 0 であるため、この時点ではポーンに体力がありません。

1. `GameplayEffect` を親クラスとする Blueprint クラスを作成し、`GE_InitializeAttributes` と名付けます。**Duration Policy** を **Instant** に設定します。
2. オペレーションを **Override** にした **Modifiers** を2つ追加します。

   | Attribute | Magnitude |
   | :--- | :--- |
   | `GCFHealthAttributeSet.MaxHealth` | 100 |
   | `GCFCombatAttributeSet.BaseDamage` | 10 |

3. `GCFAbilitySet` クラスのデータアセットを作成し、`DA_AbilitySet_BaseStatus` と名付けます。作成したエフェクトを **Granted Gameplay Effects** に追加します。
4. その Ability Set を Pawn Data の **Ability Sets** に追加します。

最大値が初めて設定されたとき、体力（Health）も同じ値に設定されます。

## 3. ダメージの適用

1. Instant の `GameplayEffect` を作成して `GE_Damage` と名付け、**Executions** に `GCFDamageExecution` を追加します。
2. エフェクトを適用する際は、**Assign Tag Set By Caller Magnitude** を使用して `SetByCaller.DamageMultiplier` タグのマグニチュードを設定します。これが設定されていないとダメージが発生せず、ログにエラーが出力されます。

ダメージ量は、攻撃側ポーンの `BaseDamage` にこの値を掛け合わせたものになります。

回復（Healing）も同様の仕組みで、`GCFHealExecution`、`SetByCaller.HealMultiplier`、`BaseHeal` を使用します。

UI に体力を表示するには、コンポーネントの `OnHealthChanged` および `OnMaxHealthChanged` イベントを利用してください。

## 4. 死亡処理の実装

体力が 0 に達すると、コンポーネントはポーンへゲームプレイイベント `Gameplay.Event.Dead` を送信します。これに対応するアビリティが必要です。アビリティがないと、体力が 0 のまま生存し続けます。

1. `GCFGameplayAbility_Death` を親クラスとする Blueprint クラスを作成し、`GA_Death` と名付けます。
2. **ActivateAbility** を実装します。たとえばアニメーションを再生し、数秒待ってから **End Ability** を呼び出します。
3. 入力タグ（Input Tag）を指定せずに、`DA_AbilitySet_BaseStatus` の **Granted Gameplay Abilities** に追加します。

死亡処理は以下の2段階で行われます。

| ステップ | タイミング | 結果 |
| :--- | :--- | :--- |
| Death started（死亡開始） | アビリティが発動したとき | 他のアビリティがキャンセルされ、ポーンが停止し、コリジョンが無効化されます |
| Death finished（死亡完了） | アビリティが終了したとき | ポーンが死体（Corpse）となり、`Message.CorpseCreated` が送信されます |

ポーンの基底クラスは `IGCFDeathHandler` を通じてこの処理を行います。独自の基底クラスを使用しているポーンの場合は、このインターフェースを実装してください。

死体は5分後に破棄されます。より早く破棄したい場合は、`GCFCorpseManagerComponent` を親クラスとする Blueprint クラスを作成し、Experience の **Add Components** アクションを使って `GCFGameState` に追加します（サーバーのみ）。その **Disposal Policies** に以下のエントリを追加してください。

| ポリシー | 死体を破棄する条件 | サンプルでの Ownership Filter |
| :--- | :--- | :--- |
| `GCFCorpseDisposalPolicy_OnOwnerRespawn` | 所有プレイヤーがリスポーンしたとき | `PlayerOwnedOnly` |
| `GCFCorpseDisposalPolicy_Timer` | 一定秒数経過後 | `NonPlayerOwnedOnly` |

## リスポーン

キー入力でプレイヤーがリスポーンできるようにするには、以下の手順を行います。

1. **Add Components** アクションを使って `GCFGameState` に `GCFPlayerSpawningManagerComponent` を追加します（サーバーのみ）。これを継承した Blueprint の **Min Respawn Delay** で待機時間を変更できます（デフォルトは 3 秒）。
2. `InputTag.Ability.Player` で始まる入力タグを指定して、プレイヤーに `GCFGameplayAbility_RequestRespawn` アビリティを付与します。[アビリティを追加する](add_ability.md) を参照してください。
3. ポーン側の Mapping Context はポーンとともに削除されるため、キーは Experience の **Add Input Mapping** アクションで追加される Mapping Context に設定します。

プレイヤーは新しいポーンを獲得しますが、古いポーンは死体として残ります。同時に削除したい場合は、前述の `GCFCorpseDisposalPolicy_OnOwnerRespawn` ポリシーを使用してください。

[サンプルプロジェクト](../sample.md) の `L_GCF_CombatDemo` が完全な構成例となっています。使用されている Experience は `BP_ExperienceCombat` です。
