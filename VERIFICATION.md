# CS2 reverse-engineering verification

Target: CS2 install at `C:\Program Files (x86)\Steam\steamapps\common\Counter-Strike Global Offensive\game\`.

## Verified against the live binaries

### Interface versions (raw-bytes grep of each `.dll`)

| Module | Interface | Status |
|---|---|---|
| `client.dll` | `Source2Client002` | verified, prefix `"Source2Client00"` in code |
| `client.dll` | `Source2ClientPrediction001` | present (not consumed) |
| `client.dll` | `Source2ClientConfig001` | present (not consumed) |
| `client.dll` | `Source2GameClients001` | present (not consumed) |
| `client.dll` | `Source2GameEntities001` | present (not consumed) |
| `client.dll` | `EmptyWorldService001` | present (not consumed) |
| `engine2.dll` | `Source2EngineToClient001` | verified |
| `engine2.dll` | `EngineServiceMgr001` | present (not consumed) |
| `engine2.dll` | `GameUIService_001` | present |
| `engine2.dll` | `INETSUPPORT_001` | present |
| `schemasystem.dll` | `SchemaSystem_001` | verified |
| `inputsystem.dll` | `InputSystemVersion001` | verified |
| `tier0.dll` | `VEngineCvar007` | verified |
| `materialsystem2.dll` | `MaterialUtils_001` | **FIXED** — previously `VMaterialSystem2_` (does not exist) |
| `vguimatsurface.dll` | — | **REMOVED** — DLL does not exist in CS2 |

### `CreateInterface` layout (decompiled from `schemasystem.dll` `0x180037560`)

```c
InterfaceReg {
    void* (*create)();     // +0x00 called indirectly: (*(code *)*puVar3)()
    const char* name;      // +0x08 strcmp target
    InterfaceReg* next;    // +0x10 list chain
};
```

Walk pattern confirmed. Head pointer stored in `.data` at a module-relative address; `CreateInterface`'s first instruction `4C 8B 0D ?? ?? ?? ??` (`mov r9, [rip+disp]`) exposes it — same 7-byte / disp-at-+3 shape I read for `48 8B 05 ?? ?? ?? ??`. Current `best_match` parser handles both because it only reads disp from offset +3 and does `+7 + disp` to get the global address.

### Static initializer (decompiled `0x180001070` in `schemasystem.dll`)

```c
reg.name   = "SchemaSystem_001";
reg.create = &LAB_18000d950;      // returns &DAT_180076710 (singleton)
reg.next   = *g_list_head;
*g_list_head = &reg;
```

The create function is the thinnest possible — `return &DAT_180076710`. The singleton is zero-initialized in the file; its vtable is written at runtime by the C++ constructor.

## NOT verified in this pass (ship-blockers on live CS2)

These need a one-shot runtime dump (attach to live `cs2.exe`, dump `*(void**)schema_singleton`, resolve names) before the cheat will actually land fields right:

- `CSchemaSystem::FindTypeScopeForModule` VMT index — code assumes **13**, needs confirmation.
- `CSchemaSystemTypeScope::FindDeclaredClass` VMT index — code assumes **2**, needs confirmation.
- `CSchemaClassBinding` field layout — code assumes `name@0x08`, `fields@0x28`, `parent@0x38`, `fieldCount@0x3C`. This structure has shifted between CS2 patches; last confirmed layout is from cs2-dumper around late 2026.
- `Source2Client::CreateMove` VMT index — code assumes **22**.
- `Source2Client::FrameStageNotify` VMT index — code assumes **37**.
- `IDXGISwapChain::Present` idx **8** / `ResizeBuffers` idx **13** — stable from DXGI, no CS2 drift risk.
- `CGameEntitySystem` chunk base `0x10`, slot base `0x40`, slot stride `0x70`, highest-index `0x1510` — cs2-dumper tracks these.
- Local-player signature scans in `sdk/interfaces.cpp` — all three signatures are unverified for the current build.
- `dwViewMatrix` signature scans in `sdk/view.cpp` — all three fallback signatures are unverified; the first non-zero resolve wins. ESP disabled if none match.
- `kBoneStride = 0x20` in `features/esp.cpp` — bone translation offset within each 32-byte slot is assumed to be `+0`. Current CS2 layout, cs2-dumper confirms, but re-check on patch.
- Skeleton bone-index chain in `features/esp.cpp` — indices are CS2 player skeleton approximations; re-dump via `inspect_instance` / schema if head/hands look wrong.
- Aim angle write path in `features/aim.cpp` — currently writes to `pawn->m_angEyeAngles` directly. That matches older Source 2 behavior but in modern CS2 the client sends view angles via `CMsgPlayerInput` built in `CSGO_InputHistory` / `CGameInputDispatch`. For the aim to actually land server-side, hook the usercmd angle build path and apply there (common patterns: `CCSGOInput::WriteUsercmd` or the `CBaseUserCmdPB` builder). Without that, the angle write may only affect local rendering.
- `FrameStageNotify` stage constant `kFrameRenderStart = 5` in `features/aim.cpp` — the enum ordinal may have shifted between Source 2 revisions; verify against `IClientEntityListener::FrameStageNotify` enum in a current reverse.
- `CGlowProperty` sub-field offsets in `features/visuals.cpp` (`kGlowType = 0x28`, `kGlowTeam = 0x2C`, `kGlowRangeMin = 0x34`, `kGlowColorOvr = 0x38`, `kGlowFlashing = 0x3C`, `kGlowIsGlowing = 0x49`) — from current cs2-dumper. They sit inside the `pawn.glow_property` sub-object the schema resolver returns. Re-dump on patch.
- CS2 window class in `features/misc.cpp` — `L"SDL_app"` is what current CS2 uses. If `FindWindowW(L"SDL_app", L"Counter-Strike 2")` returns null, autoaccept is a no-op. The click target is `(cx, cy=height * 0.55)` which hits the default Accept button position at 16:9. Non-16:9 or UI-scale changes need the button rect scanned, not hard-coded.
- `sdk/usercmd.cpp` singleton signatures — three fallbacks for the `CCSGOInput` global pointer. If none match, `init()` returns false and the ring log prints `CCSGOInput singleton=0x0`. Re-dump the signature from client.dll's `CCSGOInput::GetUserCmd` or `CCSGOInput::CreateMove` prologue.
- `sdk/usercmd.cpp` entry layout constants — `kInputHistoryOffsetInInput = 0x100`, `kInputEntryStride = 0x80`, `kInputHistoryCount = 32`, `kEntryTickOffset = 0x8`, `kEntryViewAnglesOffset = 0x18`, `kEntryButtonStateOffset = 0x40`. These mirror cs2-dumper's current `CCSGOInputHistoryEntryPB` layout. If bhop/trigger/autostrafe behave wrong (missed jumps, wild spray, strafing the wrong way), re-dump the entry struct first.
- Button bit values in `sdk/usercmd.hpp` — modern CS2 layout (`IN_ATTACK = bit 0`, `IN_JUMP = bit 1`, `IN_MOVELEFT = bit 8`, `IN_MOVERIGHT = bit 9`). Historical Source 1 cheats used different bits; re-verify against a current `IN_*` enum dump if a button fires the wrong action.
- `value_changed` write in `hooks/usercmd_commit.cpp` — we set the changed-bit alongside the value-bit so the server protocol sees a down-transition on the tick we inject. Some protocol revisions treat `value_changed` differently (edge vs level). If jumps register as "always jumping" or "never jumping", test with `value_changed` left alone and only `value` ORed.

## Hardening plan before UC drop

1. **Runtime VMT scan.** Add a helper in `mem/vmt.cpp` that scans a vtable range for a function whose first N bytes match a signature. Replace fixed indices with named signature lookups so a CS2 update only breaks the signatures, not silent OOB calls.
2. **Live offset dump.** On first inject, log every resolved VMT index and every netvar offset to the ring log so the user can diff against cs2-dumper after a patch.
3. **cs2-dumper pin.** README should pin a known-good cs2-dumper commit hash whose offsets.hpp matches our constants.
4. **Fail-loud.** `sdk/schema.cpp::query_field` returns `-1` for missing fields. Any `offs()` consumer that gets `-1` must short-circuit, not deref a bad pointer.

## Fixes landed this pass

- `sdk/interfaces.hpp` — removed `IMatSystemSurface` (no such interface in CS2).
- `sdk/interfaces.cpp` — removed `vguimatsurface.dll` lookup, renamed `VMaterialSystem2_` → `MaterialUtils_`, tightened `Source2Client` prefix to `Source2Client00` so we don't accidentally match `Source2ClientPrediction` or `Source2ClientConfig`.
