<#
Copies Trauma to %LOCALAPPDATA%\Programs\Trauma and adds it to the Start menu. No administrator needed.
To remove it, delete that folder and the shortcut named below. Your meetings and models are in
%LOCALAPPDATA%\Trauma.
#>
$ErrorActionPreference = 'Stop'
$here = $PSScriptRoot
if (-not (Test-Path "$here\trauma.exe")) { $here = "$here\dist" }
if (-not (Test-Path "$here\trauma.exe")) { throw 'Build it first, with .\build.ps1' }

$to = "$env:LOCALAPPDATA\Programs\Trauma"
if ($here -eq $to) { throw 'This is the installed copy already.' }
if (Get-Process trauma, trauma-engine -ErrorAction SilentlyContinue | Where-Object { $_.Path -like "$to\*" }) {
    throw 'Trauma is open. Close it first.'
}
if (Test-Path "$to.new") { Remove-Item "$to.new" -Recurse -Force }
New-Item -ItemType Directory -Force (Split-Path $to) | Out-Null
Copy-Item $here "$to.new" -Recurse
if (Test-Path $to) { Remove-Item $to -Recurse -Force }
Move-Item "$to.new" $to

$menu = [Environment]::GetFolderPath('Programs')
$link = (New-Object -ComObject WScript.Shell).CreateShortcut("$menu\Trauma.lnk")
$link.TargetPath = "$to\trauma.exe"
$link.WorkingDirectory = $to
$link.Description = 'Records, transcribes and summarises meetings on this computer'
$link.Save()
Write-Host 'Installed. Look for Trauma in the Start menu.'
