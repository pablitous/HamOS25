# Recorre las frecuencias de FT8 con volumen 46 y graba 31 segundos de cada una, para ver en cual se recibe algo.
# uso: powershell -ExecutionPolicy Bypass -File grabar_bandas.ps1 -Puerto COM7 [-Salida audio.bin]
param([Parameter(Mandatory = $true)][string]$Puerto, [string]$Salida = "audio.bin")
$p = New-Object System.IO.Ports.SerialPort $Puerto, 460800
$p.DtrEnable = $false; $p.RtsEnable = $false
$p.ReadBufferSize = 1048576
$p.Open()
$ruta = [System.IO.Path]::GetFullPath((Join-Path (Get-Location) $Salida))
$f = [System.IO.File]::Create($ruta)
$b = New-Object byte[] 65536
function Leer([double]$seg) {
  $fin = (Get-Date).AddSeconds($seg)
  while ((Get-Date) -lt $fin) {
    while ($p.BytesToRead -gt 0) { $n = $p.Read($b, 0, $b.Length); $f.Write($b, 0, $n) }
    Start-Sleep -Milliseconds 20
  }
}
try {
  "Espero a que arranque"; Leer 14
  $p.Write("D"); Leer 6
  foreach ($i in 1..7) {
    "Grabo la banda $i de 7"; $p.Write("A31,46;"); Leer 33
    $p.Write("P180,295;"); Leer 2                      # "Otra banda"
  }
  "Capturo la pantalla"; $p.Write("S"); Leer 12
} finally { $f.Close(); $p.Close() }
"Listo: $ruta, $((Get-Item $ruta).Length) bytes"
