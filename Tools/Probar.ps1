# Corre las pruebas automáticas, sin abrir ventanas. Cada grupo va en su propio proceso.
#   .\Tools\Probar.ps1                    todas
#   .\Tools\Probar.ps1 Golpes,Pistola     solo esos grupos
param(
    [string[]]$Grupos = @('Horda', 'Tipos', 'Sentidos', 'Golpes', 'Ataque', 'Pistola', 'Controles', 'Mapa', 'Raid', 'Sonidos',
        'Inventario', 'Pantalla', 'Piso', 'Contenedores', 'Guardado', 'Refugio', 'Menu', 'Ciclo', 'Centro', 'Edificios', 'BotinCentro', 'ZombiesCentro', 'Cuerpos', 'Fotos'),
    [int]$ALaVez = 6,
    [int]$LimiteSegundos = 240
)
$ErrorActionPreference = 'Stop'
[Console]::OutputEncoding = [Text.Encoding]::UTF8
$proyecto = Join-Path (Split-Path $PSScriptRoot) 'ZonaCero.uproject'
$version = (Get-Content $proyecto -Raw | ConvertFrom-Json).EngineAssociation
$motor = (Get-ItemProperty 'HKCU:\SOFTWARE\Epic Games\Unreal Engine\Builds' -ErrorAction SilentlyContinue).$version
if (-not $motor) { $motor = (Get-ItemProperty "HKLM:\SOFTWARE\EpicGames\Unreal Engine\$version").InstalledDirectory }
$editor = Join-Path $motor 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
$registros = Join-Path (Split-Path $PSScriptRoot) 'Saved\Pruebas'
New-Item -ItemType Directory -Force $registros | Out-Null

$pendientes = [System.Collections.Queue]::new($Grupos)
$corriendo = @()
$fallas = 0
# La prueba del menú cambia las opciones: al final, o si se corta, vuelven a quedar las del usuario.
$opciones = Join-Path (Split-Path $PSScriptRoot) 'Saved\Config\WindowsEditor\GameUserSettings.ini'
$copia = if (Test-Path $opciones) { [IO.File]::ReadAllBytes($opciones) }
try {
while ($pendientes.Count -or $corriendo.Count) {
    while ($pendientes.Count -and $corriendo.Count -lt $ALaVez) {
        $grupo = $pendientes.Dequeue()
        $log = Join-Path $registros "$grupo.log"
        if (Test-Path $log) { Remove-Item $log }
        # La interfaz solo se actualiza si se dibuja: esos grupos dibujan en una ventana virtual.
        $dibujo = if ($grupo -in 'Pantalla', 'Piso', 'Refugio', 'Menu', 'Cuerpos', 'Fotos') { '-RenderOffscreen -windowed -ResX=1280 -ResY=720' } else { '-nullrhi' }
        $argumentos = "`"$proyecto`" /Game/Maps/MapaPrueba -game $dibujo -nosound -unattended -nosplash -forcelogflush -benchmark -fps=60 " +
            "-ExecCmds=`"Automation RunTests ZonaCero.$grupo; Quit`" -abslog=`"$log`""
        $proceso = Start-Process $editor $argumentos -PassThru -WindowStyle Hidden
        $corriendo += [pscustomobject]@{ Grupo = $grupo; Proceso = $proceso; Log = $log; Reloj = [Diagnostics.Stopwatch]::StartNew() }
    }
    Start-Sleep -Milliseconds 300
    foreach ($prueba in @($corriendo)) {
        $tarde = $prueba.Reloj.Elapsed.TotalSeconds -gt $LimiteSegundos
        if (-not $prueba.Proceso.HasExited -and -not $tarde) { continue }
        if ($tarde) { $prueba.Proceso.Kill() }
        $corriendo = @($corriendo | Where-Object { $_ -ne $prueba })
        $lineas = @(Get-Content $prueba.Log -Encoding UTF8 -ErrorAction SilentlyContinue)
        $bien = @($lineas | Select-String 'LogTemp: Display: (ZC OK .*)' | ForEach-Object { $_.Matches[0].Groups[1].Value })
        $mal = @($lineas | Select-String 'Error: .*?(ZC FALLA .*?)( \[[A-Z]:|$)' | ForEach-Object { $_.Matches[0].Groups[1].Value } | Select-Object -Unique)
        $completa = [bool]($lineas | Select-String 'Test Completed\. Result=\{(Success|Fail|.xito|Error)')
        $ok = $completa -and -not $mal -and $bien -and ($lineas | Select-String 'Test Completed\. Result=\{(Success|.xito)')
        if (-not $ok) { $fallas++ }
        "{0,-6} {1} ({2:N0} s, {3} controles bien)" -f $(if ($ok) { 'OK' } else { 'FALLA' }), $prueba.Grupo, $prueba.Reloj.Elapsed.TotalSeconds, $bien.Count
        $mal | ForEach-Object { "       $_" }
        if ($tarde) { "       se pasó de $LimiteSegundos segundos" }
        elseif (-not $completa) { "       no terminó: ver $($prueba.Log)" }
    }
}
}
finally {
    $corriendo | Where-Object { -not $_.Proceso.HasExited } | ForEach-Object { $_.Proceso.Kill(); $_.Proceso.WaitForExit() }
    if ($copia) { [IO.File]::WriteAllBytes($opciones, $copia) }
}
"Grupos con fallas: $fallas"
exit $fallas
