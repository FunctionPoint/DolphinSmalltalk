# Replaces WebView2Loader.dll and LICENSE.txt next to this script with those of one
# version of Microsoft's WebView2 SDK, the NuGet package Microsoft.Web.WebView2.
# Run it by hand to change the version; the build never downloads anything.
#
# Usage: UpdateWebView2Loader.ps1 -Version <x.y.z.w> [-Package <.nupkg file>]
#   [-Sha256 <hash of the .nupkg>]
#   Without -Package the package is downloaded from nuget.org. With -Sha256 the
#   package must have that SHA-256, or nothing is replaced.
#
# It takes the x64 loader (build\native\x64\WebView2Loader.dll), checks
# that its file version is the one asked for, and prints the SHA-256 of the
# package and of the DLL, for the README.
param(
	[Parameter(Mandatory = $true)][string]$Version,
	[string]$Package,
	[string]$Sha256
)
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.IO.Compression.FileSystem

$out = $PSScriptRoot
$work = Join-Path ([IO.Path]::GetTempPath()) ("webview2-update-" + [Guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $work | Out-Null

try {
	if ($Package) {
		$nupkg = (Resolve-Path $Package).Path
	}
	else {
		$nupkg = Join-Path $work "microsoft.web.webview2.$Version.nupkg"
		$url = "https://api.nuget.org/v3-flatcontainer/microsoft.web.webview2/$Version/microsoft.web.webview2.$Version.nupkg"
		Write-Host "Downloading $url"
		Invoke-WebRequest -UseBasicParsing -Uri $url -OutFile $nupkg
	}

	$packageHash = (Get-FileHash $nupkg -Algorithm SHA256).Hash.ToLowerInvariant()
	if ($Sha256 -and $packageHash -ne $Sha256.ToLowerInvariant()) {
		throw "The package's SHA-256 is $packageHash, not $Sha256"
	}

	# Extract the two files into the work folder first, so that nothing is
	# replaced unless both are there and the version is right
	$wanted = @{
		'build/native/x64/WebView2Loader.dll' = 'WebView2Loader.dll'
		'LICENSE.txt'                         = 'LICENSE.txt'
	}
	$zip = [IO.Compression.ZipFile]::OpenRead($nupkg)
	try {
		foreach ($entry in $wanted.Keys) {
			$item = $zip.GetEntry($entry)
			if (-not $item) { throw "The package has no $entry" }
			[IO.Compression.ZipFileExtensions]::ExtractToFile($item, (Join-Path $work $wanted[$entry]))
		}
	}
	finally {
		$zip.Dispose()
	}

	$dll = Join-Path $work 'WebView2Loader.dll'
	$fileVersion = (Get-Item $dll).VersionInfo.FileVersion
	if ($fileVersion -ne $Version) {
		throw "The package's WebView2Loader.dll has version $fileVersion, not $Version"
	}
	$dllHash = (Get-FileHash $dll -Algorithm SHA256).Hash.ToLowerInvariant()

	Copy-Item $dll, (Join-Path $work 'LICENSE.txt') $out
	Write-Host "Replaced $out\WebView2Loader.dll with version $Version"
	Write-Host "Package SHA-256:            $packageHash"
	Write-Host "WebView2Loader.dll SHA-256: $dllHash"
	Write-Host 'Update the README with these, then rebuild Dolphin.slnx to copy the DLL into bin\.'
}
finally {
	Remove-Item -Recurse -Force $work -ErrorAction SilentlyContinue
}
