# Project Demiurge | Unreal Engine source snapshot

[Play Project Demiurge](https://pixelpurgatory.net/play/) · [Pixel Purgatory](https://pixelpurgatory.net/)

Project Demiurge is a real-time isometric action RPG in development by Pixel Purgatory. This repository provides an inspectable snapshot of the game-authored Unreal Engine 5.9 runtime C++ source, including combat simulation, input, animations and motion handling, boss logic, user interface, effects, sound playback, tests and runtime configuration.

## Scope

This is a **source-visible, all-rights-reserved snapshot**, not an open-source release or a complete buildable project. The published game is playable at the link above. The Unreal Engine itself, editor tools, binaries, models, textures, sound recordings, video references, compiled animation assets, generated animation pose and grip tables, commercial and third-party game assets, private project data, credentials, and development history are intentionally excluded.

The code references assets and project data that are not shared here, as well as Unreal Engine and the separately licensed OUUTags plugin. As a result, this snapshot is not a standalone playable build. The original project, including private content, remains separate. No engine source or editor tool implementation is distributed here.

## Technical orientation

- `Source/DECombatLab/Simulation`: combat, contact, opposition, player and encounter state.
- `Source/DECombatLab/Motion`: movement, animation, contact tracking, hand and foot placement.
- `Source/DECombatLab/Practice`: encounter orchestration, feedback, abilities and HUD.
- `Source/DECombatLab/Studio` and `Ground`: environment and visual presentation.
- `Source/DECombatLab/Tests`: runtime validation.
- `Config`: selected runtime settings.

## Rights and dependencies

Copyright (c) 2026 Pixel Purgatory. All rights reserved. The original source is made visible for review and inspection only. No additional license to reproduce, modify, redistribute or commercialize the original code, game assets, or branding is granted; GitHub's applicable terms and rights required by law remain in force.

Unreal Engine is provided separately by Epic Games and is governed by the [Unreal Engine EULA](https://www.unrealengine.com/eula/unreal). OUUTags is separately provided by [Jonas Reich and contributors](https://github.com/JonasReich/OUUTags) under its MIT license. Neither dependency is bundled in this snapshot.

This repository contains no paid or proprietary third-party assets.
