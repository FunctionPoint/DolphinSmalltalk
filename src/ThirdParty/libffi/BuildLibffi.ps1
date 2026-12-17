# Builds libffi as a static library for x64 Windows with the Build Tools' compiler, and puts the result next to
# this script: include\ffi.h, include\ffitarget.h, lib\ffi.lib and LICENSE.
#
# Usage: BuildLibffi.ps1 <libffi source folder>
#   The source folder is an unpacked libffi source release, e.g. libffi-3.8.2 from
#   https://github.com/libffi/libffi/releases (libffi-3.8.2.tar.gz).
#
# The library is compiled with /MD and /Zl (no default library names), so it links into both the Release (/MD) and
# the Debug (/MDd) builds of Dolphin.exe.
param(
	[Parameter(Mandatory = $true)][string]$SourceDir
)
$ErrorActionPreference = 'Stop'

$src = (Resolve-Path $SourceDir).Path
$out = $PSScriptRoot

# The version, from configure.ac: AC_INIT([libffi], [3.8.2], ...)
$acInit = Select-String -Path (Join-Path $src 'configure.ac') -Pattern 'AC_INIT\(\[libffi\],\s*\[([0-9.]+)\]' | Select-Object -First 1
if (-not $acInit) { throw "Can't find the libffi version in $src\configure.ac" }
$version = $acInit.Matches[0].Groups[1].Value
$parts = $version.Split('.') + @('0', '0')
$versionNumber = [int]$parts[0] * 10000 + [int]$parts[1] * 100 + [int]$parts[2]
Write-Host "Building libffi $version from $src"

$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
$vs = & $vswhere -latest -products Microsoft.VisualStudio.Product.BuildTools -version '[18.0,19.0)' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (-not $vs) { throw 'The Build Tools for Visual Studio 2026, with the C++ tools, were not found. Run Install.cmd.' }
$vcvars = Join-Path $vs 'VC\Auxiliary\Build\vcvarsall.bat'

$obj = Join-Path ([IO.Path]::GetTempPath()) ("libffi-build-" + [Guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $obj | Out-Null
try {
	# Generate ffi.h from ffi.h.in, with what configure substitutes for x64 Windows
	$ffih = (Get-Content -Raw (Join-Path $src 'include\ffi.h.in')).
	Replace('@VERSION@', $version).
	Replace('@TARGET@', 'X86_WIN64').
	Replace('@HAVE_LONG_DOUBLE@', '0').
	Replace('@FFI_EXEC_TRAMPOLINE_TABLE@', '0').
	Replace('@FFI_VERSION_STRING@', $version).
	Replace('@FFI_VERSION_NUMBER@', "$versionNumber")
	if ($ffih -match '@[A-Z_]+@') { throw "ffi.h.in has a placeholder this script doesn't fill in: $($Matches[0])" }
	Set-Content -Path (Join-Path $obj 'ffi.h') -Value $ffih -NoNewline
	Copy-Item (Join-Path $src 'src\x86\ffitarget.h') $obj
	Copy-Item (Join-Path $out 'fficonfig.h') $obj

	$includes = "/I`"$obj`" /I`"$src\include`" /I`"$src\src\x86`""
	$defines = '/DFFI_STATIC_BUILD /DNDEBUG /D_CRT_SECURE_NO_WARNINGS'
	$sources = 'prep_cif.c', 'types.c', 'raw_api.c', 'java_raw_api.c', 'closures.c', 'tramp.c', 'x86\ffiw64.c' |
		ForEach-Object { "`"$src\src\$_`"" }
	$commands = @(
		"`"$vcvars`" x64 >nul",
		"cd /d `"$obj`"",
		"cl /nologo /c /O2 /MD /Zl /Z7 /GS /W3 $defines $includes $($sources -join ' ')",
		"cl /nologo /EP $defines $includes /Tc `"$src\src\x86\win64_intel.S`" > win64_intel.asm",
		'ml64 /nologo /c /Zi /Fowin64_intel.obj win64_intel.asm',
		'lib /nologo /out:ffi.lib *.obj'
	)
	& cmd /c ($commands -join ' && ')
	if ($LASTEXITCODE -ne 0) { throw "The libffi build failed (exit code $LASTEXITCODE)" }

	New-Item -ItemType Directory -Force -Path (Join-Path $out 'include'), (Join-Path $out 'lib') | Out-Null
	Copy-Item (Join-Path $obj 'ffi.h'), (Join-Path $obj 'ffitarget.h') (Join-Path $out 'include')
	Copy-Item (Join-Path $obj 'ffi.lib') (Join-Path $out 'lib')
	Copy-Item (Join-Path $src 'LICENSE') $out
	Write-Host "Built $out\lib\ffi.lib (libffi $version)"
}
finally {
	Remove-Item -Recurse -Force $obj -ErrorAction SilentlyContinue
}
