# License Notices

This repository contains two kinds of material, each under its own license:

| Material | License |
| :--- | :--- |
| Original work by munimaru62o | [MIT License](LICENSE) |
| Code and content provided by Epic Games, and modifications of it ("Epic material") | [Unreal Engine End User License Agreement](LICENSE-UE-EULA.txt) |

**You are only licensed to use the Epic material as Licensed Technology under the terms of the Unreal Engine End User License Agreement (EULA).** The MIT License does not apply to it. A copy of the EULA is included in [LICENSE-UE-EULA.txt](LICENSE-UE-EULA.txt); the official version is published at <https://www.unrealengine.com/eula/unrealengine>. This repository adds no restrictions of its own to either license.

## 1. Source Code (`Plugins/` and `Source/`)

The header at the top of each source file (`.h`, `.cpp`, `.cs`) determines its license.

**MIT License**: files that carry only this header:

```cpp
// Copyright (c) 2026 munimaru62o. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.
```

**Unreal Engine EULA**: every file whose header names Epic Games. This includes modified files that also carry a "Portions Copyright" line:

```cpp
// Copyright Epic Games, Inc. All Rights Reserved.
// Portions Copyright (c) 2026 munimaru62o. All rights reserved.
```

| Location | License |
| :--- | :--- |
| `Plugins/GameCoreFramework`, `GCFCombat`, `GCFVehicles` | Both; check the header of each file |
| `Plugins/GCFInteraction`, `GCFLoadingScreen`, `GCFMover` | MIT License |
| `Plugins/CommonGame`, `CommonLoadingScreen`, `CommonStartupLoadingScreen`, `CommonUser`, `GameplayMessageRouter`, `ModularGameplayActors`, `UIExtension` | Unreal Engine EULA (plugins from Lyra Starter Game, including their non-code files) |
| `Source` | Both; check the header of each file |

## 2. Assets (`Content/`)

| Location | License |
| :--- | :--- |
| `Content/Assets`, except `Content/Assets/Material` | Unreal Engine EULA (characters, animations, vehicles, particles and textures from the Unreal Engine templates, Starter Content and sample plugins, some of them modified) |
| `Content/Blueprints/Actor/SportsCar` | Unreal Engine EULA (from the Unreal Engine vehicle template, modified) |
| Everything else in `Content` | MIT License, for the original work in it. Any part that comes from Epic Games remains under the Unreal Engine EULA |

## 3. Documentation and Configuration

The documentation (`README*.md`, `Document/`) and the project configuration are original work under the MIT License, except for any excerpts of Epic material they contain.

## 4. Attribution

GameCoreFramework uses Unreal® Engine. Unreal® is a trademark or registered trademark of Epic Games, Inc. in the United States of America and elsewhere.

Unreal® Engine, Copyright 1998 – 2026, Epic Games, Inc. All rights reserved.

GameCoreFramework is an independent project. It is not affiliated with, sponsored by, or endorsed by Epic Games, Inc.
