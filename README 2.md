# Poise Audio · Plugin Load Analyzer 1.2.4

A standalone host for measuring a plugin's audio-callback CPU load and resident-memory change.
macOS supports VST3 and Audio Units; Windows supports 64-bit VST3.

## One combined package

Windows: double-click `START-HERE-Windows.cmd` to install the app for all users.
macOS: double-click `START-HERE.command` to build and install it for all users.
The macOS build needs Apple Command Line Tools and CMake, as described below.
Complete open-source code and the local JUCE dependency are included in the same folder.
Installers require administrator authorization. macOS installs to
`/Applications/Poise Plugin Load Analyzer.app`; Windows installs to
`%ProgramFiles%\Poise Audio\Plugin Load Analyzer` with a shared Start Menu shortcut.
Each account retains its own scan cache. See `UNINSTALL.md` for removal commands.

The appearance selector offers DCC-I's Bright, Dark and Gold colors. Bright is the default.
See `BRANDING.md` for the exact logo, color values and typography retained for future work.

## What changed

The exact Poise Audio logo, palettes and typography from DCC-I; a plain plug application icon without a brand mark; a clean header without the old technical banner;
live search of the scanned-plugin list; Pink Noise as the starting test signal;
and a requested starting buffer of **512 samples** at 48 kHz.

Load feedback uses five colors in every theme: green for featherweight (<1% of
one audio core), green-yellow for light (1–<3%), yellow for moderate (3–<7%),
orange for heavy (7–<15%), and red for extreme (15%+). These are the existing
CPU classifications; the calculations and thresholds are unchanged. The gauge,
load label, equivalents, history trace, RAM shares, and reference dots share
this order. Colored text uses darker shades on Bright surfaces for readability.
RAM colors describe the per-instance share of the indicated RAM size. In
Computer Tolerance, whole-machine CPU colors use 20/40/60/80% pressure boundaries.
Idle readings remain neutral. Color is paired with labels and exact readings.

Search by plugin name, manufacturer, format or category. Terms combine, so `ssl vst3`
shows matching VST3 entries. Search is case-insensitive and supports Unicode names.
Press **Escape** to clear. Press **Enter** to load a sole result or open the filtered list.
Spaces are ordinary text input, so you can type multiword names such as `SSL 4000 E`.
Filtering never unloads the current plugin, and clearing the search restores the full list.

## Waves plugins

After updating, click **Rescan** once to retry plugins skipped by earlier scans and
refresh the cached descriptions. **Scan Plugins** normally checks newly discovered
files; **Rescan** checks every file again, including previously failed files.
You can click **Stop Scan** to cancel and retain results already collected.

Waves VST3 effects are enumerated from shared **WaveShell** bundles. Discovery checks
the standard VST3 folders. If no WaveShell is present there, it also checks installed
`WaveShells*` backup folders under `/Applications/Waves` on macOS or the Waves folder
under Program Files on Windows. Only WaveShell VST3 bundles are read from those backups.
Individual effects appear in the list by their own names, with their format shown.
Large shells receive up to five minutes each; unrelated plugin failures no longer
stop the whole scan after three failures. An empty rescan preserves older descriptions.

Hosted macOS editor windows request synchronous CoreGraphics drawing to address
blank native plugin views, and preserve the editor's own content size and resize behavior.
This compatibility change still needs verification with your Waves installation on macOS;
no native Waves runtime test has been performed here.

Version 1.2.4 runs discovery through a native JUCE application message loop and
supplies the factory host context before enumerating VST3 classes. A build-time
header overlay applies that narrow enumeration change; the original JUCE tree
and dependency archive remain unchanged. The overlay source is in
`cmake/Vst3ScanCompatibility.cmake`. This addresses additional causes of empty
WaveShell results; native Waves 17.4 confirmation is still required.

If Waves VST3 entries remain missing, check that compatible VST3 WaveShells are installed.
You can also choose a WaveShell `.vst3` using **Load VST3 / AU File** on macOS
(**Load VST3 File** on Windows). See `scan-report.txt` beside `known-plugins.xml` in
the cache location below for skipped files and reasons. The analyzer reads installed
bundles and does not install or copy Waves plugins.

References: [Waves' WaveShell locations](https://www.waves.com/support/how-to-use-waves-plugins-when-using-custom-vst-folder)
and [JUCE's hosted-window drawing guidance](https://forum.juce.com/t/juce7-technical-preview-branch/50866?page=2).

## macOS

1. Extract the complete ZIP before running anything.
2. Install Apple's Command Line Tools and CMake if not already installed.
3. Double-click `START-HERE.command`.

The launcher builds, runs the tests, and copies the complete app and its scanner
helper to `dist/Poise-Plugin-Load-Analyzer-1.2.4-macOS/`. It then installs the app
in `/Applications` with read/execute access for all users, and opens that copy.
`Build-macOS.command` alone builds a local copy without installing it.
It builds for the Mac running the script. For a universal arm64/x86_64 build, run:

```bash
POISE_MAC_UNIVERSAL=1 bash Build-macOS.command
```

Minimum deployment target is macOS 11. If Finder will not run a command file, open
Terminal in the extracted folder and use `bash START-HERE.command`.
The local build is ad-hoc signed; a publicly distributed notarized build requires your own Apple signing identity.

## Windows

The combined ZIP includes the Windows x64 portable app in `Windows/`. Extract the complete
ZIP and double-click `START-HERE-Windows.cmd` to install for all users.
For a portable run, open `Windows/Poise Plugin Load Analyzer.exe` directly.
Keep `PoiseScanWorker.exe` beside the Windows application. No compiler is needed to run it.

To build from source:

1. Install Visual Studio 2022 or later, or its Build Tools, with **Desktop development with C++**,
   the Windows SDK and **C++ CMake tools for Windows**.
2. Extract this complete source kit.
3. Double-click `Build-Windows.cmd`.

The script finds the C++ tools, builds an x64 Release, runs the tests and creates
`dist/Poise-Plugin-Load-Analyzer-1.2.4-Windows-x64/`.
If launching from a developer prompt, select an **x64** developer prompt.
It supports the standard Windows audio backends supplied by JUCE; an external ASIO SDK is not required.
Audio Units and macOS plugin binaries cannot load on Windows. Install the Windows x64 VST3 versions of your plugins.

## Dependency and command-line builds

JUCE **9.0.2** is included as `vendor/JUCE-9.0.2.tar.xz`. CMake extracts it locally on the first build. There is no automatic dependency download,
Git submodule, package-manager step or GitHub connection during compilation.
The compiler, Windows SDK / Apple developer tools, and CMake must already be installed.

```bash
cmake -S . -B build-local -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build-local --config Release --parallel 4
ctest --test-dir build-local -C Release --output-on-failure
```

A different local JUCE folder can be selected with `-DPOISE_JUCE_DIR=/absolute/path/to/JUCE`.
Use a fresh build folder when changing compiler, generator, platform or architecture.

## Measurement behavior

- Pink Noise is selected in both the interface and the test-signal generator.
- Startup requests 512 samples. If the audio driver chooses another supported size,
  the selector and calculations show the **actual** size. Sample-rate changes follow the same rule.
- Monitoring is initially muted. The monitoring toggle plays the processed test signal.
- CPU is plugin callback time divided by the audio buffer window, not total system CPU.
- Memory is the change in process resident memory after load. GUI, allocator and shared-library
  behavior can affect the delta. It is not the size of the plugin file.
- Scanner discovery runs in a separate helper process. Loading and processing the chosen plugin
  run in the analyzer process, as in the original version.
- Computer Tolerance estimates use the same formulas as the original version.

The macOS plugin registry stays at `~/Library/Application Support/Poise Audio/Plugin Load Analyzer/`.
Windows uses `%APPDATA%/Poise Audio/Plugin Load Analyzer/`.

## Source licence

The application source is licensed **AGPL-3.0-only**, matching the open-source option for
bundled JUCE 9.0.2. See `LICENSE` and `THIRD-PARTY-NOTICES.md`.
The complete JUCE source, embedded dependency licences and SPDX inventory are included.
A commercial JUCE licence may be required for closed-source distribution.
Names and marks identify Poise Audio; the software licence does not grant trademark rights.

No third-party plugins, user caches or old build products are included in the source kit.
See `VALIDATION.md` for the actual checks completed on this release.
