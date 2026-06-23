param(
  [string]$Configuration = "Release",
  [string]$Platform = "x64"
)

$ErrorActionPreference = "Stop"
$root = Resolve-Path (Join-Path $PSScriptRoot "..")
$webview = Join-Path $root ".deps/Microsoft.Web.WebView2"

if (!(Test-Path $webview)) {
  & (Join-Path $PSScriptRoot "bootstrap-webview2.ps1")
}

Push-Location (Join-Path $root "viewer-assets")
try {
  if (Test-Path "/Users/wangyu/IdeaProjects/file-viewer3/packages/components/web/dist/flyfish-file-viewer-web.iife.js") {
    node scripts/sync-web-iife.mjs
  }
} finally {
  Pop-Location
}

cmake -S (Join-Path $root "native") -B (Join-Path $root "build/native") -A $Platform -DWEBVIEW2_NUGET_PATH="$webview"
cmake --build (Join-Path $root "build/native") --config $Configuration
