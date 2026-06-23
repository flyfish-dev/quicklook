param(
  [string]$Version = "1.0.3537.50",
  [string]$OutputDir = ".deps"
)

$ErrorActionPreference = "Stop"
$root = Resolve-Path (Join-Path $PSScriptRoot "..")
$deps = Join-Path $root $OutputDir
$nuget = Join-Path $deps "nuget.exe"
$packageDir = Join-Path $deps "packages"
$target = Join-Path $deps "Microsoft.Web.WebView2"

New-Item -ItemType Directory -Force -Path $deps | Out-Null

if (!(Test-Path $nuget)) {
  Invoke-WebRequest "https://dist.nuget.org/win-x86-commandline/latest/nuget.exe" -OutFile $nuget
}

& $nuget install Microsoft.Web.WebView2 -Version $Version -OutputDirectory $packageDir -ExcludeVersion

if (Test-Path $target) {
  Remove-Item -Recurse -Force $target
}

Copy-Item -Recurse (Join-Path $packageDir "Microsoft.Web.WebView2") $target
Write-Host "WEBVIEW2_NUGET_PATH=$target"
