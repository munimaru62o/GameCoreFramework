# Architecture

[English](../en/architecture.md) | 日本語

このページでは、GCF の設計とその理由について説明します。手順については、各ガイドを参照してください。

- [アビリティを追加する](guides/add_ability.md)
- [ポーンを追加する](guides/add_pawn.md)
- [ポーンに体力を追加する](guides/add_health.md)
- [コンポーネントで入力をバインドする](guides/bind_input.md)

目次:

- [GCF が担う領域](#gcf-が担う領域)
- [プレイヤーとポーン](#プレイヤーとポーン)
- [構造](#構造)
- [初期化](#初期化)
- [入力](#入力)
- [アビリティ](#アビリティ)
- [移動とカメラ](#移動とカメラ)
- [パフォーマンス](#パフォーマンス)

## GCF が担う領域

GCF はゲームが4つの層で構成されることを前提としており、そのうち2番目の層を提供します。

1. **エンジン**: Unreal Engine。
2. **コアフレームワーク**: GCF。入力のルーティングやポーンのインターフェースなど、異なるジャンルのゲームで共通する要素。
3. **フィーチャー（機能）**: 2番目の層のルールに従う具体的な機能（銃器や魔法など）。Game Feature プラグインとして構成できます。
4. **プロジェクトと Experience**: 各マップが使用する機能の組み合わせ。

プレイヤーがポーンを切り替えたり、ゲーム実行中に機能が追加されたり、プレイヤーが途中参加（Late Join）したりするゲーム向けに作られています。こうしたゲームでは、以下のような問題が起きがちです。

- 入力・アビリティ・カメラは互いに依存し合っているが、準備完了の順序が毎回異なる。
- 途中参加したクライアントは、それ以前に送信されたイベントを取りこぼす。
- 入力コードが特定のポーンクラスを参照しているため、新しい種類のポーンが増えるたびに変更が必要になる。
- コードをポーン、コントローラー、PlayerState のどこに書くべきか分かりにくくなる。

### GCF を使用すべきケース

GCF は素早い立ち上げよりも明確なルールを優先します。ボタン1つを追加するにもアセットやゲームプレイタグが必要になりますが、100個目のアビリティも1個目と同じ手順で追加できます。

以下のようなケースに適しています。

- ビークルへの乗り込みやキャラクターの切り替えなど、プレイヤーがポーンを変更するゲーム
- 長期間にわたって開発されるマルチプレイヤーゲーム
- コアを変更せずに多くのコンテンツを追加していくチーム

以下のようなケースには過剰になる可能性が高いです。

- 数週間で破棄されるプロトタイプ
- ポーンとカメラがそれぞれ1種類しかないシングルプレイヤーゲーム

### Lyra との違い

Lyra Starter Game はこの設計の好例ですが、コア部分に武器などのシューター向け要素が含まれており、別ジャンルのゲームを作る際にはそれらを取り除く必要があります。
GCF は Lyra のアプローチと一部のコードを活用しつつ、そうした要素を除いています。どのコードが Lyra 由来であるかについては、[NOTICE.md](../../NOTICE.md) に記載されています。

## プレイヤーとポーン

GCF ではプレイヤーに属するものとポーンに属するものを分離しています。コード内のコメントでは、これらを「魂（soul）」と「体（body）」と呼んでいます。

| | プレイヤー（「魂」） | ポーン（「体」） |
| :--- | :--- | :--- |
| アクター | PlayerController、PlayerState | Pawn |
| ライフサイクル | プレイヤーが接続している間 | 破壊されるまで。プレイヤーは乗り降りし、別のポーンに移ることができる |
| 入力 | 移動や視点操作など、どのポーンでも機能するもの | ジャンプやハンドブレーキなど、特定のポーンに属するもの |
| アビリティ | インタラクションなど、ポーンが変わっても維持されるもの | 射撃など、プレイヤーがそのポーンを操作している間だけ利用できるもの |
| 定義場所 | Experience | Pawn Data |

機能を追加する際は、まずそれがどちらに属するかを判断してください。

## 構造

```mermaid
flowchart LR
    Experience[Experience] -- コンポーネント、<br/>入力、アビリティを追加 --> PC
    subgraph Player
        PC[PlayerController<br/>入力、ルーティング]
        PS[PlayerState<br/>プレイヤーのアビリティ]
    end
    PC -- InputTag.Ability.Player.* --> PS
    PC -- InputTag.Ability.Pawn.*<br/>移動入力 --> Pawn[Pawn<br/>移動、ポーンのアビリティ]
    PawnData[Pawn Data] -- 入力、アビリティ、<br/>カメラ、移動を提供 --> Pawn
```

設定の大部分は C++ ではなくアセットで行います。

| アセット | 内容 |
| :--- | :--- |
| `UGCFExperienceDefinition` | マップで使用する構成：デフォルトのポーン、およびコンポーネント・アビリティ・入力・ウィジェットを追加するアクション |
| `UGCFExperienceActionSet` | 複数の Experience で共有するアクション、または Shipping ビルドで除外するデバッグ機能 |
| `UGCFPawnData` | ポーンのクラス、アビリティ、入力、カメラ、移動、AI |
| `UGCFAbilitySet` | まとめて付与されるアビリティ、エフェクト、アトリビュートセット |
| `UGCFInputConfig` | 各 Input Action がどのゲームプレイタグを持つか |

これらのクラスが各要素を結びつけます。それぞれの役割は以下の通りです。

| クラス | 所有者（Owner） | 役割 |
| :--- | :--- | :--- |
| `UGCFInputBindingManagerComponent` | PlayerController | 入力のバインドと解除 |
| `UGCFAbilityInputRouterComponent` | PlayerController | アビリティ入力をプレイヤーまたはポーンへ送信 |
| `UGCFLocomotionDirectionComponent` | PlayerController（Experience により追加） | 移動入力をポーンへ送信 |
| `UGCFCameraControlComponent` | PlayerController（Experience により追加） | カメラの回転とズーム |
| `UGCFPlayerExtensionComponent` | PlayerState | プレイヤーの初期化 |
| `UGCFPawnExtensionComponent` | Pawn | ポーンの初期化と Pawn Data の適用 |
| `UGCFLocomotionActionComponent` | Pawn（Blueprint で追加） | ジャンプやしゃがみをポーンへ送信 |

## 初期化

`OnPossessed` のようなイベントは取りこぼしたり、必要なデータが揃う前に届いたりすることがあります。そのため GCF ではイベントではなく「ステート（状態）」を待ちます。後から起動したコンポーネントは現在のステートを読み取り、そこから処理を進めます。

`UGCFPawnExtensionComponent` は、エンジンの `UGameFrameworkComponentManager` が持つ初期化ステートに沿ってポーンを進行させます。

| ステート | 意味 |
| :--- | :--- |
| `InitState.Spawned` | ポーンが存在する |
| `InitState.DataAvailable` | Pawn Data が設定されている（クライアントではレプリケーションが完了している） |
| `InitState.DataInitialized` | Pawn Data のアビリティ、Input Config、移動設定が適用されている |
| `InitState.GameplayReady` | 他のコンポーネントからポーンを利用できる |

`UGCFPlayerExtensionComponent` も PlayerState に対して同様の処理を行います。

`UGCFPawnReadyStateComponent` と `UGCFPlayerReadyStateComponent` は、これらのステートを憑依状態などの他条件と組み合わせて扱います。ポーンの準備ができたときにコードを実行するには、`RegisterAndExecuteDelegate` でデリゲートを登録します。登録時に現在のステートで即座に呼ばれ、以降ステートが変化するたびに呼ばれます。

## 入力

ポーンの `SetupPlayerInputComponent` は決まったタイミングで呼ばれます。その時点では Pawn Data がまだレプリケーションされていない場合があり、後から Experience によって追加される入力もまだ存在しません。

GCF では、コンポーネントが自身で入力をバインドするのではなく、PlayerController にバインド要求を送信し、必要なものが揃った時点で PlayerController がバインドを行います。

```mermaid
sequenceDiagram
    participant C as Component
    participant M as UGCFInputBindingManagerComponent
    participant X as UGCFInputContextComponent
    participant I as UGCFInputComponent
    C->>M: バインド要求
    Note over M: 要求を保持する
    X->>M: プレイヤーとポーンの準備完了
    M->>C: Input Config を渡して要求を実行
    C->>I: 対象タグのアクションをバインド
    Note over M,I: その後：プレイヤーがポーンから離脱
    M->>I: ポーンのバインドを解除
```

`UGCFInputContextComponent` は、PlayerState と憑依中のポーンの両方が準備完了になったときに入力を許可します。その後、コンポーネントは Input Config 内からゲームプレイタグによって Input Action を検索します。

マネージャーはバインド後も要求を保持します。たとえば Game Feature によって Input Config が追加・削除された場合や、コントローラーの `InputComponent` が再生成された場合などに、再度要求をバインドします。

### プレイヤーの入力とポーンの入力

要求を送信するオブジェクトがポーン自身またはポーン内の要素（コンポーネントなど）である場合、その要求はポーンに属します。それ以外はすべてプレイヤーに属します。

| | プレイヤー | ポーン |
| :--- | :--- | :--- |
| Input Config の追加元 | Experience の **Add Input Binds** アクション | Pawn Data の **Input Config** |
| Mapping Context の追加元 | Experience の **Add Input Mapping** アクション | Pawn Data の **Default Mapping Contexts** |
| プレイヤーがポーンから離れたときの解除 | なし | あり |

### Native Input と Ability Input

Input Config には2つのリストがあります。

- **Native Input Actions**: コンポーネントがコード上で各タグ（`InputTag.Move` など）をバインドします。
- **Ability Input Actions**: すべてのエントリが自動的にバインドされ、そのタグが[アビリティシステムコンポーネント](#アビリティ)へ送信されます。

バインドを持つのはローカルプレイヤーのみです。待機中のものを含めすべての要求を確認するには、`UGCFInputBindingManagerComponent::DumpInputBindings` を呼び出してください。

## アビリティ

通常、ゲームではプレイヤーごとに1つの Ability System Component（ASC）を PlayerState またはポーンのどちらかに配置します。しかし、プレイヤーがポーンを切り替えるゲームではどちらにも難しさがあります。

- **ポーンのみに配置する場合**: ポーンが破壊されると、プレイヤーのエフェクトやクールダウンが失われます。
- **PlayerState のみに配置する場合**: プレイヤーがポーンを切り替えるたびに、全ポーンのアビリティを追加・削除する必要があります。

GCF では両方を併用します。プレイヤーに属するアビリティは PlayerState に残り、ポーンのアビリティはポーンに残ります。プレイヤーがポーンから離れるときは、入力の送信先が変わるだけです。

```mermaid
flowchart LR
    Input[Input Action] --> Bridge[Input Bridge<br/>プレイヤーまたはポーン]
    Bridge -- Input Tag --> Router[UGCFAbilityInputRouterComponent]
    Router -- InputTag.Ability.Player.* --> PS[PlayerState の ASC]
    Router -- InputTag.Ability.Pawn.* --> Pawn[憑依中ポーンの ASC]
```

1. Input Config が Input Action に `InputTag.Ability.Pawn.Action` などのタグを割り当てます。
2. キーが押されると、Input Bridge はこのタグのみを `UGCFAbilityInputRouterComponent` に送信します。
3. ルーターはタグの先頭部分によって ASC を選択します。これを決めるのはどの Input Config に含まれているかではなく、入力のタグそのものです。
4. ASC は、同じタグで付与されていたアビリティを発動します。

入力側はどのアビリティを発動するかを知りません。2つのポーンが同じタグを使って異なるアビリティを発動することもできます。

`AGCFPlayerState` は ASC を持っています。ポーン側は、`AGCFCharacterWithAbilities` のようにクラス名が `WithAbilities` で終わるポーンが ASC を持ちます。

移動、ジャンプ、しゃがみ、運転はアビリティではありません。これらについては[移動とカメラ](#移動とカメラ)で説明します。

### Owner と Instigator

ASC の `OwnerActor` は、誰がポーンに憑依しているかにかかわらず、常にその ASC を持つアクターです。GAS はこれをエフェクトの Instigator（発生源）として使用します。

| ASC | `OwnerActor` および Instigator | `AvatarActor` |
| :--- | :--- | :--- |
| PlayerState | PlayerState | 憑依中のポーン（存在しない場合は PlayerState） |
| Pawn | Pawn | Pawn |

- ポーンのアビリティによるエフェクトは、そのポーンのアトリビュートとタグを使用します。これはプレイヤーが攻撃後に別のポーンへ切り替えた場合でも変わりません。
- エフェクトを引き起こしたプレイヤーを特定するには、Instigator を `UGCFVerbMessageHelpers::GetPlayerStateFromObject` に渡します。プレイヤーがすでにポーンから離れている場合は何も返されません。
- `Message.Elimination` の Instigator は、プレイヤーが存在する場合は PlayerState、そうでない場合はポーンとなります。

## 移動とカメラ

キャラクターと車は基底クラスも移動コンポーネントも異なります。コントローラーがこれらを直接呼び出すと、ポーンの種類ごとに新しいコードが必要になります。

GCF では、コントローラーは「この方向に移動する」といったプレイヤーの意図のみを送信し、それをどう解釈するかは各ポーンが決定します。

```mermaid
flowchart LR
    Dir[UGCFLocomotionDirectionComponent<br/>コントローラー上] -- 移動 --> Handler
    Act[UGCFLocomotionActionComponent<br/>ポーン上] -- ジャンプ、しゃがみ --> Handler
    Handler[IGCFLocomotionInputHandler<br/>ポーンが実装]
    Handler --> CMC[CharacterMovementComponent]
    Handler --> Vehicle[ビークル移動]
    Handler --> Cache[ポーンに保存される値]
    Cache -- シミュレーションステップごと --> Mover[Mover]
```

1. `UGCFLocomotionDirectionComponent` が移動入力を受け取り、基準となる回転を計算します。
2. ポーンが実装している `IGCFLocomotionInputHandler` の `HandleMoveInput` を呼び出します。ジャンプやしゃがみも同様に `UGCFLocomotionActionComponent` から届きます。
3. ポーンは入力を自身の移動コンポーネントへ渡します。
   - `AGCFCharacter` は `AddMovementInput`、`Jump`、`Crouch` を呼び出します。
   - `AGCFWheeledVehiclePawn` はスロットル、ブレーキ、ステアリングを設定します。
   - **Use Mover Component** を有効にした `AGCFPawn` は値を保持するだけです。

インターフェースの各関数には空のデフォルト実装が用意されています。車にはしゃがみ用の関数が不要だからです。

### Mover

Mover はキーが押されたときに入力を受け取るのではなく、マルチプレイヤーでの予測やステップの再実行（再シミュレーション）のために、シミュレーションステップごとに入力を要求します。

そのためポーン側に入力を保存し、`UGCFLocomotionInputProducer` が `IGCFLocomotionInputProvider` を通じてそれを読み取ります。移動とジャンプ以外の入力も必要なポーンの場合は、そこからプロデューサーを派生させてください。`UGCFHumanoidInputProducer` はしゃがみ操作を追加しています。

Mover を使うポーンと `CharacterMovementComponent` を使うポーンを同一ゲーム内で併用し、プレイヤーが切り替えることも可能です。そのためにコントローラー側で特別な設定をする必要はありません。

### カメラ

どの方向を「前（Forward）」とするかはカメラが決めます。各カメラモードには **Rotation Policy** が設定されています。

| ポリシー | 移動の基準 |
| :--- | :--- |
| `FreeLook`、`CameraDriven` | カメラ |
| `Fixed` | ワールド座標系（カメラが真上から見下ろす場合など） |

カメラモードが切り替わると、`UGCFCameraComponent` がポリシーをゲームプレイメッセージとして送信し、`UGCFLocomotionDirectionComponent` が次の入力からそれを反映します。両者は互いに直接参照しません。

カメラは Pawn Data の **Default Camera Mode** を使用します。エイム時や別のアクターを注視するときなど、一時的に別のモードを追加することもできます。

```cpp
FGCFCameraModeRequest Request;
Request.CameraMode = AimCameraMode;
Request.Priority = 10;
CameraHandle = CameraComponent->AddCameraModeScoped(Request);

CameraHandle.Reset(); // 元のモードへブレンドして戻る
```

- 最も優先度（Priority）が高いモードが使用されます。同じ優先度のモードが複数ある場合は、最後に追加されたものが使用されます。
- モードは任意の順序で削除できます。削除すると次のモード、またはデフォルトモードへブレンドして戻ります。
- `TargetActor` を指定すると、そのモードで別のアクターを注視します。対象のアクターが破棄されると、そのモードは削除されます。
- `bApplyPolicy` が `false` の場合、視点のみが切り替わります。カーソルや移動方向はそのまま維持されます。

Blueprint では、`AddCameraMode` と `RemoveCameraMode` を使用します。追加したモードは、ポーンを操作しているプレイヤーのマシン上でのみ影響します。

`UGCFGameplayAbility` を継承したアビリティでは、同じリクエストを `SetCameraMode` に渡して使用できます（C++、Blueprint 共通）。モードは、アビリティが終了またはキャンセルされると削除されます。それより前に削除するには `ClearCameraMode` を呼び出します。1つのアビリティが持てるモードは1つだけなので、`SetCameraMode` をもう一度呼び出すと、新しいモードへ直接ブレンドします。

カメラを変更するだけのアビリティであれば、`UGCFGameplayAbility_CameraMode` を継承した Blueprint を作成してください。グラフを組む必要はありません。**Camera Mode Request** で使用するモードを設定し、**End Policy** でキーをもう一度押したときに終了するか、離したときに終了するかを選択します。

### 移動パラメータ（Movement Values）

Pawn Data には、速度や加速度を指定する `UGCFMovementConfig` を設定できます。移動コンポーネントは `IGCFMovementConfigReceiver` を通じてこれを受け取るため、同じアセットを Mover と `CharacterMovementComponent` の両方で使い回せます。

### マルチプレイヤー

入力関数が呼ばれるのはプレイヤーのマシン上のみです。移動コンポーネント側で移動処理をサーバーへ送信する必要があります。

## パフォーマンス

GCF はイベントやステート変化に応じて動作し、`Tick` は必要な箇所でのみ使用します。

- `GCFInteraction` プラグインの `UGCFInteractionComponent` は 0.1 秒ごとにターゲットを検索します。
- `UGCFCorpseManagerComponent` は死体が存在する間だけ Tick します。
- `AGCFGameState` は Tick します。
- 移動、カメラ、アビリティの入力は、各コンポーネントおよび PlayerController によって毎フレーム更新されます。

ゲームプレイメッセージや拡張イベントは `Tick` の代替ではありません。それぞれがデリゲートを呼び出すため、毎フレーム送信すると Tick よりもコストが高くなることがあります。物理演算など毎フレーム実行する必要がある処理には `Tick` を使用してください。
