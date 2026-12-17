# Contributing

## Build

Windows 10/11 x64, Visual Studio 2022 with the C++ Desktop workload. CMake 3.26+ (ships with VS 2022).

```powershell
cmake -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --parallel
```

First configure downloads [`ocornut/imgui`](https://github.com/ocornut/imgui) at tag `v1.91.4` via `FetchContent`. No other dependencies.

## PRs

- Keep commits atomic and scoped. Follow the phase layout in [README.md](README.md).
- No trailing whitespace. 4-space indent in C++, 2-space in CMake/YAML.
- No comments in shipped code unless they document a non-obvious why (hidden invariant, workaround for a specific bug, hardware/network constraint).
- Any new offset, signature, or VMT index goes in [VERIFICATION.md](VERIFICATION.md) with a one-line justification and the CS2 patch it was verified against.
- `/W4 /permissive- /GR- /EHs-c-` must stay clean.

## Testing

Attach with CS2 running in the main menu first, read the ring log via a diagnostic overlay, and only enter a bot match once every offset line in the log resolves to a non-zero value.

## Issue hygiene

Patch day: expect every signature scan to break. Open one issue titled `patch YYYY-MM-DD` and link the specific `VERIFICATION.md` lines that need a re-dump.
