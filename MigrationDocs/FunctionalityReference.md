# Unity gameplay reference and regression ledger

Unity 6.0.23f1 is authoritative for current behavior. The source project is `Desert Lantern Unity/` in the preserved checkpoint. This document is a porting map, not a claim that these features have been recreated in UE.

## Existing system map

| Area | Unity source of truth | Migration notes |
| --- | --- | --- |
| Business/property IDs and save compatibility | `Assets/Scripts/PropertyIdentity.cs`, `CountyPortfolio*.cs` | Preserve numeric property IDs and current stable business IDs; do not renumber during relocation. |
| Physical business registry, entrances, parking, district and road routes | `RegionalWorldLocations.cs`, `CityBusinessLayout.cs`, `ForestRegion.cs` | Export world coordinates from the source registry; map and waypoint data must share these values. |
| Procedural motel/hotel/city geometry and shared assets | `MotelWorld*.cs`, `EvergreenLayout.cs`, `RiversideHotelLayout.cs`, `UpscaleHotelLayout.cs`, `CityBusinessLayout.cs` | Reuse meshes and placement metadata. Runtime-generated geometry must be captured or intentionally reconstructed, not missed by a static scene export. |
| Motel operations / reservation domain | `MotelService*.cs` | Port domain state before the front desk UI. Preserve time/event semantics, deposits, checkout ledgers, rooms, tasks and stock. |
| Multi-property portfolio / background simulation | `CountyPortfolio*.cs`, `PropertyIdentity.cs` | Data-driven business modules and independent per-business records; no hardcoded hotel-only slots. |
| Player movement, camera, vehicle interaction | `MotelWalker.cs`, `PropertyView.Camera.cs`, `PropertyView.Driving.cs`, `PlayerCar.cs`, `VehicleRecord.cs` | Preserve walking/run behavior, camera controls and vehicle positions; compare against the last Unity captures/build. |
| NPC movement and task presentation | `MotelWorld`, `MotelService.OperationsQueue.cs`, `PropertyView.StaffPresentation.cs` | Simulate near agents physically; use lightweight offscreen business simulation. |
| Crime/security/police | `RegionalCrimeSystem.cs`, `MotelService.Crime.cs`, `PropertyView.Crime.cs` | Keep incident GUID/identity, one-time decisions, response state, delayed physical dispatch and final ledger consequences. |
| Tutorial and time progression | `MotelService.FirstDay.cs`, `PropertyView.FirstDay.cs`, `PropertyView.Navigation.cs` | Event-driven objectives; two guests, bellhop before arrivals, tutorial financial guardrails, and no progression blocked by clock. |
| UI, settings and front desk | `PropertyView.Desktop.cs`, `PropertyView.Computer.cs`, `PropertyView.Reservations.cs`, `PropertyView.Settings.cs`, `PropertyView.MotelHud.cs` | Rebuild in UMG around simplified front desk, accessible settings and matching charcoal/forest-green style. |
| Multiplayer/session state | `LanSession.cs`, `LanWorldState.cs`, `NETWORKING.md` | Current Unreal scope is single-player/native desktop. Preserve stable business data, but explicitly decide later whether LAN co-op is in the UE product scope. |

## Stable property IDs

Current Unity values are part of the save format: Roadside Motel `101`, Budget Hotel `205`, Business Hotel `310`, Boutique Hotel `420`, Luxury Hotel `550`. Keep these identities or define a versioned one-time migration that maps them explicitly. Current regional world also defines Rural Outskirts, Suburban District, Main Street District, City Center, Commercial Park, Lakeside District, Real Estate District, and Shopping District.

## Known issues and required regression checks

These items were reported in the current Unity workstream. The current local Unity WebGL build compiled, but the following still require direct runtime/visual checks in the source build and again in UE:

- Player movement must stay at zero without input after spawn/load, workstation use, menus, vehicle exit, or loss/regain of application focus.
- Running-specific lateral drift and camera sway were addressed in the latest Unity source; verify against the known-good walking state and retain the front/rear/side recordings.
- Tutorial objective progression must be event-driven; activate each requested guest/service event with its objective, support two independent reservations, and preserve the no-fail purchase/finance protections.
- Computer Escape must exit the workstation once without opening the pause menu; front-desk information must be consolidated while preserving the reservation database.
- Bellhop and housekeeper assignments must represent physical tasks near the player and background task completion away from the player.
- County Police must dispatch and drive to the actual incident; an incident decision must apply exactly once and persist.
- Flashlight should work on foot and stow in incompatible states; nighttime visibility should remain usable.
- Existing Unity browser output compiled successfully, but a browser gameplay verification was not completed in this migration checkpoint.

## Save data

Unity stores the portfolio under PlayerPrefs keys `county.portfolio.v2` (and legacy `county.portfolio.v1`); property operational state is embedded in that record. Vehicle and crime records are part of the portfolio schema. The active Linux PlayerPrefs file is included in the external backup. Production Windows PlayerPrefs and browser local-storage data are environment-specific and must be exported on those devices before replacing builds.
