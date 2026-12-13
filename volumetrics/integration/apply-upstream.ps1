param(
    [Parameter(Mandatory=$true)][string]$RendererPath,
    [string]$SceneSource = (Join-Path $PSScriptRoot '../../opengl-forward-renderer')
)
$ErrorActionPreference = 'Stop'
$targetPath = (Resolve-Path -LiteralPath $RendererPath).Path
$patchPath = Join-Path $PSScriptRoot 'upstream.patch'
$folders = @('test-app/src/VolumetricScenes', 'assets/shrine')
foreach ($folder in $folders) {
    if (!(Test-Path -LiteralPath (Join-Path $SceneSource $folder) -PathType Container)) {
        throw "Missing $folder in $SceneSource. Pass the renderer containing the scenes with -SceneSource."
    }
    if (Test-Path -LiteralPath (Join-Path $targetPath $folder)) {
        throw "Destination $folder already exists. No files were changed."
    }
}
& git -C $targetPath apply --check --ignore-space-change $patchPath
if ($LASTEXITCODE -ne 0) { throw 'Integration patch does not apply. No files were changed.' }
& git -C $targetPath apply --ignore-space-change $patchPath
if ($LASTEXITCODE -ne 0) { throw 'Integration patch failed.' }
foreach ($folder in $folders) {
    Copy-Item -LiteralPath (Join-Path $SceneSource $folder) -Destination (Join-Path $targetPath $folder) -Recurse
}
Write-Host 'Integration hooks applied and scenes copied. No commit was created.'
Write-Host "Configure with -DPRS_VOLUMETRICS_DIR=<absolute path to volumetrics>"
