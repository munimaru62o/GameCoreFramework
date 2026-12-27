# GameCoreFramework (GCF)

![Unreal Engine](https://img.shields.io/badge/Unreal_Engine-5.9+-white.svg?logo=unrealengine&logoColor=white&color=0E1128)
![Version](https://img.shields.io/badge/Version-0.11.0_Beta-blue.svg)
![License](https://img.shields.io/badge/License-MIT_%2B_UE_EULA-green.svg)

English | [日本語](README_ja.md)

GameCoreFramework is a C++ gameplay framework for Unreal Engine 5, provided as plugins.
It handles the parts that many games share: possession, input, abilities, movement, cameras and the order in which they are initialized, in single-player and multiplayer games.
Genre-specific features, such as weapons, are not included.

It is based on the design of Lyra Starter Game and on parts of its code, without the elements that are specific to a shooter.

## Demo

https://github.com/user-attachments/assets/76183742-7c5f-4241-a3cd-a558fdf1612a

The player takes control of characters, a sphere and a car. Input, abilities, camera and movement change with each pawn.
For the controls, and for a second video with network lag, see [Sample Project](docs/en/sample.md).

## Features

- **Possession**: Players can switch between pawns that use different movement systems. The input and abilities of the old pawn are removed, and those of the new pawn are added.
- **Abilities**: The `PlayerState` and the pawn each have an ability system component. Input is sent to one of them based on its gameplay tag.
- **Input**: Actions are bound when the pawn, its data and the controller are all ready, in whatever order they become ready.
- **Movement**: Controllers pass the input to pawns through an interface, so the same controller works with characters, vehicles and your own pawns.
- **Experiences**: The default pawn, input, abilities and components of a map are defined in assets, as in Lyra.
- **Optional plugins**: Combat (health, damage, death and respawn), the engine's Mover plugin, vehicles and loading screens are separate plugins.

## Run the Sample Project

You need Unreal Engine 5.9 or later, and Visual Studio with the C++ workloads for Unreal Engine.

1. Clone the repository. All plugins are included.

   ```bash
   git clone https://github.com/munimaru62o/GameCoreFramework.git
   ```

2. Right-click `GCF_SampleProject.uproject` and select **Generate Visual Studio project files**.
3. Open the solution, build the **Development Editor** configuration, and start the editor.
4. Play the map that opens, `L_GCF_Showcase`.

To use GCF in your own project, see [Getting Started](docs/en/getting_started.md). The [latest release](https://github.com/munimaru62o/GameCoreFramework/releases/latest) has a zip with only the plugins.
The `main` branch can contain changes that are not released yet.

## Documentation

| Document | Content |
| :--- | :--- |
| [Getting Started](docs/en/getting_started.md) | Add GCF to your own project |
| [Sample Project](docs/en/sample.md) | Controls, maps, pawns and the debug display |
| [Add an Ability](docs/en/guides/add_ability.md) | An ability that is activated with a key |
| [Add a Pawn](docs/en/guides/add_pawn.md) | A pawn with its own input, camera and movement |
| [Add Health to a Pawn](docs/en/guides/add_health.md) | Health, damage, death and respawning |
| [Bind Input in a Component](docs/en/guides/bind_input.md) | Input that a C++ component handles |
| [Architecture](docs/en/architecture.md) | The design, its reasons, and the projects it suits |
| [Changelog](CHANGELOG.md) | Changes in each version, and how to get older versions |

The background of the design is described in [an article on Zenn](https://zenn.dev/munimaru62o/articles/c6ed730c6e4c61?locale=en) (originally in Japanese).

## Project Status

GCF is in beta. While the version is below 1.0.0, minor releases may contain breaking changes.

This is a personal project, published for learning and reference. Pull requests that add features or change the core design are generally not accepted. Bug reports are welcome as issues.
You are free to use the code and ideas in your own projects under the [licenses](#license) below.

## License

This repository contains material under two licenses:

- **Original work by munimaru62o**: [MIT License](LICENSE)
- **Code and content provided by Epic Games, and modifications of it**: [Unreal Engine End User License Agreement (EULA)](LICENSE-UE-EULA.txt). You are only licensed to use this material under the terms of the EULA. The MIT License does not apply to it.

[NOTICE.md](NOTICE.md) lists which files are under which license. This also applies when you distribute a project that contains the plugins.

GameCoreFramework uses Unreal® Engine. Unreal® is a trademark or registered trademark of Epic Games, Inc. in the United States of America and elsewhere.

Unreal® Engine, Copyright 1998 – 2026, Epic Games, Inc. All rights reserved.

## Acknowledgments

- [Lyra Starter Game](https://dev.epicgames.com/documentation/en-us/unreal-engine/lyra-sample-game-in-unreal-engine) by Epic Games, for its modular design
- The Unreal Engine community, for sharing best practices
