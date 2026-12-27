# Booting an application's image

Dolphin can build an image that holds only the runtime and your own packages, and starts your application instead of the IDE. The boot that builds the development image builds it, from the same sources, in about 25 seconds. You don't need to load your packages into the development image and strip it with Lagoon first.

Such an image is smaller than the development image, but not as small as one that Lagoon has stripped: it holds every package of the runtime, whether your application uses it or not.

## The folders

The sources in `Smalltalk\` are in four folders:

| Folder | What it holds |
|---|---|
| `Smalltalk\Dolphin` | The runtime: everything that an application needs, from the base classes to the views, COM, sockets and databases |
| `Smalltalk\IDE` | The development system: the browsers, the debugger, the Refactoring Browser, SUnit, Lagoon and the tutorials |
| `Smalltalk\Samples` | The samples |
| `Smalltalk\Contributions` | Packages from others |

The tests of a package are in a folder called `Tests` next to it.

## Writing the application

An application has a session manager of its own: a subclass of one of these.

- `RuntimeSessionManager` for a program with windows.
- `ConsoleSessionManager` for a program that works in a console, with the standard input and output.

Its method `main` starts the application, once the image has started. A program with windows usually opens its main window there, and ends when that window closes. A console program ends when `main` returns; use `self exit: anInteger` to end it with an exit code. `self argv` holds the command line: its first element is the image, and the application's own arguments follow.

```smalltalk
ConsoleSessionManager subclass: #HelloSessionManager
	instanceVariableNames: ''
	classVariableNames: ''
	poolDictionaries: ''
	classInstanceVariableNames: ''!

!HelloSessionManager methodsFor!

main
	self stdout nextPutAll: 'Hello'; cr; flush! !
```

A program with windows opens its main window in `main`, usually with `self mainShellClass show`, where the class side answers `mainShellClass`. See `NotepadSessionManager` in `Smalltalk\Samples\MVP\Notepad`, and `CommandLineHelloWorld` in `Smalltalk\Samples\Console\Hello World`.

Put the packages of the application in a folder of their own. That folder may be anywhere, inside the installation folder or not. Their prerequisites must be in that folder or in `Smalltalk\Dolphin`.

## Booting the image

From the installation folder:

```
bin\Dolphin.exe -bootstrap <image> <folder> ... -notests
```

- `<image>` is the image to save, such as `Image\Hello.img`.
- Each `<folder>` adds every package in it and its subfolders. `Smalltalk\Dolphin` is always included.
- `-notests` leaves out every folder called `Tests`. You need it unless the IDE is in the image, as the tests of the runtime need SUnit and the IDE.

`Dolphin.exe` is a Windows program, so a command prompt doesn't wait for it, and its output goes nowhere unless you redirect it. In a batch file or with a redirection it waits, and the exit code is 0 only if the boot had no errors:

```
bin\Dolphin.exe -bootstrap Image\Hello.img "Smalltalk\Samples\Console\Hello World" -notests > boot.log
```

The boot writes the image, its sources (`.sml`) and its change log (`.chg`). Its errors go to the output and to the image's `.errors` file.

`Image\DeployNotepad.cmd` is an example: it boots the Notepad sample into `Image\Notepad.img`.

## Which session manager starts

At the end of the boot, the image gets the session manager that starts when it opens:

1. **Your application's**, if the packages in your folders define one: a runtime session manager that has no subclasses. "Your folders" are those that you name on the command line, except `Smalltalk\Dolphin` and `Smalltalk\IDE` and the folders that hold them or lie in them.
2. **The IDE's**, `DevelopmentSessionManager`, if there is none and `Smalltalk\IDE` is in the image.

The boot fails if your folders define more than one application, or if there is neither an application nor the IDE. It then saves no image, and the error says which it was.

So the samples, which define many session managers, don't change what the development image starts: `BootImage.cmd` names no folders, and the product is then the whole folder `Smalltalk`, with none of your own.

## Running the application

```
bin\Dolphin.exe Image\Hello.img
```

Arguments after the image are the application's (`self argv`). `Resources\` and package files are found relative to the installation folder (`FileLocator installRelative`): the folder of `Dolphin.exe`, or its parent if that is called `bin`.

## Checking the folders first

`bin\Dolphin.exe -bootcheck <folder> ... -notests` reads the same sources without building anything, and lists each package and each error, such as a prerequisite that isn't in the folders. Redirect its output to a file.
