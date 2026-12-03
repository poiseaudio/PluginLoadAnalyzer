# 1.2.4

- Added the five-stage green / green-yellow / yellow / orange / red resource scale to all themes, including readable colored text on Bright.
- Applied the scale to the CPU gauge and needle, classification/equivalents, history, RAM shares and relevant comparisons; added a threshold legend and neutral idle state.
- Run isolated scans inside a native JUCE application message loop, after application initialization.
- Set VST3 factory host context before class enumeration through a documented build-time header overlay; retain the original JUCE dependency bytes unchanged.
- Include helper architecture details in empty-scan reports and keep bundled helpers synchronized after helper-only rebuilds.
- Added shared macOS /Applications and Windows Program Files installers, all-user permissions, Windows shared shortcuts and installed-app registration.
- Added all-user uninstall scripts and commands in UNINSTALL.md.

# 1.2.3

- Removed the Poise logo from the plug application icon.
- Regenerated PNG, Windows ICO and macOS ICNS icon assets.
- Hosted editor windows request synchronous CoreGraphics drawing for compatibility with blank native plugin UIs on macOS, and retain the editor's content size and resizability.
- Added Rescan to retry previously failed/skipped plugins and Stop Scan to cancel discovery.
- Continue after isolated plugin failures rather than abandoning discovery after three failures.
- Allow five minutes per VST3 WaveShell, including manual file imports, and look for backup WaveShells when none are found in the normal VST3 folders.
- Retain previously scanned plugins when a shell rescan returns no valid descriptions.

# 1.2.2

- Moved the CPU percentage below the needle, with room for the status label and history graph.
- Confirmed ordinary Space-key input for multiword plugin searches.
- Windows app, macOS launcher and full source remain together in one package.

# 1.2.1

- Restored the exact Poise Audio bar/square/wave geometry from DCC-I 2.0.2.
- Applied DCC-I's Bright, Dark and Gold palettes and regular platform typography.
- Added a plug application icon with native macOS and Windows icon resources.
- Combined the Windows portable app, macOS build launcher and complete source in one ZIP.
- Recorded the authoritative brand details in BRANDING.md for future changes.

# 1.2.0

- Poise Audio wordmark, vector mark and application icon.
- Removed the DCC-I / host / processBlock banner from the header.
- Live search of scanned plugins by name, maker, format and category.
  Combine terms; press Escape to clear; Enter selects a sole result or opens the list.
- Filtering and registry refreshes retain plugin identity instead of reusing list positions.
- Default test signal is Pink noise in both the interface and the audio engine.
- Startup requests 48 kHz / 512 samples. Controls show actual driver settings.
- Windows VST3 build and scanner packaging, platform cache paths and resident-memory reporting.
- Computer Tolerance identifies the current computer across operating systems.
- Fully local JUCE builds, macOS and Windows launch/build scripts and AGPL source distribution.
