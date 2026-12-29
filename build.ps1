#Requires -Version 7
<#
Builds Trauma into dist\. Needs Blood 0.0.26, Clang 19 or newer with lld-link, and the Visual Studio
Build Tools with "Desktop development with C++", which include the Windows SDK.
#>
$ErrorActionPreference = 'Stop'
$PSNativeCommandUseErrorActionPreference = $true
Set-Location $PSScriptRoot
$deps = Join-Path $PSScriptRoot '.deps\windows'
$get = Join-Path $deps 'get'
New-Item -ItemType Directory -Force $get, dist\llama | Out-Null

@(
    @{ file = 'sherpa.tar.bz2'; sum = '4b0a94f7b5c606b1b64a19a831c2127559e4b3d34e195465ebc7be73d9ed4783'
       url = 'https://github.com/k2-fsa/sherpa-onnx/releases/download/v1.13.8/sherpa-onnx-v1.13.8-win-x64-shared-MT-Release-no-tts.tar.bz2' }
    @{ file = 'llama.zip'; sum = 'fd87831806e9cfb0287c46d0d923fd31fc040abbc57b0e3c72177a800963d8b8'
       url = 'https://github.com/ggml-org/llama.cpp/releases/download/b13759/llama-b13759-bin-win-vulkan-x64.zip' }
) | ForEach-Object -Parallel {
    $ErrorActionPreference = 'Stop'
    $PSNativeCommandUseErrorActionPreference = $true
    $to = Join-Path $using:get $_.file
    if (Test-Path $to) { return }
    & "$env:SystemRoot\System32\curl.exe" -fsSL --proto '=https' -o "$to.part" $_.url
    if ((Get-FileHash "$to.part" -Algorithm SHA256).Hash -ne $_.sum) { throw "$($_.file) did not match its checksum." }
    Move-Item "$to.part" $to
}

# The tar of Windows reads both kinds of archive. Another one may come first on the PATH.
$tar = "$env:SystemRoot\System32\tar.exe"
# Blood only takes C libraries from inside the package.
$sherpa = Join-Path $PSScriptRoot 'engine\vendor'
if (-not (Test-Path "$sherpa\lib\sherpa-onnx-c-api.dll")) {
    New-Item -ItemType Directory -Force $sherpa | Out-Null
    & $tar -xjf "$get\sherpa.tar.bz2" -C $sherpa --strip-components 1
}
if (-not (Test-Path dist\llama\llama-server.exe)) { & $tar -xf "$get\llama.zip" -C dist\llama }

@{ 'trauma.engine.main' = 'trauma-engine.exe'; 'trauma.app.main' = 'trauma.exe' }.GetEnumerator() | ForEach-Object -Parallel {
    $ErrorActionPreference = 'Stop'
    $PSNativeCommandUseErrorActionPreference = $true
    Set-Location $using:PSScriptRoot
    blood build $_.Key -o "dist\$($_.Value)"
}

$mt = Get-ChildItem "${env:ProgramFiles(x86)}\Windows Kits\10\bin\10.*\x64\mt.exe" | Sort-Object { [version]$_.Directory.Parent.Name } | Select-Object -Last 1
if (-not $mt) { throw 'mt.exe is missing. Install the Windows SDK.' }
& $mt -nologo -manifest packaging\windows\engine.manifest '-outputresource:dist\trauma-engine.exe;#1'

Copy-Item "$sherpa\lib\onnxruntime.dll", "$sherpa\lib\sherpa-onnx-c-api.dll", install.ps1, README.md dist
New-Item -ItemType Directory -Force dist\fonts | Out-Null
Copy-Item assets\fonts\* dist\fonts
Write-Host 'Built. Run dist\trauma.exe, or dist\install.ps1 to add it to the Start menu.'
