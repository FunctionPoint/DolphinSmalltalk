# Using Visual Studio 2026

Visual Studio is an optional extra. The standard setup for Dolphin is Visual Studio Code with the Build Tools, so install that first; see [Prerequisites.md](Prerequisites.md). Then add Visual Studio as described here, if you prefer to edit, build or debug the VM in it.

The two work side by side. Visual Studio uses its own compiler. VS Code, `Build.cmd` and Dolphin's other scripts use only the Build Tools, so you can [uninstall Visual Studio](#uninstall) without affecting them. The price is that the compiler is on your disk twice, which takes several GB.

Any edition of **Visual Studio 2026** (version 18) will do: Community, Professional or Enterprise. Older versions can't build Dolphin.

## What to install

Download the installer from [visualstudio.microsoft.com](https://visualstudio.microsoft.com/) and select one workload on the *Workloads* tab: **Desktop development with C++**. Keep at least these three ticked under *Installation details*. They are ticked by default:

| Component | ID | What it is for |
|---|---|---|
| MSVC Build Tools for x64/x86 (Latest) | `Microsoft.VisualStudio.Component.VC.Tools.x86.x64` | The compiler and assembler |
| C++ ATL for x64/x86 (Latest MSVC) | `Microsoft.VisualStudio.Component.VC.ATL` | ActiveX hosting in the VM |
| Windows 11 SDK (10.0.26100) | `Microsoft.VisualStudio.Component.Windows11SDK.26100` | Windows headers and libraries, and the resource, message and interface compilers |

The workload itself (`Microsoft.VisualStudio.Workload.NativeDesktop`) brings the editor, the debugger and MSBuild, and the Visual C++ runtime that `Dolphin.exe` needs comes with it. Dolphin needs nothing else, so you can untick the rest, such as CMake, vcpkg, the ARM64 tools, the test adapters and GitHub Copilot.

If Visual Studio 2026 is already installed, start *Visual Studio Installer*, choose *Modify* and add what is missing.

## Build, boot and start

1. Open `Dolphin.slnx` in the root folder.
2. Choose the **Release** configuration in the toolbar. An image boots and runs much more slowly on a Debug VM.
3. Run *Build > Build Solution*. This creates `bin\Dolphin.exe`.
4. Boot a new image and start Dolphin from a Command Prompt in the root folder. The boot takes a minute or two:

   ```bat
   BootImage.cmd
   Start.cmd
   ```

Visual Studio and the Build Tools are updated separately, so update both in *Visual Studio Installer*. They build into the same folders, `bin\` and `src\obj\`. If you get odd compiler or linker errors after switching from one to the other, run `Clean.cmd` and build again.

## Debug the VM

1. Make **Dolphin** the startup project: right-click it in *Solution Explorer* and choose *Set as Startup Project*.
2. Open *Debug > Windows > Exception Settings*, expand *Win32 Exceptions* and untick *c0000005 Access violation*. The VM causes these on purpose to grow its stacks, and the debugger would stop on them almost at once. Do this once for each copy of the source tree.
3. Press F5. This runs `bin\Dolphin.exe` in the root folder, with the image `Image\Dolphin.img`.

See *Debugging* in [src/README.md](../src/README.md) for more about the access violations and the configurations Debug and VM Debug.

## Uninstall

In *Visual Studio Installer*, find Visual Studio 2026 (Community, Professional or Enterprise) and choose *More > Uninstall*. Leave **Build Tools** 2026 installed. Run `Prerequisites.cmd` afterwards to check that everything for VS Code is still there.
