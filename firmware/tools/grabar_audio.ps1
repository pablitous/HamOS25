# Abre FT8 en la radio y graba en un archivo el audio que le llega. No cambia nada guardado en la radio.
# uso: powershell -ExecutionPolicy Bypass -File grabar_audio.ps1 -Puerto COM7 [-Salida audio.bin]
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
  "Grabo 46 segundos con el volumen que tiene"; $p.Write("A46;"); Leer 48
  foreach ($v in 5, 15, 30, 63) { "Grabo con volumen $v"; $p.Write("A8,$v;"); Leer 10 }
  "Capturo la pantalla"; $p.Write("S"); Leer 12
} finally { $f.Close(); $p.Close() }
"Listo: $ruta, $((Get-Item $ruta).Length) bytes"
