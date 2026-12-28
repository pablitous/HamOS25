# Muestra lo que informa HamOS 25 por el USB. No escribe nada en la radio salvo los pedidos de -Enviar.
# uso: powershell -ExecutionPolicy Bypass -File leer_radio.ps1 [-Puerto COM5] [-Segundos 25] [-Enviar "texto"]
param([string]$Puerto = "", [int]$Segundos = 25, [string]$Enviar = "")
if (!$Puerto) { $Puerto = [System.IO.Ports.SerialPort]::GetPortNames() | Select-Object -Last 1 }
if (!$Puerto) { "No hay ningun puerto serie"; exit 1 }
$p = New-Object System.IO.Ports.SerialPort $Puerto, 460800
$p.DtrEnable = $false; $p.RtsEnable = $false      # para que la radio no se reinicie al abrir
$p.ReadBufferSize = 65536
$p.Open()
"Puerto $Puerto"
if ($Enviar) { $p.Write($Enviar) }
$fin = (Get-Date).AddSeconds($Segundos)
while ((Get-Date) -lt $fin) { $t = $p.ReadExisting(); if ($t) { Write-Host -NoNewline $t }; Start-Sleep -Milliseconds 100 }
$p.Close()
