# Scintilla and Lexilla

[Scintilla](https://www.scintilla.org/) is the source code editing control behind Dolphin's workspaces and other text views (`ScintillaView`, in the `Dolphin Scintilla View` package). Its lexers are in a separate library, [Lexilla](https://www.scintilla.org/Lexilla.html). Dolphin styles Smalltalk code itself (the `#container` lexer, through a `ScintillaStyler`), and uses Lexilla's lexers only for other languages (`ScintillaView>>lexer:`) and for its `#null` lexer, which turns styling off.

| | |
|---|---|
| Versions | Scintilla 5.5.9 (25 February 2026), Lexilla 5.5.5 (31 October 2026) |
| Source | `scintilla559.zip` from https://www.scintilla.org/ScintillaDownload.html (SHA-256 `0e327d565bb0eb25091fb822403666ac113169b7559b876dd23f77c1407496f8`) and `lexilla555.zip` from https://www.scintilla.org/LexillaDownload.html (SHA-256 `713ada097b7da0594638e2c5723d8dea486653c23ec2e0c12631df7e5b7f0991`) |
| Licence | Historical Permission Notice and Disclaimer (MIT-like), see `Scintilla-License.txt` and `Lexilla-License.txt` |
| Built as | Two DLLs for x64 Windows, copied into `bin\` by the `Dolphin` project's build |

## Files

| File | Contents |
|---|---|
| `Scintilla.dll` | The editing control. Loading it registers the `Scintilla` window class; the image calls it through `ScintillaLibrary` (`Scintilla_DirectFunction`). |
| `Lexilla.dll` | The lexers. The image calls it through `LexillaLibrary` (`CreateLexer`, `GetLexerCount`, `GetLexerName`). |
| `BuildScintilla.ps1` | Builds both DLLs from the source releases, with the Build Tools' compiler. |
| `Scintilla-License.txt`, `Lexilla-License.txt` | The licences. |

Scintilla's interface definition, `Scintilla.iface`, is in the Scintilla package (`Smalltalk\Dolphin\MVP\Views\Scintilla\`), because the image generates code from it (below).

## Rebuilding

Download the two source zips and run, from PowerShell:

    src\ThirdParty\Scintilla\BuildScintilla.ps1 <scintilla zip> <lexilla zip>

The script finds the Build Tools for Visual Studio 2026 with `vswhere`, unpacks both releases side by side into a temporary folder (Lexilla's build needs Scintilla's headers at `..\..\scintilla`), builds them with their own nmake makefiles (`win32\scintilla.mak`, `src\lexilla.mak`: optimised, C runtime linked statically, so the DLLs depend on nothing else), and replaces the DLLs and licences here and `Scintilla.iface` in the package. It takes about a minute. Then rebuild `Dolphin.slnx` to copy the DLLs into `bin\`.

## Updating the image

`ScintillaView`'s interface methods (category `**auto generated**`) and the `ScintillaConstants` pool are generated from `Scintilla.iface` by `ScintillaViewGenerator` (package `Scintilla View Generator`, in `Smalltalk\Dolphin\IDE\Tools\`). After a new Scintilla release:

1. In an image running the new DLLs, set `RBSourceFormatter spaceAfterReturn: false` (the `.cls` files use `^self`), then run `ScintillaViewGenerator new previewChanges: false; parseFile: 'Smalltalk\Dolphin\MVP\Views\Scintilla\Scintilla.iface'`. It reports new parameter types it doesn't know (add them to `ScintillaTypeRef class>>resetTypeMap`).
2. It rebuilds the `ScintillaConstants` pool by running `defineConstantsPool` *before* it compiles the new version of that method, so run `ScintillaViewGenerator new defineConstantsPool` once more afterwards.
3. File out only what changed, with `SourceManager default fileOut:` on `ScintillaView`, `ScintillaLibrary`, `ScintillaViewGenerator` and `ScintillaConstants` (don't save the whole package). A class file-out includes the methods other packages add to the class (loose methods, e.g. `publishedAspects` from Development System and those in `Dolphin Scintilla View (Deprecated)`): remove those from the `.cls` again, and put the spaces back into the `guid:` line, `( GUID fromString: '…' )`.
4. Read Scintilla's release notes for changed behaviour the interface definition doesn't show. For example, the lengths of `SCI_GETTEXT`, `SCI_GETSELTEXT` and `SCI_GETCURLINE` don't count the terminating NUL.
5. Reboot the image and run the Scintilla, workspace and browser tests.
