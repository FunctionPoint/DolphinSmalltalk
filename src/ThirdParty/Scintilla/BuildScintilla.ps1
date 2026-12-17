# Builds Scintilla.dll and Lexilla.dll for x64 Windows with the Build Tools' compiler, from Scintilla and
# Lexilla source releases, and puts them next to this script with the two licences. Scintilla's interface definition,
# Scintilla.iface, goes into the Scintilla package (Smalltalk\Dolphin\MVP\Views\Scintilla\), where ScintillaViewGenerator
# reads it to generate ScintillaView's interface methods and the ScintillaConstants pool.
#
# Usage: BuildScintilla.ps1 <scintilla zip or folder> <lexilla zip or folder>
#   The zips are the source releases from https://www.scintilla.org/ScintillaDownload.html (e.g. scintilla559.zip)
#   and https://www.scintilla.org/LexillaDownload.html (e.g. lexilla555.zip); a folder is an unpacked release (the
#   folder that holds scintilla\ or lexilla\, or that folder itself).
#
# Both are built with their own nmake makefiles (win32\scintilla.mak and src\lexilla.mak), in Release: optimised,
# with the C runtime linked statically (-MT), so the DLLs need nothing else. The symbol files (.pdb) aren't kept. Lexilla's build needs Scintilla's headers
# at ..\..\scintilla, so the two sources are copied side by side into a temporary folder.
param(
	[Parameter(Mandatory = $true)][string]$Scintilla,
	[Parameter(Mandatory = $true)][string]$Lexilla
)
$ErrorActionPreference = 'Stop'

$out = $PSScriptRoot
$work = Join-Path ([IO.Path]::GetTempPath()) ("scintilla-build-" + [Guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $work | Out-Null

# Unpack a zip, or copy a folder, into $work\<name>
function Copy-Source([string]$From, [string]$Name) {
	$path = (Resolve-Path $From).Path
	$target = Join-Path $work $Name
	if ((Get-Item $path).PSIsContainer) {
		$folder = if (Test-Path (Join-Path $path $Name)) { Join-Path $path $Name } else { $path }
		Copy-Item -Recurse $folder $target
	}
	else {
		$unpacked = Join-Path $work "$Name-zip"
		Expand-Archive -Path $path -DestinationPath $unpacked
		Move-Item (Join-Path $unpacked $Name) $target
	}
	if (-not (Test-Path (Join-Path $target 'version.txt'))) { throw "$From doesn't hold a $Name source release" }
	return $target
}

try {
	$sci = Copy-Source $Scintilla 'scintilla'
	$lex = Copy-Source $Lexilla 'lexilla'
	# version.txt holds the version without dots, e.g. 559 for 5.5.9
	$sciVersion = (Get-Content (Join-Path $sci 'version.txt') -TotalCount 1).Trim().ToCharArray() -join '.'
	$lexVersion = (Get-Content (Join-Path $lex 'version.txt') -TotalCount 1).Trim().ToCharArray() -join '.'
	Write-Host "Building Scintilla $sciVersion and Lexilla $lexVersion"

	$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
	$vs = & $vswhere -latest -products Microsoft.VisualStudio.Product.BuildTools -version '[18.0,19.0)' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
	if (-not $vs) { throw 'The Build Tools for Visual Studio 2026, with the C++ tools, were not found. Run Install.cmd.' }
	$vcvars = Join-Path $vs 'VC\Auxiliary\Build\vcvarsall.bat'

	$commands = @(
		"`"$vcvars`" x64 >nul",
		"cd /d `"$sci\win32`"",
		'nmake /nologo QUIET=1 -f scintilla.mak',
		"cd /d `"$lex\src`"",
		'nmake /nologo QUIET=1 -f lexilla.mak'
	)
	& cmd /c ($commands -join ' && ')
	if ($LASTEXITCODE -ne 0) { throw "The build failed (exit code $LASTEXITCODE)" }

	Copy-Item (Join-Path $sci 'bin\Scintilla.dll'), (Join-Path $lex 'bin\Lexilla.dll') $out
	# The interface definition goes into the Scintilla package, where ScintillaViewGenerator reads it
	$package = Join-Path $out '..\..\..\Smalltalk\Dolphin\MVP\Views\Scintilla'
	Copy-Item (Join-Path $sci 'include\Scintilla.iface') $package
	Copy-Item (Join-Path $sci 'License.txt') (Join-Path $out 'Scintilla-License.txt')
	Copy-Item (Join-Path $lex 'License.txt') (Join-Path $out 'Lexilla-License.txt')
	Write-Host "Built $out\Scintilla.dll (Scintilla $sciVersion) and $out\Lexilla.dll (Lexilla $lexVersion)"
}
finally {
	Remove-Item -Recurse -Force $work -ErrorAction SilentlyContinue
}
