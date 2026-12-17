# cs2tools.lol

Free and open-source internal cheat for Counter-Strike 2.

Site: <https://mixutin.github.io/cs2tools>

[![ci](https://github.com/mixutin/cs2tools/actions/workflows/ci.yml/badge.svg)](https://github.com/mixutin/cs2tools/actions/workflows/ci.yml)
[![license: GPL-3.0](https://img.shields.io/badge/license-GPL--3.0-blue)](LICENSE)
[![platform: Windows x64](https://img.shields.io/badge/platform-Windows%20x64-lightgrey)]()

- Default ImGui UI — nothing custom, Insert toggles the menu, END unloads.
- Manual-mapped DLL, no file dropped by the loader, no `LoadLibrary`.
- No login, no key system, no HWID. Run the loader, play.
- Single self-contained CMake build. One dependency: `ocornut/imgui` fetched at configure time.

## Features

| Area | Options |
|---|---|
| Aim | enable, visible-only, FOV, smooth, bone (head/neck/chest/pelvis), key bind, RCS (x/y scale) |
| ESP | box, name, HP bar, HP value, skeleton, snapline, team filter, max distance |
| Trigger | enable, key bind, delay |
| Visuals | chams, glow *(wire-up WIP)* |
| Misc | bhop, autostrafe, auto accept, END-key unload |
| Backtrack | 16-slot ring per player, pushed every FRAME_RENDER_START |

See [VERIFICATION.md](VERIFICATION.md) for the current list of offsets / VMT indices that need re-verification on each CS2 patch.

## Build

Windows 10/11 x64. Visual Studio 2022 with the "Desktop development with C++" workload.

```powershell
git clone https://github.com/mixutin/cs2tools.git
cd cs2tools
cmake -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --parallel
```

First configure downloads ImGui v1.91.4 via CMake `FetchContent`. Outputs:

- `build\core\Release\cs2tools.dll`
- `build\loader\Release\cs2tools_loader.exe`

Copy both into the same folder before running.

## Run

Start CS2, then:

```powershell
.\cs2tools_loader.exe
```

or pass an explicit payload path:

```powershell
.\cs2tools_loader.exe .\cs2tools.dll
```

In-game keys:

| Key | Action |
|---|---|
| Insert | toggle menu |
| END | unload the DLL |

The aim key bind defaults to `VK_XBUTTON2` (mouse 5). Set it to `0` in the Aim tab to make it always-on, or any other VK code.

## Project layout

```
loader/     manual-map loader exe (relocations, imports, TLS enum, shellcode entry shim)
core/       payload DLL entry, ring logger, unload
mem/        module lookup, IDA-style pattern scan, VMT swap table
sdk/        CreateInterface walker, CSchemaSystem resolver, offset cache, entity wrappers, view matrix + W2S
hooks/      hook manager, IDXGISwapChain Present/ResizeBuffers VMT, WndProc swap, Source2Client CreateMove + FrameStageNotify
ui/         default-ImGui menu + flat Config
features/   ESP, aim solver with backtrack
```

## Phase status

- [x] Phase 1 — Manual mapping, TLS enum, PE header wipe, section protect, shellcode entry shim.
- [x] Phase 2 — `CreateInterface` walker, `CSchemaSystem` resolver, offset cache, `CGameEntitySystem` chunk walk, local-player resolver.
- [x] Phase 3 — Hook manager: DX11 Present + ResizeBuffers, WndProc, Source2Client CreateMove + FrameStageNotify, ordered teardown.
- [x] Phase 3.5 — REA verification pass on `schemasystem.dll`. Interface strings confirmed, three bugs fixed. See [VERIFICATION.md](VERIFICATION.md).
- [x] Phase 4 — Default ImGui 1.91.4 via `FetchContent`, DX11 + Win32 backends, 5 tabs bound to `ui::Config`, Insert toggle, input swallowed while menu open.
- [x] Phase 5 — `dwViewMatrix` via fallback sig scans, row-major W2S, ESP (box / name / HP bar / HP text / skeleton / snapline), FOV circle.
- [x] Phase 6 — Aim solver: closest-to-crosshair pick, FOV filter, bone select, RCS from `aim_punch × 2 × scale`, lerp smooth by `1/smooth`, 16-slot backtrack ring per player.
- [x] Phase 7 — `features/visuals`: direct writes into `CGlowProperty` on enemy pawns (type / team / color override / m_bGlowing) every `FRAME_RENDER_START`. `features/misc`: bhop (sets `state().want_jump` when SPACE held + on_ground), autostrafe (yaw-delta based strafe side), autoaccept (clicks the Accept button in the CS2 window via `PostMessage` with a 2.5s cooldown). `features/trigger`: 1° FOV head-bone crosshair check with delay-ms gate.
- [x] Phase 8 — `sdk/usercmd` resolves the `CCSGOInput` singleton via three fallback signatures, walks the 32-entry input-history ring, picks the entry with the highest tick, exposes `buttons()` (`CInButtonState*`) and `view_angles()` (`QAngle*`). `hooks/usercmd_commit` reads `features::misc::state()` + `features::trigger::state()` on every `CreateMove` and ORs `IN_JUMP` / `IN_ATTACK` / `IN_MOVELEFT` / `IN_MOVERIGHT` into the live entry, with matching `value_changed` bits so the server sees a delta. `features/aim` additionally mirrors its solved angles into the usercmd view-angle slot alongside `pawn->m_angEyeAngles`. If any signature misses, each affected feature silently no-ops — glow and ESP still render.
- [ ] Phase 9 — Release packaging: tagged release, UC forum thread.

## License

GPL-3.0-only. See [LICENSE](LICENSE).

If you fork, redistribute, or reuse any part of this code, your work must also be GPL-3.0. That means source-available, same license. This is deliberate, so nobody can take this code and resell it behind a key system.

## Disclaimer

This project is for educational purposes and game-mechanics research.

Using this cheat against Valve services violates the CS2 Subscriber Agreement and will almost certainly get your account VAC-banned. There is no anti-detection and no plan to add any — that is the trade for being free, open, and auditable.

Do not file issues asking for undetected status. Do file issues when the signatures or offsets break on a patch, so the repo can keep up.

## Credits

- ImGui by Omar Cornut — [github.com/ocornut/imgui](https://github.com/ocornut/imgui)
- Inspiration from [Osiris](https://github.com/danielkrupinski/Osiris) and [cs2-dumper](https://github.com/a2x/cs2-dumper) for offset conventions.

Discord: <https://discord.gg/ojailbreaks>
