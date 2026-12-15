# Arma-Reforger-Mods

## Attack on Chevron of Everon

Oil has been discovered on Everon. US and Soviet forces advance from opposite coasts toward the refinery, while Chevron of Everon (COE) holds the inland routes. Teams capture bases, move supplies and oil, and build the services that keep their advance going.

[Player guide](docs/PLAYER_GUIDE.md) · [Map and compass](docs/MAP_AND_COMPASS.md) · [1.4.1 release notes](frontline-1.4.1-change-note.txt) · [Changelog](CHANGELOG.md)

**Source snapshot · 1.4.1-server-test**

The scenario defines 12 strategic bases and 128 player slots split between US (58), USSR (58) and COE (12). COE uses the FIA identifier internally. These are configured limits. The snapshot does not establish multiplayer performance at capacity.

![Scenario thumbnail](ComHub_Frontline/thumbnail.png)

## Community Hub projects

Open the projects in dependency order with the base Arma Reforger project available in Workbench. Keep the original project IDs. Frontline is the development name of Attack on Chevron of Everon.

| Order | Project | Addon ID | Contents |
| --- | --- | --- | --- |
| 1 | [Community Hub – Core](ComHub_Core/) | `B804EDF09AAE4DA6` | Shared faction and build identifiers, structured logs, player profiles and organization interfaces |
| 2 | [Community Hub – Performance](ComHub_Performance/) | `AAE41D8E08DF6FFD` | Server FPS sampling, rolling averages and health logs. Depends on Core. |
| 3 | [Attack on Chevron of Everon](ComHub_Frontline/) | `F89FB9DC72B83EBB` | Scenario, world layer, capture logic, AI, logistics, faction prefabs, tactical compass and map markers. Depends on both projects above. |

Open each folder's matching `.gproj` file. The [scenario header](ComHub_Frontline/Missions/CH_Frontline_Test.conf) points to the [Everon world](ComHub_Frontline/Worlds/CommunityHub/CH_Frontline_Test.ent). The original scenario resource ID is `{FA6B810BBCBBD8F3}Missions/CH_Frontline_Test.conf`.

## Source checks

Run the following in PowerShell 7 from the repository root.

```powershell
./tools/validate-source.ps1
```

The validator checks the three projects, mission definitions, script structure and [gameplay configuration](config/). It skips the server name and slot checks when the private deployment file is absent. The [v1 schemas](schemas/) are historical reference files. Consult the source for current profile fields.

The September 2026 test build changed how service objects follow base ownership. The outstanding multiplayer test is to capture a COE base, use its supply cache, then recapture it and verify access changes again while stored supplies remain intact. Previously requested vehicles should retain their owner.

This repository contains editable Community Hub sources. The base game, third-party Workshop downloads, generated packages, player records and private server settings are excluded.
