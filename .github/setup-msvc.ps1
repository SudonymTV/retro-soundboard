# Makes cl.exe, link.exe etc. available to the following workflow steps.
# Usage: setup-msvc.ps1 <x86|x64> <toolset version>
param(
	[Parameter(Mandatory)][ValidateSet("x86", "x64")][string]$Arch,
	[Parameter(Mandatory)][string]$Toolset
)
$ErrorActionPreference = "Stop"

$vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
$vs = & $vswhere -latest -products * -property installationPath
$vcvars = "$vs\VC\Auxiliary\Build\vcvarsall.bat"
if (-not (Test-Path $vcvars)) { throw "vcvarsall.bat not found" }

# run the batch file in cmd and take over every variable it adds or changes
$output = cmd /s /c "`"$vcvars`" $Arch -vcvars_ver=$Toolset && set"
if ($LASTEXITCODE -ne 0) { throw "vcvarsall failed: $($output -join "`n")" }
foreach ($line in $output) {
	if ($line -match '^([^=]+)=(.*)$') {
		$name, $value = $Matches[1], $Matches[2]
		if ([Environment]::GetEnvironmentVariable($name) -cne $value) {
			"$name=$value" | Out-File $env:GITHUB_ENV -Encoding utf8 -Append
			Set-Item "env:$name" $value
		}
	}
}

if ($env:VSCMD_ARG_TGT_ARCH -ne $Arch) { throw "wrong target architecture: $env:VSCMD_ARG_TGT_ARCH" }
Write-Host "MSVC $env:VCToolsVersion for ${Arch}: $((Get-Command cl.exe).Source)"
