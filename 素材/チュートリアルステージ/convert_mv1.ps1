# FBXをmv1に変換するスクリプト(DxLibModelViewerを使う)
# 使い方: powershell -ExecutionPolicy Bypass -File convert_mv1.ps1
param([string]$ViewerDir = 'C:\DxLib_VC\Tool\DxLibModelViewer')

$models = Join-Path $PSScriptRoot '..\..\Project\data\stages\tutorial\models' | Resolve-Path
# 元のビューアーの設定を変えないように、一時フォルダにコピーして使う
$work = Join-Path $env:TEMP 'TutorialStageViewer'
New-Item -ItemType Directory -Force $work | Out-Null
Copy-Item (Join-Path $ViewerDir 'DxLibModelViewer_64bit.exe') $work -Force
Set-Content (Join-Path $work 'Setting.ini') 'LoadAndSave=1' -Encoding ascii

foreach ($fbx in Get-ChildItem $models -Filter *.fbx) {
    $mv1 = [IO.Path]::ChangeExtension($fbx.FullName, '.mv1')
    $start = Get-Date
    $viewer = Start-Process (Join-Path $work 'DxLibModelViewer_64bit.exe') -ArgumentList ('"' + $fbx.FullName + '"') -WorkingDirectory $work -PassThru
    # 保存が終わってもビューアーは閉じないので、mv1が書き出されたら閉じる
    $isSaved = $false
    for ($i = 0; $i -lt 40 -and -not $isSaved; $i++) {
        Start-Sleep -Milliseconds 500
        $isSaved = (Test-Path $mv1) -and ((Get-Item $mv1).LastWriteTime -ge $start) -and ((Get-Item $mv1).Length -gt 0)
    }
    Start-Sleep -Milliseconds 500
    if (-not $viewer.HasExited) { Stop-Process -Id $viewer.Id }
    if ($isSaved) { Write-Output "OK: $mv1" } else { Write-Error "変換に失敗しました: $($fbx.Name)" }
}
