# RoN_ModAmmoNameFix

English | [简体中文](README.zh-CN.md)

A small UE4SS C++ mod for **Ready or Not** that restores missing ammunition
names for modded weapons.

Some weapon mods bring their own `AmmoDataTable` (for example
`AmmoDataTableMODGUN`) with new ammo rows. The game's loadout and equipment UI still
looks names up in the base `AmmoDataTable`, so rows that exist only in the mod's
own table can show up with an empty name. This mod copies the missing
`AmmoTypeData` rows into the active base table at runtime, so the game's own UI
can resolve and display them.

Repository: <https://github.com/nuolkegui/RoN_ModAmmoNameFix>

## Behaviour

| Situation | Result |
|---|---|
| A modded ammo row is missing from the base `AmmoDataTable` | The row is copied into the base table; its name appears in the loadout and detailed ammo UI |
| The row already exists in the base table | Left unchanged |
| Two mods define the same row name | The first source table encountered wins |
| The source table is changed later | The injected copy is refreshed from its source table |
| A row's source table is unloaded | The already-injected copy stays in the base table |
| The base table is reset/emptied | Missing injected rows are added again |
| No modded ammo tables are loaded | No-op |

The mod never writes to disk and does not change any `.pak` files.

## How it works

Every ~5 seconds the mod:

1. Finds the active base `DataTable` named `AmmoDataTable`.
2. Enumerates all loaded `DataTable` objects whose row struct is `AmmoTypeData`.
3. For every row name missing from the base table, allocates a copy of the row
   data and adds it to the base table's row map.
4. Keeps injected rows in sync with their source table.

Rows are copied with `FMemory::Malloc` and `TMap::Add`; only the running game
process is modified. The row size is computed from the base table's row struct.
Injected rows are owned by the base table's row map; the engine frees them when
the table is emptied or destroyed. The mod does not free them itself.

Because the mod runs after all mods and paks are loaded, it also works when
another mod replaces the base `AmmoDataTable` (for example a ballistics overhaul).

## Why a runtime mod instead of a pak?

A `.pak` only ships static assets; it cannot run code. Fixing this generically
requires reading the ammunition tables of every installed mod at runtime and
inserting missing rows into whichever base table is currently loaded (which other
mods may replace). That is why this project is a UE4SS C++ mod rather than a pak.

## Requirements

- Ready or Not (UE 5.3)
- [UE4SS v4.0.0](https://github.com/UE4SS-RE/RE-UE4SS/releases/download/v4.0.0/UE4SS_v4.0.0.zip)
- Windows

The mod has no dependency on any specific weapon or ammo mod.

## Installation (players)

Copy the `RoN_ModAmmoNameFix` folder into:

```
...\Ready Or Not\ReadyOrNot\Binaries\Win64\ue4ss\Mods\RoN_ModAmmoNameFix\
```

The folder must contain:

```
RoN_ModAmmoNameFix/
  enabled.txt
  dlls/main.dll
```

Launch the game. New ammunition names should appear within a few seconds after
the modded weapon's table is loaded.

A log is written to:

```
...\ReadyOrNot\Binaries\Win64\ModAmmoNameFix.log
```

It records the base table and every injected row.

## Uninstallation

Delete the `RoN_ModAmmoNameFix` folder from `ue4ss\Mods\`. No files in the game
directory are changed.

## Notes and limitations

- The base table must be named `AmmoDataTable` and use the `AmmoTypeData` row
  struct.
- The row map offset used by this build is valid for the current UE 5.3 Ready or
  Not build. A future game update may require updating it.
- The mod only fixes names that are resolved through the ammo data table. UI
  labels that are not backed by that lookup are not changed.
- Rows that already exist in the base table are never overwritten.
- Intended for single-player / private use.

## Building from source

### Prerequisites

- Visual Studio 2022 Build Tools with the C++ workload, or VS 2022
- Windows 11 SDK (10.0.26100)
- UE4SS **v4.0.0** source checkout, with its `deps/first/Unreal` submodule
  (`UEPseudo`) checked out. That submodule is access-restricted by Epic; you need
  a GitHub account linked to an Epic Games account to clone it.
- Third-party headers used by UE4SS headers:
  - `imgui` v1.92.1
  - `ImGuiColorTextEdit` v1.2.0
  - `IconFontCppHeaders`
  - `fmt` 11.2.0
  - `zydis` v4.1.1 + `zycore` 1.5.2
  - `PolyHook_2_0` (UE4SS-pinned commit)

### 1. Generate `UE4SS.lib`

The mod links against the game's installed `UE4SS.dll`. Generate an import library:

```
dumpbin /exports UE4SS.dll > exports.txt
python tools\make_import_lib.py exports.txt UE4SS.def
lib /def:UE4SS.def /out:UE4SS.lib /machine:x64
```

(`dumpbin` and `lib` come with VS Build Tools.)

### 2. Compile

Edit the paths at the top of `build.ps1`, then run:

```
powershell -ExecutionPolicy Bypass -File build.ps1
```

The script calls `vcvars64.bat` and compiles `src/dllmain.cpp` plus the `fmt`
source file `src/format.cc` from the third-party checkout into `main.dll` with
`/std:c++20 /MD /O2`. The `fmt` source is needed because some UE4SS headers
reference `fmt` symbols.

### 3. Package

```
RoN_ModAmmoNameFix/
  enabled.txt        (empty file)
  dlls/main.dll
```

## Links

- Source code: <https://github.com/nuolkegui/RoN_ModAmmoNameFix>
- Issues / feedback: <https://github.com/nuolkegui/RoN_ModAmmoNameFix/issues>
- Author: <https://github.com/nuolkegui>

## Legal

- This repository contains only original source code.
- It does not include UE4SS, UEPseudo, game assets, or any third-party mod content.
- Ready or Not and Unreal Engine are trademarks of their respective owners.
  This project is not affiliated with or endorsed by them.

## AI assistance

Parts of this project were developed with AI assistance under human direction. The maintainer reviewed and tested the final result and made all final decisions about what to include.

## License

MIT — see [LICENSE](LICENSE).
