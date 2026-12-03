# Remove the shared installation

Quit Plugin Load Analyzer before uninstalling.

## macOS — all users

Run in Terminal:

```bash
sudo /bin/rm -rf -- '/Applications/Poise Plugin Load Analyzer.app'
```

Or run `Uninstall-macOS.command` from this package. It removes the same shared app.

## Windows — all users

Run in PowerShell:

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "$env:ProgramFiles\Poise Audio\Plugin Load Analyzer\Uninstall-Windows.ps1"
```

Accept the administrator prompt. The script removes the shared application,
its shared Start Menu shortcut, and its installed-app registration.
You can also uninstall through Windows Settings > Apps.

These commands remove the installed application for all accounts. They retain
each user's settings/scan cache, installed third-party plugins, and extracted
source/build folders. Those folders are separate from the shared installation.
