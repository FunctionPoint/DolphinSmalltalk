# Generates .vscode\compile_commands.<Configuration>.json for the C/C++ extension's IntelliSense, from the compiler
# command lines MSBuild itself uses (the GetClCommandLines target, as Visual Studio's IntelliSense does). Every file
# gets its own project's defines, include paths and options (and its own file settings: the compiler's sources in
# Dolphin.vcxproj, for example, don't use the VM's precompiled header). Rerun it (task "Generate IntelliSense compile commands") after changing project settings or
# adding source files. Without -MSBuild it uses the Build Tools for Visual Studio 2026, wherever they are installed.
param(
	[string[]]$Configurations = @('Debug', 'Release', 'VM Debug'),
	[string]$MSBuild
)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
if (-not $MSBuild) {
	# The same search as in Build.cmd: prefer an installation that has ATL too, which the VM needs
	$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
	$tools = 'Microsoft.VisualStudio.Component.VC.Tools.x86.x64'
	$vs = $null
	if (Test-Path $vswhere) {
		$vs = & $vswhere -products Microsoft.VisualStudio.Product.BuildTools -version '[18.0,19.0)' -latest -requires $tools Microsoft.VisualStudio.Component.VC.ATL -property installationPath
		if (-not $vs) { $vs = & $vswhere -products Microsoft.VisualStudio.Product.BuildTools -version '[18.0,19.0)' -latest -requires $tools -property installationPath }
	}
	if (-not $vs) { throw 'The Build Tools for Visual Studio 2026, with the C++ tools, were not found. Run Install.cmd.' }
	$MSBuild = Join-Path $vs 'MSBuild\Current\Bin\MSBuild.exe'
}
# A developer prompt of Visual Studio sets these to its own compiler, and MSBuild would use them
$env:VCToolsVersion = $null
$env:VCToolsInstallDir = $null
# The solution's projects, in the root folder
$projects = @('Dolphin.vcxproj', 'DevRes.vcxproj')

foreach ($config in $Configurations) {
	$entries = [System.Collections.Generic.List[object]]::new()
	foreach ($project in $projects) {
		$json = & $MSBuild (Join-Path $root $project) /nologo /t:GetClCommandLines "/p:Configuration=$config" /p:Platform=x64 "/p:SolutionDir=$root\" /getItem:ClCommandLines /getProperty:VC_ExecutablePath_x64_x64 2>&1 | Out-String
		if ($LASTEXITCODE -ne 0) { throw "MSBuild failed for $project ($config):`n$json" }
		$result = $json | ConvertFrom-Json
		$cl = Join-Path $result.Properties.VC_ExecutablePath_x64_x64 'cl.exe'
		foreach ($item in $result.Items.ClCommandLines) {
			foreach ($file in ($item.Files -split ';' | Where-Object { $_ })) {
				$entries.Add([ordered]@{
						directory = $item.WorkingDirectory
						file      = $file
						command   = "`"$cl`" $($item.Identity) `"$file`""
					})
			}
		}
	}
	$name = 'compile_commands.' + ($config -replace ' ', '') + '.json'
	$out = Join-Path $PSScriptRoot $name
	ConvertTo-Json -InputObject $entries.ToArray() -Depth 3 | Set-Content -Path $out -Encoding utf8
	Write-Host "$name : $($entries.Count) files"
}
