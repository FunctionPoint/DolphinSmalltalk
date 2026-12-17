# WebView2 loader

`WebView2Loader.dll` is Microsoft's loader for [WebView2](https://learn.microsoft.com/microsoft-edge/webview2/), the Edge browser control behind `WebView2View` (in the `WebView2` package, `Smalltalk\Dolphin\ActiveX\Components\WebView2\`). It isn't the browser: it finds the WebView2 runtime installed on Windows, which updates itself with Edge, and creates the browser environment from it. The image calls it through `WebView2Loader`, an `ExternalLibrary` (`CreateCoreWebView2EnvironmentWithOptions`, `CreateCoreWebView2Environment`, `GetAvailableCoreWebView2BrowserVersionString`, `CompareBrowserVersions`); everything else goes through the runtime's COM interfaces (`ICoreWebView2…`).

| | |
|---|---|
| Version | 1.0.4370.26 |
| Source | The NuGet package `Microsoft.Web.WebView2` 1.0.4370.26, `microsoft.web.webview2.1.0.4370.26.nupkg` from https://www.nuget.org/packages/Microsoft.Web.WebView2/1.0.4370.26 (SHA-256 `1c0dacac84b70109b3fd42f90c53a0ba942abc3a87590d7a4e0ccd86e4a06cf4`), file `build\native\x64\WebView2Loader.dll` (SHA-256 `37996d81f0f3a13e93549f74f722fce25d70b00e93e4a470c34b75d7231bfd1d`) |
| Licence | BSD-style, redistributable, see `LICENSE.txt` |
| Built as | Prebuilt by Microsoft, for x64 Windows; copied into `bin\` by the `Dolphin` project's build |

## Files

| File | Contents |
|---|---|
| `WebView2Loader.dll` | The loader. |
| `UpdateWebView2Loader.ps1` | Replaces the loader and licence with those of another version of the package. |
| `LICENSE.txt` | The package's licence. |

## Updating

The build never downloads anything; the DLL is kept here. To change the version, run from PowerShell:

    src\ThirdParty\WebView2\UpdateWebView2Loader.ps1 -Version <version> [-Sha256 <package SHA-256>]

The script downloads the package from nuget.org (or takes a local one with `-Package <.nupkg file>`), refuses it if `-Sha256` is given and doesn't match, checks that the DLL's file version is the one asked for, replaces `WebView2Loader.dll` and `LICENSE.txt` here, and prints both checksums. Then:

1. Update the table above with the version and the two checksums.
2. Rebuild `Dolphin.slnx` to copy the DLL into `bin\`.
3. Run the tests in the `WebView2 Tests` package.

A newer loader brings no new browser features: those come from the installed runtime. Update it when the `WebView2` package's interface wrappers are regenerated from a newer SDK that needs it.

## The image's wrappers

The `WebView2` package's interface classes match this SDK version, up to `ICoreWebView2_29`. They have a form of their own, which differs from what the type library analyzer generates; the package comment describes it. To add the interfaces of a newer SDK, generate only the new classes from its `WebView2.tlb`, in a copy of the image:

1. Open the type library with `AXTypeLibraryAnalyzer open:`, set `prefix: ''`, `packageName: 'WebView2'` and the generation flags `LowercaseIdentifiers`, `RawMethodsOnly` and `NoTypeLib`.
2. Put every type of the library that already exists in the image into its `aliasMap` (name to global), so that the analyzer uses it rather than regenerating it (and asking whether to move it into the package).
3. Send `basicGenerate` to the analyzer of each `ICoreWebView2…` interface that has no class yet, and of each enum (which adds the constants to `WebView2Constants`).
4. File the new classes out, drop `EventRegistrationToken` and `COREWEBVIEW2_COLOR`, give the classes the package's form (see its comment; event handlers also get `basicRegister:`, `basicUnregister`, `eventName` and `argsClass` from the `add_` methods in `WebView2.idl`), load them into the package, and save the `.pax` and the pool.
5. Reboot the image and run the `WebView2 Tests`.
