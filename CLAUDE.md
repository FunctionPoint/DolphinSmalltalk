# CLAUDE.md

Dolphin Smalltalk **7.5**: a Windows-only (x64) Smalltalk IDE, kept as a standalone source tree. It holds two things:

1. **The VM**: a C++20 solution, `Dolphin.slnx`, in the root folder, with the sources in `src/`.
2. **The image sources**: Smalltalk packages in `Smalltalk/`, from which the VM builds the product image `Image\Dolphin.img`.

**This file describes only how things are now.** Don't add history to it (old names, dates, what something replaced). The same goes for comments in the sources.

**No dependencies on version control, CI services or downloads.** The VM is always built from source, and the build fetches nothing. Nothing depends on the folder's name or location, but after moving it, rebuild and rerun the task "Generate IntelliSense compile commands", as some generated files hold absolute paths. Neighbouring folders in `..\` are separate checkouts and the user's backups, not part of this project.

## Layout

| Path | Contents |
|---|---|
| `bin/` | Build output only: `Dolphin.exe` (with the VM and the Smalltalk compiler built in), `DolphinDR.dll` (the IDE's icons), their `.pdb` files, and the third-party `Scintilla.dll`, `Lexilla.dll` and `WebView2Loader.dll`. Safe to delete |
| `src/` | The C++ sources, in subfolders by subject. `src/README.md` describes each folder. Intermediate files go to `src/obj/` |
| `Smalltalk/` | Only Smalltalk: packages, and the data files that they use. The product image holds every package in it: the base package, which has no `.pax` but is the folder `Dolphin\Base\`, and every `.pax` in the folder and its subfolders, tests included. `Dolphin/` (the runtime: what an application needs, with the third-party STON and Burning River's ExternalProcess), `IDE/` (the development system, with the Refactoring Browser and SUnit), `Samples/`, and `Contributions/` (the other third-party packages). No runtime package needs one of the IDE. Test packages are in folders called `Tests`, next to what they test. Keep C++ and build tooling out of it |
| `Resources/` | Files that the image opens by path while it runs (`LintRules.xml`, pictures, the image save sound), and test data |
| `Image/` | The image, and the scripts that build and test it |
| `doc/` | Documentation for users: `BootStrap.md` (how the image is built from the sources; keep it in step with `src\Bootstrap\` and `Image\Bootstrap.st`), `Deploy.md` (booting an application's image from its folders), `Databases.md` (keep it in step with `DBConnection`), `Prerequisites.md` and `VisualStudio.md` |
| Root | `Dolphin.slnx`, `Dolphin.vcxproj`, `DevRes.vcxproj`, `Dolphin.props`, `Dolphin.targets`, `Dolphin.natvis`, and the scripts `Build.cmd`, `Clean.cmd`, `BootImage.cmd`, `TestImage.cmd`, `Start.cmd`, `Install.cmd`, `Prerequisites.cmd`, `Probe.cmd` (with `Probe.st`), `Deploy.cmd` and `ZipIt.cmd`. `Welcome.st` is a workspace of examples for users |

Generated files, not to be edited by hand: `bin\`, `deploy\` (a copy of the VM, the image, `Resources\` and `Smalltalk\` that `Deploy.cmd` makes, which starts by double-clicking `Dolphin.exe`), `src\obj\`, `Image\Dolphin.*`, `Image\Notepad.*` (the image that `Image\DeployNotepad.cmd` boots), `Image\*.errors`, `Image\RegressionTests.xml`, `Image\Package backups\` (the copies that `PackageBackup` makes of a package's files before it is saved), `Image\*.stdout.log`/`.stderr.log`, `.vscode\compile_commands.*.json`, and in `src\COM\` the MIDL output (`ActiveXHost_h.h`, `ActiveXHost_i.c`, `ActiveXHost.tlb`). The binaries in `src\ThirdParty\` are sources that ship with the tree.

`.gitignore` lists the generated files; keep it in step when the build writes something new. `.gitattributes` stores every file byte for byte (`* -text`) and marks the binary types; add a new binary type there.

## Build, boot and test

The standard setup is VS Code with the Build Tools for Visual Studio 2026. The scripts and VS Code tasks use only the Build Tools (`vswhere -products Microsoft.VisualStudio.Product.BuildTools`), never the compiler of Visual Studio, which is an optional extra that can be uninstalled (`doc\VisualStudio.md`). `Prerequisites.cmd` checks for what `doc\Prerequisites.md` lists, so keep the two in step. `Install.cmd` installs what is missing, after asking. It finds that out by looking for the names that `Prerequisites.cmd` prints after `[MISSING]`, so change a name in both. The C++ workload of the Build Tools leaves out ATL, which the VM needs.

1. **Build the VM**: `Build.cmd`, which takes no arguments and builds Release incrementally. `Clean.cmd` deletes the build output of all configurations and `deploy\`, so that the next build is a complete one. For other builds call `.vscode\Build.cmd`, which finds MSBuild with `vswhere` and passes its arguments on: `.vscode\Build.cmd Dolphin.slnx /m "/p:Configuration=VM Debug" /p:Platform=x64`. The VS Code tasks use it too.
2. **Boot the image**: `BootImage.cmd <nul` (without `<nul` it waits for a key after a failure). It calls `Image\BootImage.cmd`. It takes under a minute with a Release VM and writes `Image\Dolphin.img`. Errors go to the standard output and to `Image\Dolphin.errors`.
3. **Test**: `TestImage.cmd`, which calls `Image\TestImage.cmd`. The exit code is the number of failures plus errors; the output is in `Image\Dolphin.errors`, the JUnit results in `Image\RegressionTests.xml`. **Ask the user before running the full suite.** Prefer running the test classes concerned in a probe.

`Image\BootAndTestImage.cmd` does steps 2 and 3.

**Configurations**
- `Release` is for normal use.
- `Debug` is for stepping through the code. It is too slow for anything else.
- `VM Debug` is optimised but keeps the assertions: use it for boots and test runs with checks.
- `DEBUG_CHECK_MEMORY`, a commented-out define in `pch.h`, adds the most expensive memory checks to a Debug build. Enable it after changing primitives or code that handles memory or reference counts.

**`bin\` holds whatever was built last**, and a build that finds nothing to recompile doesn't relink. So after a change to Debug-only code, a Release build can leave the Debug `Dolphin.exe` in place. The Debug executable imports `ucrtbased.dll`; to force the link, delete `bin\Dolphin.exe` first, or run `Clean.cmd`.

After changing project settings or adding source files, rerun the task "Generate IntelliSense compile commands" (`.vscode/GenerateCompileCommands.ps1`, PowerShell 7). Headers aren't in the compile commands: `.vscode/c_cpp_properties.json` has the fallback settings for them, so keep it in step with `Dolphin.props` and `Dolphin.vcxproj`.

`ZipIt.cmd` zips the tree without the generated files, but includes `Image\TestSettings.cmd`, which holds passwords. Delete that from a zip that is given to others.

### How the boot works

- `bin\Dolphin.exe -bootstrap [image] [folder ...] [-notests]` builds the image from the sources alone, by default `Image\Dolphin.img`; `Image\BootImage.cmd` calls it. The VM reads the sources of the product (`src\Bootstrap\`) and makes the kernel in an empty object memory: the classes, pools, Symbols and compiled methods of the base package, and the singletons that the VM needs to start (`KernelBuilder`). It runs the class-side `initialize` methods of the base classes, and then starts a session in it (`BootSessionManager class>>bootstrap:folders:skipTests:`), whose main process files in `Image\Bootstrap.st`. That script makes the root the current folder, gives the base package its categories and protocols (`ProductBuilder>>completeBase`), loads the package `Dolphin Products`, and builds all the other packages in one pass. Then it installs the session manager of the booted image (`BootSessionManager>>installSessionManager`), sets `SessionManager initialized: true` and saves the image. Until then there are no source files: the methods keep their source as Strings, and `SourceManager>>compressSources` writes `Dolphin.sml` at the end.
- The folders: each `folder`, relative to the root or absolute, adds every package in it and its subfolders, and `Smalltalk\Dolphin` is always one of them. Without folders, the product is the whole folder `Smalltalk`. `-notests` leaves out every folder called `Tests`; a boot from fewer folders than `Smalltalk` needs it, as the test packages need the IDE and the samples. `ProductBuilder class>>folders` keeps the folders in the image, which reads the product from them again later.
- The session manager of the booted image: the application's, if the folders other than `Smalltalk\Dolphin` and `Smalltalk\IDE` define one (a runtime session manager without subclasses, whose `main` starts the application), else `DevelopmentSessionManager`. Without either, or with more than one application, the boot fails and leaves no image. `doc\Deploy.md` describes this for users.
- The errors of a boot (of the reader, an `initialize` that fails, a method that doesn't compile) go to the standard output and to the image's `.errors` file, and the exit code is their number.
- The load order: the base package first, then the `.pax` files sorted by path, but each package after its prerequisites (`ProductReader`). A method may belong to one package only: the reader reports a method that two packages define.
- The one-pass build: `ProductBuilder` takes the sources from the VM's reader (the export `ReadProduct`), defines all pools and classes, compiles all methods, and then initializes the packages in load order, each after its prerequisites. Methods whose source has `##(` or an external call are compiled at their package's turn, because they depend on what earlier packages initialized. Loading a package in the IDE still goes through `Package`, one package at a time.
- A change to any package, the base package included, takes effect with the next boot. What the boot stores in the image, such as the product's name, changes only with a new boot.
- `bin\Dolphin.exe -bootcheck [folder ...] [-notests]` reads the sources of the product with the VM's reader (`src\Bootstrap\`) and writes a line for each package and each error to the standard output (redirect it: `Dolphin.exe` is a GUI program). The exit code is the number of errors. The reader accepts only the forms that the image writes, so every method needs its line in the method categories, the forward definitions in a `.pax` must match the class files, and a package's name must be that of its `.pax`. `-kernelcheck` makes and starts the kernel, and writes a line for each of its classes, methods, globals and constants.

### Probes: trying out Smalltalk without a boot

`Probe.cmd script.st [timeoutSeconds]` runs a script on a copy of `Dolphin.img` and prints what the script writes to the global `Probe` (a stream), with compile errors and unhandled errors. The image always quits. Exit code: 0 if every chunk ran, 1 if any failed, 98 on timeout (300 s by default), 99 if the harness failed, 3 for a failed assertion in a Debug VM.

- A chunk is compiled before it runs, so load a package in one chunk and use its classes in the next: `Package manager install: 'Smalltalk\…\X.pax'`.
- A bare `!` anywhere in a chunk, even in a comment, ends the chunk.
- For files in the source tree use `FileLocator installRelative`, not `imageRelative`, which is `Image\`.
- Don't use `-f script.st` directly: with `-q` a script that doesn't compile reports nothing and never quits.

### Tests

- Changes should come with SUnit tests. A new test package is in the image with the next boot, as is every package. The regression run leaves out the tests of `Known Failing Tests` and `Long Running Tests` (`SmalltalkSystem>>regressionTestSuite`); run those from the IDE.
- About 220 tests are skipped, most of them for databases that aren't installed. `skipIfCiBuild` skips only when the environment variable `CI` is set.
- Run the suite with the Windows session unlocked: a locked session denies the clipboard to every program.
- The Debug VM checks all references after each compaction, so use Release for the full suite.
- **Database tests** take their user names and passwords from environment variables, which the scripts set by calling `Image\TestSettings.cmd` (ignored by git). Copy it from `TestSettings.example.cmd`, which never holds a password, and keep the two in step. A database without a password is skipped; Access and LocalDB need none. The server is deliberately not a setting, as the tests drop the database `Northwind`. The `sql_mode` that the MySQL tests need is set for each connection, not for the server.
- `CompilerErrorTest`, `FormatterTest`, `ParserTest`, `SmalltalkParserTest` and `SmalltalkParserErrorTest` turn off `spaceInsideBrackets` and `spaceAfterReturn` of `RBSourceFormatter` in `setUp`, and restore them. A test that compares formatted code must not depend on the user's settings.

## File formats and text

- **All text files have CRLF line endings**, except the third-party files in `src/ThirdParty/` (its `README.md` files and `.ps1` scripts are Dolphin's own, so CRLF) and the test data `Smalltalk/Dolphin/Tests/*.txt`, and `Northwind.sql` and `NorthwindMySql.sql` in `Smalltalk/Dolphin/Database/Tests/`, which are LF. The image finds method source by byte position, so changed line endings corrupt it.
- **Don't edit files with `sed -i`**: on this machine it turns CRLF into LF. Use the Edit tool, or Python in binary mode.
- `.pax` is a package definition, `.cls` holds one class in chunk format (statements end with `!`), and `.st` is a script. They start with a UTF-8 BOM. A package is always saved as a `.pax` with a file for each class; `.pac` files are refused.
- The C++ sources are UTF-8, with or without a BOM (`/utf-8`).

### Smalltalk formatting

Use the layout of Dolphin's in-image formatter, with these house rules:

- **A space inside brackets**: text inside parentheses and square brackets has a space on each side when it is on the same line: `( a + b )`, `[ :each | each ]`, `#( 1 2 )`, `##( … )`. Not in empty `()`/`[]`, braces, strings, comments or character literals such as `$(`. The formatter does this (`spaceInsideBrackets`). It applies to `.cls` files and to the scripts outside `Smalltalk/`, not to `.pax` files.
- **A space after the return operator**: `^ self`. The formatter does this (`spaceAfterReturn`). It applies to the scripts outside `Smalltalk/` and, of the `.cls` files, to the three formatter classes.
- Leave six classes as they are, because tests address their source by character position: `RefactoryTestDataApp`, `LintRuleTest`, `TransformationRuleTest`, `BasicLintRuleTest`, `RBReadBeforeWrittenTester` and `DolphinCompilerTestMethods`.

## C++ rules

**Compiler and project**
- Only Visual Studio 2026 is supported (toolset v145, `_MSC_VER` 1950 or later), and only x64. `Common/CompilerVersion.h` is the one place that checks this; write no such checks elsewhere.
- `Dolphin.vcxproj` builds `Dolphin.exe` from all the sources, `DevRes.vcxproj` builds `DolphinDR.dll`, which stays a separate DLL. Add a new source to `Dolphin.vcxproj` and its `.filters`, and a new folder to `DolphinIncludeDirs` in `Dolphin.props`.
- The version is set by hand: `DolphinVersionTag` in `Dolphin.targets`. So are the copyright notices, one `DolphinCopyrightNotice` item for each holder. The version resource holds them on one line, separated by `; `, and `VersionInfo>>legalCopyrights` splits them again for the About box (`DolphinAboutBox`) and the boot banner.
- A full rebuild has no warnings; keep it that way. Don't use `/RTCc`, `std::locale::empty()`, or a backslash at the end of a `//` comment.
- After converting a type between struct and class, a Release build may fail with an internal compiler error (C1001, LNK1000) until it is rebuilt from scratch.
- `_DEBUG` is the only build switch, besides `DEBUG_CHECK_MEMORY`. Write `#ifdef _DEBUG` or `#ifndef _DEBUG`; use `defined()` only for combined conditions. Never test `DEBUG` or `NDEBUG`.
- The `APSTUDIO_…` and `AFX_…` conditionals in the resource files belong to Visual Studio's resource editor; leave them.

**Files and includes**
- File names are PascalCase with full words, without underscores, and with lower case extensions. Only letter abbreviations stay short (`Vm`, `Rc`, `Ote`, `St`, ...). A header that holds one class is named after it, and so is its `.cpp` file. No header may share a name with a system header or with another header, whatever the case, and no two compiled sources may share a stem.
- A class's `.cpp` files sit next to its header. If there are several, they are named after the class (`InterpreterProcess.cpp`). Small declarations that others share get a header of their own.
- Include headers by bare name, never with a path.
- A header starts with `#pragma once`, a blank line and its file comment; then all local includes (`"..."`), a blank line, the system includes (`<...>`), and the declarations. A `.cpp` file starts with its file comment, then the includes in the same order, with `pch.h` first and then the common header: `Ist.h` for the VM, `Environment.h` and `VmApi.h` for the compiler. The compiler ignores anything before `#include "pch.h"`.
- A header is self-contained: it compiles after `pch.h` and the common header. Use a forward declaration to break a circle, or for a heavy class of which only the name is needed. The names of the object types (`ProcessOte`, ...) come from `ObjectModel/OteTypes.h`; add new ones there.
- `pch.h` holds only what the VM and the compiler share, and neither it nor `Environment.h` may depend on the VM.
- Exceptions to the include order: `pch.h`, `Environment.h`, `ActiveXHost.h`, `Ote.h` and `FfiCall.cpp` (which has no precompiled header). `RcVm.h`, `RcCompiler.h` and `RcDevRes.h` have no `#pragma once`.

**Names**
- All functions are PascalCase; variables, parameters and lambdas are camelCase; data members of a class are `m_…`, those of a struct have no prefix.
- A getter has no `Get` (`ote->Size()`), a setter is `SetX`, a yes/no getter starts with `Is` or `Has`. Keep `Get` where the name would clash with a class (`Process::GetOverlappedCall()`), for a lookup with an argument, and in names of primitives and of Windows and COM functions.
- Keep names that others look for: what the language or library calls (`lock`, `overflow`, `get`, `wWinMain`), `tracestream`/`tracestreambuf`, and the exports.
- An abbreviation of two or more letters is written as a word: `SendVmInterrupt`, `NewBstr`, `Vtable`. Exceptions are names of Windows and other libraries, the exports, macros, resource IDs, and the entries for the image's classes (`Pointers.ClassDWORD`).
- After renaming a free function, check that a member of the same name doesn't hide it in its callers.
- Don't give a function a name that Windows defines as a macro (`Yield`, `GetMessage`, `min`, ...).
- `Ote` is an object table entry, `TypedOte<T>` one whose object is a `T`. Variables are `ote` or `…Ote`.
- Macros and resource IDs are in capitals with underscores. The icon IDs in `DevRes/DevRes.rc` (`OBJECT.ICO`) and the numbers of all resource IDs must not change, because the image uses them. `IDD_BLANK` and `IDD_BACKTRACE` look unused, but the image creates them by number. String IDs must stay in separate blocks of 16 for `Vm.rc` and `Compiler.rc`.

**Design**
- A type with member functions is a class; plain data is a struct, without functions.
- Members are in this order: public, protected, private, each once. Within a section: nested types and constants, methods (constructors first), properties (getters and setters), and in the private section the data members last.
- Function bodies go in the `.cpp` file, however small; link-time code generation inlines them. Exceptions are templates, `constexpr` functions, and hot code that has been measured to need it (`OteRef.h`, `Process::SlotAt`/`FrameAt`/`IndexOf`, which must stay `__forceinline`).
- Write an ordinary class rather than a template when only one instantiation is used. A template used through the primitive table is defined in its `.cpp` file, with an explicit instantiation for each combination. So are `OopQueue` and `NewUninitializedNullTermObject`: another type needs a line there, or the link fails.
- Use `enum class`, without a prefix on the members. The image has its own copies of the codes in `Api/CompilerApi.h` (`SmalltalkParseErrorCodes`), so their numbers must not change.
- The only namespaces are `St` (the layouts of Smalltalk objects) and `ExtCall` (the external call format). A header qualifies their names (`St::Process`); only `.cpp` files have `using namespace`. Always qualify `std::`.
- No calling convention keywords (x64 has only one), no `__declspec( property )`, and no macros where a function will do. Windows' own macros (`CALLBACK`, `WINAPI`) stay where a Windows API declares them.
- Locks are standard C++ (`std::lock_guard`); only `AsyncEvents` has a `CRITICAL_SECTION`. The VM and the compiler use no C++ exceptions.
- Assertions use the standard `assert`. `VERIFY( e )` also evaluates `e` in Release. `ASSERT` and `_ASSERTE` only log a failure.

**Code layout**
- `src/.clang-format` has the settings. With `ColumnLimit: 0` it keeps but doesn't create these, so write them by hand: several base classes go one per line after the colon; an argument list that doesn't fit has the opening bracket at the end of the line, one argument per line, one indent deeper, and ` )` after the last.
- A continuation line is one indent deeper than the line it continues, never more, and never aligned with spaces. clang-format can't keep that for a break nested in a continued expression, a chain of ternaries or a break after an operator inside an argument list, so break only at the outermost level, between arguments, or use a local variable or an `if`. Put an operator at the end of the line, except `?`, `:` and `<<`, which start the next. A `<<` chain over several lines has the stream alone on its first line, and each line after it starts with `<<`.
- The formatter removes braces, so a macro that acts as a statement needs `do { … } while( 0 )`.
- New comments wrap at 80 columns, counting a tab as 4. Leave existing comments as they are.

**Performance**
- `#pragma auto_inline( off )` in some hot sources keeps the functions *defined below it* from being inlined into their callers. Keep small hot functions above it (in `ObjectMemory.cpp` and `ObjectMemoryAllocation.cpp`), and keep the pragma out of `ObjectHeap.cpp`, `ObjectTable.cpp`, `FixedSizePool.cpp` and `OtePool.cpp`. `OtePools::NewUint64` and `Context::New` are marked `__declspec( noinline )` on purpose.
- The bytecode loop is very sensitive to small changes. Benchmark every change to it, and look at the disassembly if it got slower. Constants of more than 32 bits in it take up CPU registers and slow every instruction down. One loop's time also depends on the layout of its method, so time it in many layouts. `/QIntel-jcc-erratum` is on because code placement otherwise changes the speed by up to 20%.
- If benchmarks change though the code didn't, suspect the placement of data. `Interpreter::m_registers` is aligned to a cache line for that reason.

## VM architecture

`wWinMain` (`App/main.cpp`) creates a `DolphinApp`, which opens the image with `ImageFile` and loads and runs it with `VirtualMachine`.

- **`VirtualMachine`** is an object, one per process. It owns the parts that are objects: `FaultHandler`, `VmTimer`, `InputSampler`, `FinalizationQueues`, `WindowBridge`, `CharacterMaps`, `AsyncEvents` and `CallIn`. Code that can't be handed the VM uses `VirtualMachine::Current()`.
- **`Interpreter` and `ObjectMemory`** are static classes, and so are the classes that hold parts of them: `MethodCache`, `ProcessScheduler`, `ExecutionTrace`, `VmInterrupts`, `StackResult` and `ExternalCalls`; `ObjectTable`, `ObjectHeap`, `ZeroCountTable`, `GarbageCollector`, `ObjectQueries`, `OtePools`, `ConstantSpace` and `MemoryChecker`.
- `Diagnostics`, `CrashDump`, `ErrorReport`, `FatalExit` and `ModuleInfo` are static because they have no state, or must work when there is no VM.
- **Primitives** are static functions of type `Primitive::Function`, in classes in `Primitives/`, listed in `PrimitivesTable.cpp`. A failing primitive answers `Primitive::Failure( code )`. A templated primitive takes its operation as a value. Only the primitives that need the interpreter's private state are in `Interpreter`.
- **The compiler** (`Compiler/`) includes no VM header. It calls the VM through class `VmApi`, sees objects through `Api/ObjectLayouts.h`, and is called through `Api/CompilerApi.h`. When it needs another well-known object, add it to `WellKnown` in `VmApi.h`. A change to the layout of `VmPointers` fails the build until `WellKnown` is updated.
- **Exports**: the image calls the VM as an external library (`VMLibrary`, `CompilerLibrary`). `Api/Vm.def` lists every export with its symbol; keep the names. A C++ function is named there by its decorated name, so a changed signature fails the link until you update it (look it up in the map file). ICU's character functions are forwarded there to Windows' `icu.dll`.
- **Scintilla, Lexilla, libffi and the WebView2 loader** are in `src/ThirdParty/`. Each has a README and a script that rebuilds or updates it by hand.
- `Dolphin.natvis` names the VM's types and members, and the build doesn't check it: change it with them.

### Objects and memory

- **Oops are 8 bytes.** An Oop is a SmallInteger (63 bits, with the lowest bit of the Oop set) or the byte offset of an entry in the object table from `OopBase`. Convert with `ToOop` and `FromOop` (`Common/OteRef.h`), and hold a reference in an object as `OteRef<T>`. Never `reinterpret_cast` between an Oop and a pointer, and never cut one to 32 bits. The size in bytes of a number of elements that comes from the image can overflow 64 bits: use `ObjectMemory::SizeOfElements`, or compare numbers of elements. `IntegerObjectOf` asserts that its value is in range. Method headers, block info, instance specifications and packed bytecodes use only the lower 32 bits of theirs. Don't pass objects through C variable arguments.
- **An object table entry (`Ote`) is 32 bytes**, with a size of 8 bytes, of which the top bit marks an immutable object. Keep the table's size a multiple of `ObjectTable::GrowthEntries`. The maximum is `ObjectTable::MaxSizeLimit` (2^30, or 1,073,741,824 entries), which `Boot.st` also uses.
- **Addresses are above 4 GB.** `Dolphin.exe` is large address aware with a randomized base, so that an address cut to 32 bits fails at once; keep both options.
- **No object holds a raw address inside another object.** A place in a Process's stack is stored as its one-based index: use `Process::SlotAt`, `FrameAt` and `IndexOf`. An index doesn't say which stack it is in, so before trusting a context's frame index, check that the frame there has that context as its environment.
- **One object holds at most 2 GB** (`Ote::MaxSize`). More raises an `OutOfMemoryError` in the image.
- **The zero count table (ZCT)** holds objects with no references but the stack's. `ZeroCountTable::Add`, and so `StackResult`'s functions and `Registers::PushNewObject`, may reconcile it, which frees objects that are no longer on the stack. So after storing a result over the receiver's stack slot, don't use the receiver again: finish with it first, or count it up. The arguments are safe. Push a new object with `PushNewObject`, not `Push`, or it leaks until the next collection. `DEBUG_CHECK_MEMORY` shows such mistakes at once.
- **8-byte objects** made by the VM come from the pool `OtePools::Qwords`. They can't be resized; make one that must grow with `LargeInteger::NewWithLimbs`. `Spaces` has 7 values and room for one more.
- **The collector uses several threads** when the object table is large. While `ObjectMarker` runs, read and write an entry's flags only through `std::atomic_ref`. Code in the parallel batches may not create objects, count references or touch the free list. Marking and freeing use explicit stacks, not recursion, so that long chains of objects can't overflow the C stack.
- **The constant space** is the PE section `VM`, made read-only after loading. It must stay page-aligned and a whole number of pages long (`ConstantSpaceSize`), and hold nothing else. Check the map file after changing it.
- **Floats and SmallIntegers**: a Float holds only 53 bits, so never convert a SmallInteger to compare it with a Float. `CompareWithInteger` (`FloatPrimitives.cpp`) compares exactly.
- **LargeInteger digits** are 32 bits, so count them with `LargeInteger::DigitCount`, not `WordSize`, which counts Oops. The arithmetic first tries 64-bit instructions. Test changes on both sides of the limits at 32, 63 and 64 bits (`LargeIntegerTest>>testInt64Boundaries`). A LargeInteger that would fit in a SmallInteger must never reach the image: normalize every result.
- **The identity hash** is 30 bits, rotated left by 14 (`ObjectPrimitives::IdentityHash`). The image's hashed collections are filled with these hashes, so a change to it needs a new boot; the kernel builder hashes with the same functions. The same goes for the hash of SmallIntegers (`IntegerPrimitives::HashMultiply`), which `Integer>>hashMultiply` repeats in Smalltalk.

### Interpreter

- `Interpreter::ByteCodeLoop` (`InterpreterBytecodeLoop.cpp`) works on copies of IP, SP and BP, and stores each change in `m_registers` at once. A `case` that ends with `break` gets new copies; `continue` skips that, and is only for cases that called nothing that changes those registers. If in doubt, use `break`.
- **Access violations are normal.** The VM uses them to commit more memory for process stacks and the object table, so a debugger must not stop on first-chance `0xC0000005`. The environment variable `DOLPHIN_DISABLE_GPF_TRAP` switches the trapping of faults off. `m_bInPrimitive` says whether a fault happened in a primitive, which then fails.
- External calls go through libffi (`FfiCall.cpp`, the only file that includes `ffi.h`). An abandoned call doesn't run destructors, so `ExternalCalls` uses no heap memory. Callbacks and COM vtables enter through `CallInEntries.asm`, the only assembler.
- An overlapped call runs on a thread of its own (`OverlappedCall`, held by `OverlappedCallPtr`). Take over a reference that the caller already holds with the tag `adoptRef`.

### Images

- **Only images of the current format load.** A file starts with a type tag (`IstImageHeader::Tag`). When you change the format or `Ote`'s data members, change the tag and write no converter: boot again, as the VM builds the image from the sources.
- Images are never compressed. `ImageLoader` and `ImageSaver` load and save the objects, `ImageFile` and `ImageFileWriter` handle the files.

### Diagnostics

- `Trace()` is the log stream and `TRACE( … )` the printf-style macro. The text goes to the debugger output. Lock the stream with `tracelock lock( Trace() );`.
- Include `ObjectPrinter.h` in any source that prints an object. Without it `stream << oteMethod` compiles, but prints the address.
- Crash reports are appended to the image's `.ERRORS` file.
- With the environment variable `DOLPHIN_ASSERT_TO_STDERR` set, a Debug VM reports failed assertions on stderr instead of in a box, and a failed `assert` ends it with exit code 3. `Probe.cmd` sets it. For a boot or test run, set it and redirect stderr yourself. `VMTest` causes three CRT assertions on purpose.
- The VM reads no settings from the registry.

## The image

- **Installation folder**: the folder of `Dolphin.exe`, or its parent if that is called `bin` (`SessionManager>>installationDirectory`, for every session manager). `Resources\` and package paths are relative to it: use `FileLocator installRelative`. `FileLocator imageRelative` is the folder of the image. `Package manager install:` and `SourceManager>>fileIn:` resolve relative paths against the current folder, so run scripts from the root.
- **`Dolphin.exe` takes its first argument that doesn't start with `-` or `/` as the image**; without one it opens `Dolphin.img` in the current folder, or else `Image\Dolphin.img`. Every argument after the options is opened in a tool of the IDE.
- **Paths** can be longer than 260 characters, but Windows can't start a program or load a DLL from such a path.
- **Package initialization**: loading a package sends the class-side `initialize` of each of its classes that implements one, in hierarchy order, then `boot` to the class that its `.pax` names with `bootClassName:` (`Package>>initializeAndBoot`). A package without classes names a class for which it has a loose class method `boot`. Packages have no install scripts (the reader reports one); `boot` must not name classes of packages that aren't prerequisites (look them up with `Smalltalk at:`). Uninstall scripts stay. Lagoon removes `boot` methods along with the class-side `initialize` methods.
- **There is one edition**, `DolphinProduct`. The package `Development System` is loaded before `Dolphin IDE Tools` but needs it to work, and can't name that package's classes statically.
- **An application's image** is booted from the runtime and the application's folders, without the IDE (`doc\Deploy.md`). **Lagoon deploys an application as a stripped image** of the development image, run with `bin\Dolphin.exe Image\App.img`. There are no standalone executables, in-process COM servers, binary packages or code signing. To strip without dialogs, set `isUnattended: true` and run the script with `-q -f` on a fresh image, as the process ends. The script must queue the strip (`SessionManager inputState queueDeferredAction: [ ... stripAndSave ]`), or the file-in goes on after the compiler is gone. `Dolphin.exe` is a GUI program, so a command prompt doesn't wait for it unless it is started with `start /wait`, from a batch file or in a pipe.
- **Addresses and handles**: an address is a SmallInteger of more than 32 bits. Use `uintPtrAtOffset:`/`intPtrAtOffset:`, `UINT_PTR` and `ExternalHandle`, never the `dword` versions. Declare pointers to them as `handle*`, `uintptr*` or `lpvoid`. Take a field's offset from its structure (`NMHDR offsetOf: #code`), not a number. The structures have the x64 layout. Windows packs mouse positions and wheel deltas into 16-bit words on x64 too (`lowSWord`, `highSWord`).
- **A failed external call** is reported with `self invalidCall: _failureCode`.
- **View resources**: edit large ones through their STB proxies (`STLInFiler basicNext`, `STLOutFiler`). Saving a live view again changes far more.
- **Scintilla**: `ScintillaView`'s generated methods and `ScintillaConstants` come from `Scintilla.iface` through `ScintillaViewGenerator`. See `src/ThirdParty/Scintilla/README.md` for how to repeat that. Workspaces draw with `#directWriteRetain`, because plain `#directWrite` can show a black text area when the caret blinks.
- **WebView2**: the runtime stops calling all `BrowserProcessExited` handlers once any one of them is removed. Register another one after that, as `WebView2ViewTest>>observeProcessExit` does.
- `InputState>>loopWhile:` tests its condition only after a message or deferred action, so a time limit needs something that wakes it.
- **Databases**: `beginTxn` is read-only, so even `commitTxn` rolls its changes back. By default the PostgreSQL driver cuts long `text` values off; see the class comment of `DBConnection`.
- **Help commands** in the IDE have nothing to open, as there is no help file. The code is still there.
- Before removing a method, search for its senders, not only for selectors that nothing implements: another class may implement the same selector.
- Some test packages outside the product send selectors that nothing implements, on purpose.
- Links to github.com issues in Smalltalk comments are documentation only.
