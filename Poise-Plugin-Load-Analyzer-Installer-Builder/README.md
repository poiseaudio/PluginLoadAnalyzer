# Poise Plugin Load Analyzer — installer builder

Use this with the complete **1.2.4 Win–Mac–Source kit** already supplied.
This add-on creates a macOS `.pkg` or a Windows `Setup.exe`; it does not run
the generated installer or change the application's DSP/UI code.

1. Extract this ZIP.
2. Move the extracted `Poise-Plugin-Load-Analyzer-Installer-Builder` folder
   **inside your extracted 1.2.4 source folder**, beside CMakeLists.txt.
3. Double-click the builder for the platform you are using:

| Platform | Double-click | Creates |
| --- | --- | --- |
| Mac | BUILD-INSTALLER-macOS.command | macOS-Installer.pkg |
| Windows | BUILD-INSTALLER-Windows.cmd | Windows-x64-Setup.exe |

Results go into the source folder's **dist/Installers/** directory.
Build each installer on its respective platform. Both install the application
for all users: `/Applications` on Mac, Program Files plus a shared Start Menu
shortcut on Windows. Installation requires administrator authorization.
The scanner helper and plain plug icon are included.

## Mac

The builder reuses the matching app in `dist/Poise-Plugin-Load-Analyzer-1.2.4-macOS/`.
If missing, it calls Build-macOS.command to compile it first. That build needs
Apple Command Line Tools and CMake. Packaging uses Apple's pkgbuild/productbuild.
It checks the app version, signature and scanner helper before packaging.
Bundle relocation and home-folder installation are disabled.

The installer preserves the app's existing architecture(s). To rebuild a
universal arm64/x86_64 app before packaging, run in the builder folder:

```bash
POISE_REBUILD=1 POISE_MAC_UNIVERSAL=1 bash BUILD-INSTALLER-macOS.command
```

To use another existing matching app, set POISE_APP_PATH to its absolute path.
The optional POISE_INSTALLER_SIGN_IDENTITY selects an existing Developer ID
Installer identity for productbuild. Without it, the package is unsigned.
Code signing/notarization for public distribution is not performed automatically.

## Windows

Install [NSIS 3](https://nsis.sourceforge.io/Download) once, then run the builder.
It uses the app and helper already supplied in the source kit's Windows folder;
a C++ compiler is not needed for this packaging-only path. NSIS is not bundled
or downloaded automatically. An ordinary uninstall entry is registered in
Windows Settings > Apps, and Uninstall.exe is installed beside the app.

To rebuild the app before packaging, run:

```powershell
.\BUILD-INSTALLER-Windows.cmd -Rebuild
```

That option needs the C++ tools described in the application's README.
The installer displays the supplied licence and includes third-party notices.
Use it together with the complete open-source kit when sharing the release.

## Other source/output locations

Pass the source folder as the first argument on Mac, or use -ProjectDir on
Windows. POISE_SOURCE_DIR is also supported. POISE_INSTALLER_OUTPUT changes
the output directory on either platform. Paths with spaces are supported.

To uninstall the shared Mac installation, quit the app, then run:

```bash
sudo /bin/rm -rf -- '/Applications/Poise Plugin Load Analyzer.app'
```

On Windows, use Settings > Apps or run the installed Uninstall.exe.
Per-user scan caches are retained.
