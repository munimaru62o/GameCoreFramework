# GameCoreFramework (GCF)

![Unreal Engine](https://img.shields.io/badge/Unreal_Engine-5.9+-white.svg?logo=unrealengine&logoColor=white&color=0E1128)
![Version](https://img.shields.io/badge/Version-0.11.0_Beta-blue.svg)
![License](https://img.shields.io/badge/License-MIT_%2B_UE_EULA-green.svg)

[English](README.md) | 日本語

GameCoreFramework は、Unreal Engine 5 向けの C++ ゲームプレイフレームワークであり、プラグイン形式で提供されています。
シングルプレイヤーおよびマルチプレイヤーゲームにおいて、多くのゲームに共通する要素（Possession（憑依）、入力、アビリティ、移動、カメラ、およびそれらの初期化順序）を扱います。
武器などのジャンル固有の機能は含まれていません。

本フレームワークは Lyra Starter Game の設計および一部のコードをベースにしており、シューター固有の要素を取り除いた構成になっています。

## デモ

https://github.com/user-attachments/assets/76183742-7c5f-4241-a3cd-a558fdf1612a

プレイヤーがキャラクター、球体（スフィア）、車を操作します。ポーンごとに、入力・アビリティ・カメラ・移動が切り替わります。
操作方法や、ネットワーク遅延環境下での2本目の動画については、[サンプルプロジェクト](docs/ja/sample.md)を参照してください。

## 特徴

- **Possession（憑依）**: プレイヤーは異なる移動システムを使用するポーン間を切り替えられます。古いポーンの入力とアビリティは削除され、新しいポーンのものが追加されます。
- **Abilities（アビリティ）**: `PlayerState` とポーンのそれぞれに Ability System Component が配置されています。入力はゲームプレイタグに基づいて、そのいずれかに送信されます。
- **Input（入力）**: アクションは、ポーン、そのデータ、コントローラーがすべて揃った時点でバインドされます。揃う順番は問いません。
- **Movement（移動）**: コントローラーはインターフェースを介してポーンに入力を渡すため、同じコントローラーをキャラクター、ビークル、および独自のポーンで使い回すことができます。
- **Experiences（エクスペリエンス）**: Lyra と同様に、マップのデフォルトポーン、入力、アビリティ、コンポーネントをアセットで定義します。
- **オプションのプラグイン**: コンバット（体力、ダメージ、死亡、リスポーン）、エンジンの Mover プラグイン、ビークル、ローディングスクリーンは個別のプラグインとして分離されています。

## サンプルプロジェクトの実行

Unreal Engine 5.9 以降、および Unreal Engine 向けの C++ ワークロードをインストールした Visual Studio が必要です。

1. リポジトリをクローンします。すべてのプラグインが含まれています。

   ```bash
   git clone https://github.com/munimaru62o/GameCoreFramework.git
   ```

2. `GCF_SampleProject.uproject` を右クリックし、**Generate Visual Studio project files** を選択します。
3. ソリューションを開き、**Development Editor** 構成でビルドしてエディタを起動します。
4. 開いたマップ `L_GCF_Showcase` をプレイします。

ご自身のプロジェクトで GCF を使用する方法については、[Getting Started](docs/ja/getting_started.md) を参照してください。[最新のリリース](https://github.com/munimaru62o/GameCoreFramework/releases/latest)では、プラグインだけをまとめた zip を配布しています。
`main` ブランチには、まだリリースされていない変更が含まれる場合があります。

## ドキュメント

| ドキュメント | 内容 |
| :--- | :--- |
| [Getting Started](docs/ja/getting_started.md) | ご自身のプロジェクトに GCF を追加する手順 |
| [Sample Project](docs/ja/sample.md) | 操作方法、マップ、ポーン、デバッグ表示について |
| [Add an Ability](docs/ja/guides/add_ability.md) | キー入力で発動するアビリティの追加 |
| [Add a Pawn](docs/ja/guides/add_pawn.md) | 独自の入力・カメラ・移動を持つポーンの追加 |
| [Add Health to a Pawn](docs/ja/guides/add_health.md) | 体力、ダメージ、死亡、リスポーンの追加 |
| [Bind Input in a Component](docs/ja/guides/bind_input.md) | C++ コンポーネントで処理する入力のバインド |
| [Architecture](docs/ja/architecture.md) | 設計、その理由、および適しているプロジェクト |
| [Changelog](CHANGELOG.md) | 各バージョンの変更点と旧バージョンの取得方法 |

設計の背景については、[Zenn の記事](https://zenn.dev/munimaru62o/articles/c6ed730c6e4c61)で解説しています。

## プロジェクトのステータス

GCF はベータ版です。バージョンが 1.0.0 未満の間は、マイナーリリースに破壊的変更（Breaking Changes）が含まれる可能性があります。

本リポジトリは学習および参考目的で公開されている個人プロジェクトです。機能追加やコア設計の変更を伴うプルリクエストは原則として受け付けていません。バグ報告は Issue にて歓迎します。
以下の[ライセンス](#ライセンス)の下で、コードやアイデアをご自身のプロジェクトで自由に使用できます。

## ライセンス

本リポジトリには、以下の2つのライセンスの下にあるマテリアルが含まれています。

- **munimaru62o によるオリジナル著作物**: [MIT License](LICENSE)
- **Epic Games から提供されたコードおよびコンテンツ、ならびにその改変物**: [Unreal Engine End User License Agreement (EULA)](LICENSE-UE-EULA.txt)。これらのマテリアルは、EULA の条件の下でのみ使用が許可されています。MIT ライセンスは適用されません。

どのファイルがどちらのライセンスに該当するかについては、[NOTICE.md](NOTICE.md) に記載されています。これは、本プラグインを含むプロジェクトを配布する場合にも適用されます。

GameCoreFramework uses Unreal® Engine. Unreal® is a trademark or registered trademark of Epic Games, Inc. in the United States of America and elsewhere.

Unreal® Engine, Copyright 1998 – 2026, Epic Games, Inc. All rights reserved.

## 謝辞

- モジュール設計の参考とした Epic Games の [Lyra Starter Game](https://dev.epicgames.com/documentation/en-us/unreal-engine/lyra-sample-game-in-unreal-engine)
- ベストプラクティスを共有してくださっている Unreal Engine コミュニティ
