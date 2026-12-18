# Evergreen Ventures — diner development preview

Windows x64 Unreal Engine build, version 0.3.1 (18 December 2026).

Run `Download-EvergreenVentures.cmd` to download both archive parts, verify their SHA-256 checksums, extract the complete game and create a desktop shortcut. If downloading manually, place both parts beside the command file. The standalone `EvergreenVentures.exe` is the Unreal bootstrap launcher and requires the extracted Engine and game data folders.

Implemented: two introductory guest check-ins and check-outs before Claire's phone call; Sophie's decision; Walter's envelope; diner waypoint; physical diner entrance and furnished back rooms; Evelyn's introduction, envelope reaction and optional topics; Claire's Daniel Ward request and response choices; Room 107 records progression. Required story NPCs remain available. Existing campaigns migrate without resetting funds or motel operations.

MetaHuman repair: restored Evelyn's selected pixie hairstyle and Claire's selected straight bob, preserved matching face bindings after asynchronous asset compilation, and selected hair cards only where geometry exists. All six assembled cast assets pass reference validation. Evelyn's repaired hair placement was inspected during actual diner gameplay.

Verified: editor and Windows builds succeed; diner entrance, Evelyn's introduction, Claire's request, objective updates and disk save/load pass gameplay automation; the motel-to-diner drive passes at low and high speeds. The Windows executable starts, and the existing campaign save was preserved byte-for-byte.

The complete Sophie-to-diner-to-motel journey, back-room traversal and return driving are still under verification. This preview does not establish that the entire environmental milestone is complete. Chapters four/five and the expanded personal-life systems remain a design roadmap.

Campaign saves use `%LOCALAPPDATA%\EvergreenVentures\Saved\SaveGames` when launched through setup's desktop shortcut. The download does not contain personal saves or logs.
