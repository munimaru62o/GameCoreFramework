# インプットシステム (InputBridge & Manager パターン)

🌍 *他の言語で読む: [English](../../en/Architecture/input_system.md) | [日本語 (Japanese)](../../ja/Architecture/input_system.md)* 

## 概要
本システムは、Unreal Engine 5の「Enhanced Input System」をベースにしながら、マルチプレイやポゼッション（憑依）特有の非同期問題（初期化のレースコンディション）を解決するために構築された入力ルーティング基盤です。

入力を処理するコンポーネントが、特定の入力設定（InputConfig）や対象のアクター（Pawn等）に直接依存しないよう、**Bridgeパターン**と**Manager（仲介者）パターン**を用いて高度に抽象化され、疎結合な構成を実現しています。

---

## 🛑 解決している課題

従来の入力バインド実装では、以下のような問題が頻発します。

1. **一瞬のイベントへの依存（レースコンディション）:**  
「ポゼス（憑依）された瞬間」という不確かなタイミングに依存すると、まだPawn側のデータロードが終わっていない状態で入力をバインドしようとし、Null参照によるクラッシュを招くリスクが高まります。

2. **Pawnへの入力処理の直書き（ハードコーディング）**  
`SetupPlayerInputComponent` 内に処理を直書きしてしまうと、乗り物（Vehicle）などに乗り換えた際の「動的な入力の切り替え（着脱）」が柔軟な機能の着脱を妨げる要因となります。

3. **魂と肉体の混同**  
システムメニューを開く入力（魂）と、ジャンプする入力（肉体）が同じ場所に記述され、肥大化します。

本システムでは、これらの課題を「4つのレイヤー（階層）」に分割することでアーキテクチャレベルで解決しています。

---

## 📐 アーキテクチャの4つのレイヤー

<img width="10509" height="5289" alt="input_system drawio" src="../../Assets/Images/input_system.drawio.png" />

*▲ クラス図の細部を確認される際は、画像をクリックするかダウンロードして拡大してご覧ください。*

本システムのクラス図は、大きく4つのレイヤーに分類されます。

### 1. Feature & Data Layer (データ駆動レイヤー)
入力をC++にハードコーディングせず、データアセットとして定義するレイヤーです。

- **`UGCFPawnData`** / **`UGCFInputConfig`**: そのPawnが持つべき「Input Mapping Context（IMC）」や、入力アクションの定義を保持します。

- **`GameFeatureAction`:** GameFeatureから、プレイヤーに紐づく設定ファイルを既存のコードを改修することなく動的に入力定義を注入します。

### 2. Lifecycle & Framework Layer (状態・ライフサイクル管理レイヤー)
ポゼッションや非同期ロードによる「ズレ」を吸収し、安全なタイミングを保証するレイヤーです。

- **`UGameFrameworkComponentManager` (GFCM):** システム全体のFeature状態を同期・監視します。

- **`UGCFPawnReadyStateComponent`** / **`UGCFPlayerReadyStateComponent`**: 肉体（Pawn）と魂（PlayerState）の初期化状態を個別に監視します。

- **`UGCFInputContextComponent`**: `FGCFContextBinder` を介して各ReadyStateを監視し、「入力バインドを行っても安全な状態（コンテキスト）」が整ったことをManagerへ通知します。

### 3. Core Manager & Routing Layer (仲介・ブリッジレイヤー)
本システムの中核であり、バインド要求と実際の入力設定を繋ぎ合わせるレイヤーです。

- **`UGCFInputBindingManagerComponent`**: 全ての入力バインド要求を受け付けるハブです。状態が未完了の場合は要求を保持し、`UGCFInputContextComponent` からの初期化シーケンスの完了が確認された直後に `BindWaitingRequests()` で安全にバインドを実行します。

- **`UGCFPlayerInputBridgeComponent`** / **`UGCFPawnInputBridgeComponent`**: `IGCFInputConfigProvider` インターフェースを実装し、それが「魂の入力設定」なのか「肉体の入力設定」なのかを抽象化してManagerへ提供します。

### 4. Consumer Layer (消費者レイヤー)
実際の入力を利用してゲームロジックを動かすレイヤーです。

- **`UGCFLocomotionDirectionComponent`** / **`UGCFLocomotionActionComponent`** / **`UGCFCameraControlComponent`**: これらは自分が「何のPawnを動かしているか」を知る必要がありません。単に `UGCFInputBindingManagerComponent` に対して「移動の入力をバインドしてほしい」と要求（Request）を投げるだけです。

---

## ⚙️ コアメカニズム：安全な非同期バインドのフロー

本システムにおける「入力バインドが安全に完了するまでの流れ」は以下の通りです。

1. **バインドの要求 (Request)**  
   コンシューマー（例：`UGCFLocomotionDirectionComponent`）が、`UGCFInputBindingManagerComponent` に対して入力アクションのバインドを要求します。

2. **待機 (Pending)**  
   この時点では、Pawnのデータがまだ非同期ロード中かもしれません。Managerは要求を即座に実行せず、**準備が整うまで保持**します。

3. **状態の確定 (Context Ready)**  
   GFCMの管理下でデータのロードとポゼッションが完了すると、`UGCFInputContextComponent` が「入力コンテキストが整った（OnContextChanged）」というイベントを発火します。

4. **安全な実行 (Execute)**  
   Managerは通知を受け取り、`UEnhancedInputLocalPlayerSubsystem` へのマッピングコンテキストの追加や、`UGCFInputComponent` に対する実際のデリゲートの紐付けを一斉に実行します。

5. **付け直し (Rebind)**  
   Managerは、バインドした後も要求を保持します。Game Featureなどで InputConfig が後から追加・削除されたときや、`InputComponent` が作り直されたときは、バインドをやり直します。

---

## 🎯 この設計によって得られるメリット

- **高い堅牢性とクラッシュ耐性**  
非同期環境やラグの激しいネットワーク下でも、ヌルポインタ参照によるクラッシュを設計レベルで抑制しています。

- **プラグアンドプレイの実現**  
新しい乗り物やキャラクターを追加する際、C++コードを改修することなく、データアセットのみで拡張可能です。`UGCFPawnData` に新しい InputConfig をセットするだけで、システムが自動的にルーティングを行います。

- **入力の動的着脱**  
ポゼッションが解除された際、Managerが `RemovePawnRequests()` を呼び出し、待機中の要求も含めて、古い肉体の入力を綺麗にクリーンアップするため、入力のゴースト（操作できないのに処理が走るバグ）を防ぎます。


