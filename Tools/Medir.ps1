# Mide cuánto tarda cada cuadro en el centro, a la resolución pedida. Conviene cerrar el editor y otros juegos.
#   .\Tools\Medir.ps1                                         4K, como está
#   .\Tools\Medir.ps1 -Ancho 1920 -Alto 1080
#   .\Tools\Medir.ps1 -Ajustes 'SinSombras:r.ShadowQuality 0;Mitad:r.ScreenPercentage 50'    compara (cada uno se suma al anterior)
param([int]$Ancho = 3840, [int]$Alto = 2160, [string]$Ajustes = '', [switch]$Detalle, [int]$LimiteSegundos = 240)
$ErrorActionPreference = 'Stop'
[Console]::OutputEncoding = [Text.Encoding]::UTF8
$proyecto = Join-Path (Split-Path $PSScriptRoot) 'ZonaCero.uproject'
$version = (Get-Content $proyecto -Raw | ConvertFrom-Json).EngineAssociation
$motor = (Get-ItemProperty 'HKCU:\SOFTWARE\Epic Games\Unreal Engine\Builds' -ErrorAction SilentlyContinue).$version
if (-not $motor) { $motor = (Get-ItemProperty "HKLM:\SOFTWARE\EpicGames\Unreal Engine\$version").InstalledDirectory }
$log = Join-Path (Split-Path $PSScriptRoot) 'Saved\Pruebas\Rendimiento.log'
if (Test-Path $log) { Remove-Item $log }
$argumentos = "`"$proyecto`" /Game/Maps/MapaPrueba -game -RenderOffscreen -windowed -ResX=$Ancho -ResY=$Alto -nosound -unattended -nosplash " +
    "-forcelogflush -benchmark -fps=60 -Ajustes=`"$Ajustes`" $(if ($Detalle) { '-Detalle' }) " +
    "-ExecCmds=`"Automation RunTests ZonaCero.Rendimiento; Quit`" -abslog=`"$log`""
$proceso = Start-Process (Join-Path $motor 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe') $argumentos -PassThru -WindowStyle Hidden
if (-not $proceso.WaitForExit($LimiteSegundos * 1000)) { $proceso.Kill(); "Se pasó de $LimiteSegundos segundos"; exit 1 }
$lineas = @(Get-Content $log -Encoding UTF8)
$lineas | Select-String 'ZC (OK|FALLA) +(.*)' | ForEach-Object { $_.Matches[0].Groups[2].Value } | Select-Object -Unique
if (-not ($lineas | Select-String 'Test Completed\. Result=\{(Success|.xito)')) { "No terminó bien: ver $log"; exit 1 }
