<p align="center">
  <img src="logo.png" alt="Dolphin Smalltalk" width="300">
</p>

# Dolphin Smalltalk 7.5

Note: This is a (currently) unoffical rewrite of Dolphin release 7.2.\
The original repo is here:
[github.com/dolphinsmalltalk/Dolphin](https://github.com/dolphinsmalltalk/Dolphin)\
Contributions are welcome!

Dolphin Smalltalk is a complete, live development environment for building native Windows applications in Smalltalk. You change a running program and see the result at once: no compile, link and restart cycle. Everything can be inspected live.

* **Real Windows applications.** Dolphin uses the native Windows controls, so your programs look and feel at home. Calling DLLs, COM and ActiveX is built in, and so is the Edge browser (WebView2).
* **Everything in one IDE.** Class browsers, a debugger that lets you fix code and resume, refactoring tools, inspectors, a visual designer for windows, unit tests and code advice.
* **Room to grow.** The new 64-bit virtual machine removes the 2 GB memory limit: work with tens of millions of objects at a time.
* **Connected.** Use SQL Server, PostgreSQL, MySQL, Access and other databases through [ODBC](doc/Databases.md), and work with sockets, HTTP, XML and JSON.
* **A modern virtual machine.** The VM is written in modern C++ (C++20), in clear classes that are easy to maintain.
* **Yours to change.** All the source is included, with about 7,500 unit tests to maintain quality. Dolphin is published under the permissive MIT licence.
* **Ready for AI.** You can use an AI coding assistant to change, build, run and test the whole system [from the command line](#developing-with-an-ai-agent).

**Already using Dolphin 7.2?** Then you will feel at home: the language, the class library and the IDE are the ones you know, now running on a modern 64-bit foundation. See [what's new](#whats-new-in-75) and [how to bring your code along](#moving-from-dolphin-72).

**New to Dolphin?** There are a few simple batch files to get Dolphin running on your Windows PS quickly. Go to [Getting started](#getting-started), and then open `Welcome.st` in Dolphin for examples to try.

## Getting started

**Visual Studio Code** with Microsoft's **Build Tools for Visual Studio 2026** is recommended. This is enough to build, debug and run Dolphin; the full Visual Studio isn't needed. On Windows 11, run these in the root folder:

```bat
Install.cmd
Build.cmd
BootImage.cmd
Start.cmd
```

1. `Install.cmd` installs what is missing, after asking. `Prerequisites.cmd` only checks. See [doc/Prerequisites.md](doc/Prerequisites.md) for what is needed and how to install it by hand.
2. `Build.cmd` finds MSBuild and builds the VM.
3. `BootImage.cmd` builds the Smalltalk image.
4. `Start.cmd` starts Dolphin.

In VS Code, open the root folder. The build and boot steps are also under *Terminal > Run Task...*, and F5 builds and debugs the VM.

**Visual Studio**

If you want to use Visual Studio to edit, build or debug the VM, that's possible: any edition of Visual Studio 2026 will do. It works alongside VS Code and the Build Tools, which you install first, and you can uninstall it again without affecting them. See [doc/VisualStudio.md](doc/VisualStudio.md) for what to install and how to build and debug in it.

## What's new in 7.5

### Highlights

* **64-bit.** The virtual machine (VM) is a 64-bit program, and the 2 GB memory limit is gone. (A single object can still hold at most 2 GB.)
* **One edition.** There is no separate Professional product any more. Everybody gets all the tools.
* **One program.** The VM and the Smalltalk compiler are built into `Dolphin.exe`, instead of being separate DLLs.
* **Many bugs fixed**, in the VM, the class library and the tests.
* **A VS Code workspace** with tasks to build, boot and debug, which also suits working with an AI agent such as Claude.

### The virtual machine

* The C-style code is now modern C++ (C++20), in clear classes.
* The 32-bit assembler code is gone. Only a small 64-bit file is left, for calls from Windows into Smalltalk.
* Internal COM interfaces are ordinary C++ classes.
* Source files are named after the classes they hold, abbreviated names are written out, and the code is laid out more spaciously. A `.clang-format` file keeps it that way.
* Debug builds no longer write long reports by default.
* The VM reads no settings from the registry. The few switches it has are environment variables.

### Smalltalk

* The Smalltalk code is laid out more spaciously, and the automatic formatter in the IDE does the same for your code. You can turn this off in the User Preferences.
* Deprecated classes and methods are removed, and the code that used them is updated.

### The source tree and the build

* There are separate folders for the binaries, the VM source, the Smalltalk source, the images and the resources, and `src\` is grouped by subject.
* The build uses the current Visual Studio 2026 tools. Older versions aren't supported.
* libffi, Scintilla and Lexilla are built from their source releases, with a script to update them. Microsoft's WebView2 loader comes as a binary, also with an update script.
* The version number 7 is gone from the file names: `Dolphin.exe`, `DolphinDR.dll` and `*.img`.

### Removed

* Support for images and packages from before Dolphin 7, and the single-file `.pac` package format.
* The console and "To Go" stubs, which made standalone executables. Applications are now [deployed as an image](#moving-from-dolphin-72).
* Rarely used features: the splash screen, DolphinSure, image compression and the `.chm` help file.

## Moving from Dolphin 7.2

Your 7.2 installation can stay where it is, so you can try this version next to it. Keep a backup of your work, and load your packages into a new image:

1. **Bring your packages, not your image.** This version can't open images from Dolphin 7.2.
2. **Save `.pac` packages as `.pax`** in Dolphin 7.2 first.
3. **Check your calls to Windows and other DLLs.** Pointers and handles are now 8 bytes, so fields and arguments that hold them, and structure offsets written out by hand, may need a change. Code that uses only the class library isn't affected by this.
4. **Use 64-bit versions** of your own DLLs, ActiveX controls and ODBC drivers. A 64-bit program can't load 32-bit ones.
5. **Replace deprecated methods.** Those that 7.2 kept in its `(Deprecated)` packages for the base, MVP and ActiveX classes are gone.
6. **Deploy as an image.** Lagoon saves your application as a small image of its own, which you ship with `Dolphin.exe` and its DLLs and start with `Dolphin.exe MyApp.img`. The PC it runs on also needs Microsoft's Visual C++ runtime (x64).

## Developing with an AI agent

This rewrite was created by interacting carefully and intensively with Claude (model Opus). All code was reviewed by hand. (Cleanup was actually the most important goal of this rewrite.) There is a CLAUDE.md file that will be recognized if you open the Claude Pro extension in VSCode. But other AIs could be used too, of course.

## What's in this folder

* **The Virtual Machine (VM).** This is a C++ solution, `Dolphin.slnx` (in the root folder), built with MSBuild.
* **The Smalltalk packages.** These are under `Smalltalk\`, which holds only Smalltalk sources and the data files the packages use. The VM builds the product image `Dolphin.img` (Dolphin Smalltalk) from them alone.

| Folder | Contents |
|---|---|
| `src\` | Virtual machine source (C++) |
| `Smalltalk\` | Smalltalk packages |
| `Resources\` | IDE resources and test data |
| `bin\` | Build output: `Dolphin.exe` and the DLLs needed to run Dolphin |
| `Image\` | The product image, and the scripts that build and test it |
| `doc\` | Documentation: [what to install first](doc/Prerequisites.md) (`Install.cmd` does it for you), [adding Visual Studio](doc/VisualStudio.md), which is optional, [using databases](doc/Databases.md), [how the image is built from the sources](doc/BootStrap.md) |

## Licence

`LICENSE` (in the root folder) is the MIT licence, with the copyrights of Object Arts and Richard Ronteltap. It covers Dolphin itself: the VM sources in `src\` and the Smalltalk packages under `Smalltalk\Dolphin\` and `Smalltalk\Samples\`.
Some third-party software has their own licenses in their folders.
