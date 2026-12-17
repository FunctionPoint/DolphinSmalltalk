# Prerequisites for building and running Dolphin

This page lists what to install on a fresh Windows 11 PC before you can build the Dolphin virtual machine (VM), boot a new image and start Dolphin. It uses Visual Studio Code and Microsoft's C++ Build Tools. You don't need the full Visual Studio.

**Do you prefer Visual Studio?** You can add it as an optional extra. Follow this page first, and then [VisualStudio.md](VisualStudio.md).

## What you need

| Item | What it is for |
|---|---|
| 64-bit Windows 11 | Dolphin is a 64-bit Windows program. (Windows 10 version 1903 or later has what it needs too.) |
| Build Tools for Visual Studio 2026, with the four components below | Compiling the VM |
| Visual Studio Code | Editing, building and debugging |
| The VS Code extension C/C++ (`ms-vscode.cpptools`) | Debugging the VM, and code completion |

The Build Tools need these components:

| Component | ID | What it is for |
|---|---|---|
| Desktop development with C++ | `Microsoft.VisualStudio.Workload.VCTools` | MSBuild and its C++ support |
| MSVC Build Tools for x64/x86 (Latest) | `Microsoft.VisualStudio.Component.VC.Tools.x86.x64` | The compiler and assembler. Dolphin needs toolset v145 (MSVC 14.50 or later); older ones are refused |
| C++ ATL for x64/x86 (Latest MSVC) | `Microsoft.VisualStudio.Component.VC.ATL` | ActiveX hosting in the VM. **The workload doesn't include this one** |
| Windows 11 SDK (10.0.26100) | `Microsoft.VisualStudio.Component.Windows11SDK.26100` | Windows headers and libraries, and the resource, message and interface compilers |

They also install the Visual C++ runtime, which `Dolphin.exe` needs to start.

Everything else is in the source tree: the boot image, libffi, Scintilla, Lexilla and the WebView2 loader. The build downloads nothing.

## Install

In the root folder of the source tree, run this from an ordinary Command Prompt, not as administrator:

```bat
Install.cmd
```

It finds out what is missing, shows what it will install and asks once before it starts. It installs VS Code, the C/C++ extension and the Build Tools, and then checks the result. It removes nothing.

* If the Build Tools are already installed but lack a component, the script doesn't change them. It tells you what to add in *Visual Studio Installer*.
* If Visual Studio 2026 is installed, the script still installs the Build Tools. VS Code and Dolphin's scripts never use Visual Studio's compiler, so you can uninstall Visual Studio at any time.
* If it says that `winget` doesn't work yet, which can happen on a new PC, update *App Installer* in the Microsoft Store, sign out and in again, and run it again.
* If it stops halfway, or asks for a restart, you can simply run it again. It continues with what is still missing.

### Install by hand

You can also open a Command Prompt and run these commands yourself. `winget` is part of Windows 11. Windows asks for administrator rights, and the Build Tools are a download of several GB.

```bat
winget install --id Microsoft.VisualStudioCode
winget install --id Microsoft.VisualStudio.BuildTools --override "--passive --wait --add Microsoft.VisualStudio.Workload.VCTools --add Microsoft.VisualStudio.Component.VC.Tools.x86.x64 --add Microsoft.VisualStudio.Component.VC.ATL --add Microsoft.VisualStudio.Component.Windows11SDK.26100"
```

Then open a **new** Command Prompt, so that it finds `code`, and install the extension:

```bat
code --install-extension ms-vscode.cpptools
```

Restart Windows if the installer asks for it.

* **If the Build Tools are already installed**, `winget` doesn't add components. Start *Visual Studio Installer*, choose *Modify* and tick the missing ones under *Individual components*.
* **Licence:** the Build Tools come under Microsoft's [Visual Studio licence terms](https://visualstudio.microsoft.com/license-terms/). Check that they cover your use.

## Check

In the root folder of the source tree, run:

```bat
Prerequisites.cmd
```

It lists each item as `[ ok ]` or `[MISSING]`, with how to install it. If anything is missing it ends with an error and exit code 1. It only looks, and changes nothing.

## Build, boot and start

Run all of this in the root folder of the source tree.

1. **Build the VM:**

   ```bat
   Build.cmd
   ```

   This finds MSBuild and creates `bin\Dolphin.exe`, in the Release configuration.

2. **Boot a new image.** This takes a minute or two and creates `Image\Dolphin.img`:

   ```bat
   BootImage.cmd
   ```

3. **Start Dolphin:**

   ```bat
   Start.cmd
   ```

### Building from VS Code

Open the root folder in VS Code. *Terminal > Run Task...* has tasks for the steps above, such as *Build Release* and *Boot Dolphin.img*.

The build tasks find the Build Tools themselves.

## Optional

None of these is needed to build or run Dolphin, and `Prerequisites.cmd` doesn't check for them.

| Item | What it is for | Install |
|---|---|---|
| Git | Cloning the repository. You can also download it as a ZIP file | `winget install --id Git.Git` |
| PowerShell 7 | The VS Code task *Generate IntelliSense compile commands*, which gives accurate code completion. | `winget install --id Microsoft.PowerShell` |
| WebView2 Runtime | Web pages inside Dolphin windows | Part of Windows 11 |
| Databases and their ODBC drivers | Using databases, and the database tests | See [Databases.md](Databases.md) |

## If something goes wrong

| Problem | Likely cause |
|---|---|
| `Cannot open include file: 'atlbase.h'` | The component C++ ATL is missing |
| `The build tools for v145 ... cannot be found` | These are older Build Tools, such as 2022. Install the 2026 version |
| `Dolphin.exe` reports that `MSVCP140.dll` or `VCRUNTIME140_1.dll` was not found | The Visual C++ runtime is missing: `winget install --id Microsoft.VCRedist.2015+.x64` |
| `BootImage.cmd` can't find `..\bin\Dolphin` | The VM hasn't been built yet |
| `Build.cmd` or a build task in VS Code says that the Build Tools for Visual Studio 2026 were not found | They or their C++ compiler are missing, even if Visual Studio is installed. Run `Install.cmd` |
| `Dolphin.exe` won't start from a deeply nested folder | Windows can't start a program whose path is longer than 260 characters. Use a short path |
