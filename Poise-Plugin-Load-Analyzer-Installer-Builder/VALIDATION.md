# Builder validation

- Compiled the Windows NSIS script with NSIS 3.11 against the supplied 1.2.4
  application/helper pair. The result is a valid Windows PE setup executable
  with a requireAdministrator manifest and an embedded uninstaller.
- PowerShell builder parsed without syntax errors; shell scripts passed Bash
  syntax checks. Native PowerShell execution was not performed here.
- Parsed the Apple component plist and distribution XML. Verified the fixed
  /Applications destination, disabled bundle relocation and home installation,
  and the close-application requirement.
- Checked that both builders package the scanner helper and preserve the plain
  plug icon. The builders write installers without launching them.
- Native macOS pkgbuild/productbuild execution and native Windows installation
  and uninstallation were not run in this Linux environment.

The generated test Setup.exe is a validation intermediate. This download
contains only the compact builder sources; use the existing 1.2.4 source kit
as input and run each builder on the corresponding operating system.
