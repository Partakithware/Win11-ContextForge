<div align="center">

# 🔨 ContextForge

**Take control of your Windows right-click menu.**
Hide the clutter, reorder what stays, and forge your own entries, all from one fast, native app.

[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg?style=for-the-badge)](LICENSE)
[![Platform](https://img.shields.io/badge/Platform-Windows%2010%20%7C%2011-0078D4?style=for-the-badge&logo=windows&logoColor=white)](#requirements)
[![C++20](https://img.shields.io/badge/C%2B%2B-20-00599C?style=for-the-badge&logo=cplusplus&logoColor=white)](#building-from-source)
[![DirectX 11](https://img.shields.io/badge/Renderer-DirectX%2011-107C10?style=for-the-badge&logo=xbox&logoColor=white)](#built-with)
[![Dear ImGui](https://img.shields.io/badge/UI-Dear%20ImGui-3584E4?style=for-the-badge)](https://github.com/ocornut/imgui)
[![Version](https://img.shields.io/badge/version-0.1.0-blue?style=for-the-badge)](#)
[![PRs Welcome](https://img.shields.io/badge/PRs-welcome-brightgreen?style=for-the-badge)](#contributing)

<!-- Optional: swap in live badges once the repo is public (replace YOUR_USERNAME) -->

[![Release](https://img.shields.io/github/v/release/Partakithware/Win11-ContextForge?style=for-the-badge)](https://github.com/Partakithware/Win11-ContextForge/releases)
[![Downloads](https://img.shields.io/github/downloads/Partakithware/Win11-ContextForge/total?style=for-the-badge)](https://github.com/Partakithware/Win11-ContextForge/releases)
[![Stars](https://img.shields.io/github/stars/Partakithware/Win11-ContextForge?style=for-the-badge)](https://github.com/Partakithware/Win11-ContextForge/stargazers)


</div>

---

> ## ⚠️ WARNING: READ BEFORE USE
>
> **ContextForge reads and modifies the Windows Registry and restarts Windows Explorer.**
> Incorrect registry changes can cause loss of data, broken menus, application malfunctions,
> or an unstable or unbootable system.
>
> **Use of this software is entirely at your own risk and is your sole responsibility.**
> The author(s) and contributors provide this software **"AS IS"**, without warranty of any
> kind, and **accept no liability whatsoever for any damages, losses, or harm of any kind,
> whether bodily, material, financial, data-related, or otherwise**, arising from the use,
> misuse, or inability to use this software, even if advised of the possibility of such damage.
>
> **Back up your registry and create a System Restore point before making changes.**
> By downloading, building, or running ContextForge, you acknowledge that you have read this
> warning and accept full responsibility for the consequences. If you do not agree, do not
> use this software.
>
> *This notice supplements, and does not replace, the [MIT License](LICENSE).*

---

## Table of Contents

- [What is ContextForge?](#what-is-contextforge)
- [Features](#features)
- [Requirements](#requirements)
- [Installation](#installation)
- [Quick Start](#quick-start)
- [Staying Safe](#staying-safe)
- [Building from Source](#building-from-source)
- [How It Works](#how-it-works)
- [Known Limitations](#known-limitations)
- [Built With](#built-with)
- [Contributing](#contributing)
- [License](#license)

---

## What is ContextForge?

Over the years, the Explorer right-click menu fills up with entries from every app you've
ever installed. ContextForge gives you a clean, dark-themed control panel to **see exactly
what's in your context menu, turn things off, rearrange them, and add your own actions**,
without hand-editing the registry in `regedit`.

It's a single native executable. No installer, no runtime, no background service.


<p align="center"><img src="/Screenshot 2026-12-08 193628.png" alt="ContextForge screenshot" width="800"></p>


## Features

### 🎨 Menu style
- **Classic menu toggle**: switch between the Windows 11 menu and the full Windows 10-style
  right-click menu (per user, fully reversible).
- **Hide built-in Windows 11 entries** with a checkbox: *Share, Give access to, Restore
  previous versions, Cast to Device, Pin to Start, Include in library, Send to*.
- **One-click Restart Explorer** to apply changes immediately.

### 🔎 Browse and edit existing entries
- Scan entries across **all files, all file system objects, folders, folder background,
  drives, and the desktop background**, plus any **specific file type** you add (e.g. `.txt`).
- See both **menu entries** and **shell extensions**, labelled as *System*, *User*, or *Mine*.
- **Search and filter** by name, key, or CLSID.
- **Enable / disable** entries without deleting them. This works per user and needs no admin
  rights.
- **Edit** the label, command, and icon. Toggle *Shift-only*, *single selection*, and
  separators above or below. Pin an entry to the top or bottom.
- **Reorder** entries with Move up / Move down, with a live preview of the resulting order.
- **Delete** entries (with confirmation).

### ✨ Forge new entries
- Start from **presets**: *Open Terminal here, Open PowerShell here, Copy path to clipboard,
  Open with Notepad*.
- Run a **program or command line**, a **PowerShell script** (`.ps1`), or a **batch script**
  (`.bat` / `.cmd`).
- Pass the **selected item** (`%1`), the **current folder** (`%V`), or nothing.
- Optional **Run as administrator** (UAC prompt), hidden PowerShell window, or keep-console-open.
- Choose where it appears: files, folders, folder background, drives, desktop, or specific
  **file extensions** (e.g. `.png;.jpg`).
- A **live preview** shows the exact command that will be written to the registry.

### 🧾 Transparent by design
- Every change is recorded in a plain-text log at
  `%LOCALAPPDATA%\ContextForge\changes.log`.
- Entries you create are tagged (`RCE_` prefix and an `RCE_Managed` marker) so you can always
  tell what's yours.
- Runs as a standard user by default and only asks to relaunch elevated when you need to touch
  system-wide entries.

## Requirements

| | |
|---|---|
| **OS** | Windows 10 or Windows 11 (64-bit) |
| **GPU** | Anything with Direct3D 11 hardware support |
| **Privileges** | Standard user for most features; Administrator only for editing, reordering, or deleting *system-wide* entries |

> The classic-menu switch only has a visible effect on **Windows 11**. ContextForge warns you
> if it detects an earlier version.

## Installation

1. Download `ContextForge.exe` from the [Releases](../../releases) page.
2. Run it. There's nothing to install.

> 🛡️ **Windows SmartScreen** may warn about unsigned executables downloaded from the
> internet. If you'd rather not trust a prebuilt binary, you can
> [build it yourself](#building-from-source) from this source code.

## Quick Start

1. **Launch** `ContextForge.exe`.
2. Open the **Items** page to browse what's currently in your menu.
3. Toggle entries off, or select one to edit, move, or delete it.
4. Open **New item** to create your own entry, using a preset or building from scratch.
5. Click **Restart Explorer** so the changes show up.

> 💡 **Windows 11 tip:** entries created through the registry appear under **Show more
> options** (`Shift + F10`). Enable the classic menu on the **Menu style** page to see
> everything at the top level.

## Staying Safe

Before you make any changes, **please** do the following:

1. **Create a System Restore point** (search *"Create a restore point"* in the Start menu).
2. **Export a registry backup** from a Command Prompt:
   ```bat
   reg export "HKCU\Software\Classes" "%USERPROFILE%\Desktop\ContextForge-backup-HKCU-Classes.reg"
   ```
3. Prefer **disabling** an entry over **deleting** it. Disabling is reversible, while deleting
   is permanent.
4. Only create entries that run programs and scripts **you trust**. A context menu entry
   executes whatever command it's given, and PowerShell script entries are launched with
   `-ExecutionPolicy Bypass`.

To undo a change, either re-enable it in ContextForge, import your `.reg` backup, or restore
from your restore point. Review `%LOCALAPPDATA%\ContextForge\changes.log` to see what was
modified.

## Building from Source

### Prerequisites
- Windows 10/11 with **Visual Studio 2022** (Desktop development with C++) or **clang-cl**
- [CMake](https://cmake.org/) 3.25+ and [Ninja](https://ninja-build.org/)
- [vcpkg](https://github.com/microsoft/vcpkg), expected at `C:\vcpkg` by default (see the
  note below if yours lives elsewhere)

### Build with CMake presets

```bat
git clone https://github.com/YOUR_USERNAME/ContextForge.git
cd ContextForge

cmake --preset msvc
cmake --build --preset msvc
```

Use the `clang` preset instead if you prefer `clang-cl`. Dependencies (Dear ImGui with the
DX11 and Win32 bindings) are installed automatically through the vcpkg manifest
(`vcpkg.json`). The finished executable lands in `out\msvc\`.

> **vcpkg in a different location?** Edit the `toolchainFile` path in `CMakePresets.json`, or
> pass `-DCMAKE_TOOLCHAIN_FILE=<path-to-vcpkg>/scripts/buildsystems/vcpkg.cmake`.

### Or use Visual Studio

Open `ContextForge.sln` and build the **Release | x64** configuration.

## How It Works

- **Entries (verbs)** live under `HKLM` / `HKCU` → `Software\Classes\<scope>\shell\<name>`.
- **Shell extensions** live under `...\shellex\ContextMenuHandlers\<name>`.
- **Disabling** an entry sets a per-user `LegacyDisable` override (no admin needed), and
  disabling a shell extension adds it to the per-user *Shell Extensions → Blocked* list.
- **Reordering** works because Explorer lists entries in registry key order, so *Move up / down*
  renumbers key names (`010_`, `020_`, …). Core Explorer verbs keep their fixed names.
- **Classic menu** is toggled with the well-known per-user CLSID `InprocServer32` override.

## Known Limitations

- Windows 11's modern top-level menu only accepts **packaged COM extensions**, so registry
  entries show up in the classic menu / **Show more options**. Hiding *built-in* modern
  entries works through the Blocked list on the Menu style page.
- Core Explorer verbs (such as `open`, `edit`, `print`, `runas`) have fixed positions. They
  can be disabled but not reordered.
- Editing or deleting **system-wide** entries requires running as Administrator.
- There is no built-in undo or backup feature yet. Use the safety steps above.

## Built With

- [Dear ImGui](https://github.com/ocornut/imgui): immediate-mode GUI (MIT)
- Direct3D 11 / DXGI / Win32 / Registry APIs: Windows SDK
- [CMake](https://cmake.org/), [vcpkg](https://github.com/microsoft/vcpkg), [Ninja](https://ninja-build.org/): build tooling

See [`THIRD_PARTY_NOTICES.txt`](THIRD_PARTY_NOTICES.txt) for third-party license details.

## Contributing

Contributions, bug reports, and ideas are welcome!

1. Fork the repo and create a feature branch.
2. Make your changes and test them (ideally in a VM or on a machine with a restore point,
   since this tool touches the registry).
3. Open a pull request describing what you changed and why.

Please open an issue first for anything large so we can talk it through.

## License

Distributed under the **MIT License**. See [`LICENSE`](LICENSE) for the full text.

```
THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED.
USE IT AT YOUR OWN RISK. THE AUTHOR IS NOT LIABLE FOR ANY DAMAGES ARISING FROM ITS USE.
```

---

<div align="center">

Made with ☕ and C++ by [Partakith](https://github.com/Partakithware)

If ContextForge saved you from a cluttered menu, consider leaving a ⭐

</div>
