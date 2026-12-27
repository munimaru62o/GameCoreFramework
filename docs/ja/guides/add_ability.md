# Add an Ability

[English](../../en/guides/add_ability.md) | 日本語

このページでは、キー入力で発動するアビリティを追加します。[Getting Started](../getting_started.md) で作成したプロジェクトからの続きとして説明しますが、他のプロジェクトでも手順は同じです。
設計の背景については、[アビリティ](../architecture.md#アビリティ)を参照してください。

まず、そのアビリティを誰が持つかを決定します。入力タグ（Input Tag）をそれに合わせる必要があります。

| 所有者（Owner） | 使用するケース | 入力タグ（Input Tag） |
| :--- | :--- | :--- |
| Pawn（ポーン） | 射撃など、この種類のポーンのみが使用できる場合 | `InputTag.Ability.Pawn.*` |
| Player（プレイヤー） | インタラクションなど、プレイヤーがすべてのポーンで使用できる場合 | `InputTag.Ability.Player.*` |

- [1. アビリティの作成](#1-アビリティの作成)
- [2. 入力タグの作成](#2-入力タグの作成)
- [3. アビリティの付与](#3-アビリティの付与)
- [4. キーの割り当て](#4-キーの割り当て)
- [トラブルシューティング](#トラブルシューティング)

## 1. アビリティの作成

1. `GCFGameplayAbility` を親クラスとする Blueprint クラスを作成し、`GA_Action` と名付けます。
2. **ActivateAbility** イベントを実装し、最後に **End Ability** を呼び出します。最初のテストでは、その間に **Print String** を置くだけで十分です。
3. **Activation Policy** を選択します。

   | 値 | アビリティの発動タイミング |
   | :--- | :--- |
   | `OnInputTriggered`（デフォルト） | キーが押されたとき |
   | `WhileInputActive` | キーが押されている間、繰り返し |
   | `OnSpawn` | 付与されたとき（キー不要）。ステップ 2 と 4 は不要です |

## 2. 入力タグの作成

**Project Settings > Gameplay Tags** で、タグ `InputTag.Ability.Pawn.Action` を追加します。プレイヤーのアビリティの場合は、`InputTag.Ability.Player.Action` を追加してください。

## 3. アビリティの付与

`GCFAbilitySet` クラスのデータアセットを作成し、**Granted Gameplay Abilities** にエントリを追加します。

| プロパティ | 値 |
| :--- | :--- |
| Ability | `GA_Action` |
| Input Tag | ステップ 2 で作成したタグ |

次に、作成したアビリティセットを所有者に追加します。

- **Pawn（ポーン）**: Pawn Data の **Ability Sets** に追加します。ポーンのクラスは、`GCFCharacterWithAbilities` のように Ability System を持っている必要があります。
- **Player（プレイヤー）**: Experience に **Add Abilities** アクションを追加します。**Actor Class** に `GCFPlayerState` を指定し、**Granted Ability Sets** にアビリティセットを追加したエントリを作成します。

## 4. キーの割り当て

1. 値型が **Digital (bool)** の Input Action を作成し、`IA_Action` と名付けます。
2. 任意のキーを設定して、Input Mapping Context（`IMC_Default`）に追加します。
3. Input Config の **Ability Input Actions** に、`IA_Action` とステップ 2 のタグのエントリを追加します。**Native Input Actions** はコード内でタグをバインドするコンポーネント専用のため、使用しないでください。
   - **Pawn**: `DA_InputConfig_Pawn`
   - **Player**: `DA_InputConfig_Player`

プレイしてキーを押してみてください。

プレイヤーのキーをすべてのポーンで機能させたい場合は、そのキーを専用の Mapping Context にまとめ、Experience の **Add Input Mapping** アクションで追加してください。Pawn Data 内の Mapping Context は、プレイヤーがポーンから離れたときに削除されます。

## トラブルシューティング

| 問題 | 原因 |
| :--- | :--- |
| ログに `GCFAbilityInputRouter: Invalid input tag` と出力される | タグが `InputTag.Ability.Pawn` または `InputTag.Ability.Player` で始まっていません |
| 何も起こらず、メッセージも出ない | キーが有効な Mapping Context に含まれていない、エントリが **Native Input Actions** に登録されている、またはそのタグで付与されたアビリティが存在しません |
| アビリティが一度しか動作しない | **End Ability** を呼び出していません |
