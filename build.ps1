[CmdletBinding()]
param(
    [ValidateSet('Debug', 'Release')][string]$Configuration = 'Release',
    [switch]$Test
)
$ErrorActionPreference = 'Stop'
$root = $PSScriptRoot
$vswhere = Join-Path ([Environment]::GetFolderPath('ProgramFilesX86')) 'Microsoft Visual Studio/Installer/vswhere.exe'
if (!(Test-Path -LiteralPath $vswhere)) { throw 'Install Visual Studio 2026 with Desktop development with C++.' }
$msbuild = & $vswhere -latest -products '*' -version '[18.0,19.0)' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -find 'MSBuild\Current\Bin\MSBuild.exe' | Select-Object -First 1
if (!$msbuild) { throw 'MSBuild and the Visual Studio 2026 x64 C++ toolchain are required.' }
& $msbuild (Join-Path $root 'Q.sln') /nologo /m /verbosity:minimal /p:Platform=x64 "/p:Configuration=$Configuration"
if ($LASTEXITCODE) { throw 'MSBuild failed.' }
$app = Join-Path $root "bin/$Configuration/Q.exe"
Write-Host "Application  $app"
if ($Test) {
    # draws 600 pictures without a window, with random clicks and keys
    $process = Start-Process -FilePath $app -ArgumentList '--selftest', '600' -WorkingDirectory $root -WindowStyle Hidden -Wait -PassThru
    if ($process.ExitCode) { throw "The self test failed with exit code $($process.ExitCode)." }
    Write-Host 'Self test passed: 600 pictures.'
}
