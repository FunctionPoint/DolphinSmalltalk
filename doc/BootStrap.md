# How the image is built from the sources

`Image\Dolphin.img` is built from the sources in `Smalltalk\` alone, with no boot image. `BootImage.cmd` runs `bin\Dolphin.exe -bootstrap Image\Dolphin.img`, which takes about 35 seconds with a Release VM.

The same boot builds smaller images from some of the folders, for example an application without the IDE: [Deploy.md](Deploy.md) describes that. The command line is:

```
bin\Dolphin.exe -bootstrap [image] [folder ...] [-notests]
```

- `image` is the image to save, by default `Image\Dolphin.img`. Name it to give folders.
- Each `folder`, relative to the installation folder or absolute, adds every package in it and its subfolders. `Smalltalk\Dolphin`, the runtime, is always one of them. Without folders, the product is the whole folder `Smalltalk`: the runtime, the IDE (`Smalltalk\IDE`), the samples and the contributions.
- `-notests` leaves out every folder called `Tests`.

A boot has two halves. First the VM, in C++, builds the kernel: the objects and compiled methods of the base package. It runs the base package's class initializers. Then a Smalltalk session takes over in that kernel: it loads the rest of the product and saves the image. The two halves call each other in both directions.

## 1. The C++ part: from the sources to a running kernel

`DolphinApp` hands the `-bootstrap` option to `Bootstrap::Run` ([Bootstrap.cpp](../src/Bootstrap/Bootstrap.cpp)), which does the following.

**a. Read the sources.**
- `ProductReader` reads every package of the product: the base package from the folder `Smalltalk\Dolphin\Base`, and every `.pax` in the product's folders and their subfolders, with their `.cls` files and global files. `ProductReader::Folders` says which folders the command line means.
- A prerequisite outside those folders is an error. The test packages need the IDE and the samples, so a boot from fewer folders than `Smalltalk` needs `-notests`.
- It orders them: the base package first, then the `.pax` files sorted by path, but each package after its prerequisites. It reports a method that two packages define.
- The parsers are `ChunkFile`, `ChunkParser` and `SourceLexer`. They accept only the forms that the image writes.
- The result is plain C++ structs (`ProductDescription`, `PackageDescription`, ...). Nothing exists in Smalltalk yet.
- It stops at the first package or check that has errors.

**b. Start an empty VM.** `VirtualMachine::StartEmpty` sets up an empty object memory and records the image path, so that crash reports go to `Dolphin.errors`.

**c. Build the kernel** (`KernelBuilder::Build`), from the description of the base package only:
1. Put the classes in hierarchy order.
2. Make the permanent objects at their fixed places: nil, true, false, the 256 Characters, the empty String and Array, and the registry of objects the VM uses directly.
3. Make all classes and metaclasses of the base package, with instance specifications computed as `ClassBuilder` would compute them.
4. Fill in the classes, then make the pools, the `Smalltalk` dictionary and the symbol table. Hashed collections are filled the way their Smalltalk code would fill them.
5. Make the singletons the VM needs before any Smalltalk runs: `Processor`, the memory manager and the corpse (`DeadObject current`).
6. Count the references, then compile all methods of the base package with the built-in compiler.
   - The compiler would normally ask Smalltalk for Symbols, bindings, instance variable names and large literals. While the kernel is being built, `KernelBuilder` answers these questions itself through the `CompilerServices` interface.
   - Methods with `##( … )` can't be compiled yet, because their expressions need Smalltalk to run. They are put aside.
7. Make the first Process. Its single frame evaluates the start-up expression `BootSessionManager bootstrap: '<image path>' folders: #( … ) skipTests: …`, which passes the folders and the option on to Smalltalk.

**d. Start the interpreter on the kernel** (`KernelBuilder::Start`):
1. `Interpreter::InitializeAfterLoad` starts the VM as it would after loading a saved image.
2. The VM makes the guard block. Every call that C++ makes into Smalltalk from now on goes through it. It catches `Error` and `Warning` and gives the failure back to C++, because nothing else can handle exceptions yet.
3. It compiles the methods that were put aside. Each `##( )` expression is evaluated in Smalltalk.
4. It runs the steps that `SessionManager>>basicPrimaryStartup` would run first: `VMLibrary default onStartup` and `ExternalLibrary onStartup`.
5. It runs the class-side `initialize` of every base class, by depth in the hierarchy. Right after `Character initialize` it runs `Character onStartup`, as later methods need its tables.
   - An `initialize` that fails is retried after the others, for as long as each round has fewer failures.
6. It compiles anything still put aside.

C++ drives this step, though the code that runs in it is Smalltalk, for these reasons:
- The first Process can't start without it. `BootSessionManager class>>bootstrap:folders:skipTests:` goes into `SessionManager>>onStartup:`, which needs the class variables that the `initialize` methods set.
- The errors must be reported. Until the base classes are initialized, Smalltalk has no standard streams and no way to report an unhandled error, and a `Warning` would open a dialog. Only `on:do:` works, so the guard catches each failure, and C++ reports it as an error of the boot.
- C++ sets the order: the libraries first, the initializers by depth with retries, `Character onStartup` in between, and the methods put aside when they can compile.
- The compiler can't ask Smalltalk for Symbols and bindings yet, so `KernelBuilder` answers it until `Start` ends.

So the session starts on a kernel in the same state as a saved image, and `BootSessionManager` needs no special start-up code.

**e. Check for errors.** Reader errors, failed steps and methods that still don't compile are all errors of the boot.
- The boot goes no further than the step with the first error, and reports only that one: `Bootstrap::Fail` writes `Boot failed:` and the error to the standard output and to `Dolphin.errors`, deletes any image (with its `.sml` and `.chg`) that an earlier boot left, and answers the exit code 1.
- Otherwise `vm.RunKernel()` runs the first Process, and Smalltalk takes over.

## 2. The Smalltalk part: from the kernel to the product image

**a. The session starts.** The first Process sends `BootSessionManager class>>bootstrap:folders:skipTests:`.
- It keeps the folders and the option in `ProductBuilder`, which reads the product from them, during the boot and in the booted image.
- It sets `SessionManager initialized: false` and sends `onStartup:`, so the session starts like that of a saved image: libraries, input state, `Delay`, the memory manager's processes and the standard streams.
- `openSources` deletes any old `Dolphin.sml` or `Dolphin.chg`. Until the end of the boot, each method keeps its source as a String.
- `main` files in `Image\Bootstrap.st`.

**b. `Image\Bootstrap.st` runs:**
1. It makes the installation folder the current folder.
2. `Package manager` makes the base package from the classes and globals the VM made.
3. `ProductBuilder new completeBase` adds what C++ left to Smalltalk: method categories, class categories and protocols.
4. It installs `Dolphin Products.pax`, then runs `DolphinProduct build`. This is the one-pass build of all the other packages.
   - `ProductBuilder` registers the packages, declares their globals and defines their pools and classes.
   - It then compiles all their methods. Methods with `##(` or an external call wait for their package's turn.
   - It initializes the packages in load order, each after its prerequisites: the class-side `initialize` methods, then the package's `boot` method.
   - `SourceManager>>compressSources` writes the source Strings to `Dolphin.sml`, and saves the image.
5. It runs `ensureDefined` on all external structures, then installs the session manager of the booted image (`BootSessionManager>>installSessionManager`):
   - the application's, if the folders that the command line names, other than those of the runtime and the IDE, define one (a runtime session manager without subclasses, such as a subclass of `RuntimeSessionManager` or `ConsoleSessionManager`);
   - else a `DevelopmentSessionManager`, if the IDE is in the image.
   - Without either, or with more than one application, the boot fails.
   - The installation swaps the identities of the two session managers (`SessionManager class>>current:`), so `installSessionManager` answers the boot session, which is no longer the current one. The rest of the script runs in a handler that hands its errors to it.
6. It sets `SessionManager initialized: true` and marks all packages as base.
7. It saves the image with `primSnapshot:`, writes `Boot completed` and quits with exit code 0.

**c. The first error ends the boot** (`BootSessionManager>>failBoot:`): an unhandled exception (an `Error` or a `Warning`, resumable or not), or a method or chunk of `Bootstrap.st` that doesn't compile (an unhandled `CompilerErrorNotification`). The session writes `Boot failed:` and the error to the standard output and to `Dolphin.errors`, with the stack for an exception. It deletes the image that `compressSources` may have saved, or that an earlier boot left, with its source files, and quits with the exit code 1. Other notifications, such as compiler warnings, are written to the standard output and the boot goes on.

## 3. The calls between the two halves

**C++ calls Smalltalk while the kernel starts:**
- The guard (`KernelBuilder::Guarded`) evaluates the `##( )` expressions, `RunStep`, and the class `initialize` methods.
- The compiler's questions keep going to `KernelBuilder` (`CompilerServices`) until `Start` ends. Only the evaluation of compile-time expressions goes to Smalltalk.

**Smalltalk calls the VM while the product loads:**
- **Reading the sources.** `ProductBuilder>>readProduct` calls `VMLibrary>>readProduct:folders:skipTests:`, an external call to the export `ReadProduct` in [BootstrapExports.cpp](../src/Api/BootstrapExports.cpp).
  - That runs the same C++ `ProductReader` again, over the whole product this time, from the folders that the boot kept.
  - `ProductObjects` turns the descriptions into nested Arrays for Smalltalk.
  - So the C++ reader is the only parser of the source files; Smalltalk only turns its output into packages.
- **Compiling.** `ProductBuilder` compiles each method through the compiler built into the VM (`CompilerLibrary`, the export `CompileForClass`).
  - By now no services are set, so the compiler sends its questions to Smalltalk as usual (`Symbol intern:`, `fullBindingFor:`, ...). The compiler calls back into Smalltalk for each method it compiles.

In short, C++ builds the base package's objects and compiles its methods. Smalltalk then initializes those classes when C++ asks it to, and builds everything above the base package. It uses the VM as a library for reading the sources and for compiling.
