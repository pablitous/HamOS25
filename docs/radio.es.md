# ATS25 Ultra: datos de esta radio

[English](radio.md) · **Español**

Transcripción de las nueve pantallas de información de H-RADIO, fotografiadas el 27/12/2026. Los pines en detalle están en [pines.es.md](pines.es.md).

La clave de licencia aparece en una de las fotos y no se copió acá a propósito.

## Equipo (Device info)

| Dato | Valor |
|---|---|
| Fabricante | BULOTI |
| Modelo | ATS25Ultra |
| Componentes | SI5351/SA612, SI4732A10, ESP32 WROOM32U, TFT ILI9488 IPS, KCX BT TX/RX |
| Fecha de fabricación | 11.2025 |
| Número de serie | es la MAC del ESP32 (no se publica) |

## Circuito (Circuit elements)

| Elemento | GPIO o dirección |
|---|---|
| I2C SDA/SCL | 21/22 |
| Reset del SI473x | 12 |
| Perilla A/B/pulsador | 17/16/33 |
| Batería: medición/carga | 35/36 |
| Silencio por hardware | no tiene |
| Beeper | 13 |
| Brillo de pantalla | 14 |
| Decodificador de CW y digitales | 39 |
| Espectro de audio | 32 |
| Botones | no tiene |
| LNA | 26 |
| Entrada de antena de alta impedancia | no tiene |
| Bluetooth | 27, RX 25 |
| SI473x | 0x63 |
| SI5351 | 0x60 |
| PCF857x | OFF |
| Filtros de RF | GPO: no usa |
| Mezclador de RF | GPO 2 |

## ESP32

| Dato | Valor |
|---|---|
| Modelo | ESP32-D0WDQ5, revisión 1, 2 núcleos |
| SDK | v3.3.5-1-g85c43024c |
| Cristal | 40 MHz |
| CPU | 240 MHz |
| Reloj de periféricos | 80000000 Hz |
| Temperatura | 47 °C |
| Memoria libre / mínima | 84924 / 27552 bytes |
| EEPROM usada / libre | 232 / 48 bytes |

## Firmware (ESP32 firmware)

| Dato | Valor |
|---|---|
| Versión | 4.21 AIR beta |
| Compilado | 27.10.2025 |
| Pantalla | ILI9488I IPS, 480x320 px |
| Huso | UTC-03:00 |
| Batería | 3.77 V, 100 % |
| Wi-Fi | encendido, desconectado |
| Punto de acceso | H-RADIO, clave harduino, apagado |

La fecha, la hora, el SSID, el RSSI y los clientes web estaban vacíos.

## Chip de radio (SI473x firmware)

| Dato | Valor en pantalla | Lectura |
|---|---|---|
| Part Number (HEX) | 20 | 0x20 = 32, o sea Si4732 |
| Firmware Major / Minor | 49 / 48 | códigos ASCII de "1" y "0": 1.0 |
| Patch ID | 00 | |
| Component Major / Minor | 54 / 48 | códigos ASCII de "6" y "0": 6.0 |
| Chip Revision | 65 | código ASCII de "A" |

## Estado al sacar la foto (SI473x)

| Dato | Valor |
|---|---|
| Frecuencia, banda y modo | 14163.00 kHz, 20M, USB |
| Paso de sintonía | 1 kHz |
| Pasos por modo | MW 9, AM 1, SSB 1, FM 200 kHz |
| Ancho de banda | 2200 Hz |
| Anchos por modo | SSB 2200, SYNC 4000, AM 4000, FM AUTO |
| BFO | OFF, 6000 Hz, paso 25 Hz |
| Frecuencia del SI5351 | 32768.00 Hz |
| RSSI / SNR | 7 dBuV / 0 dB |
| Estéreo | OFF |
| Volumen | 42 |
| Silenciador (SQL) | 0 dB |
| AGC | ON, ATT 28 |
| Índice de ganancia del LNA | 0/28 |
| Ganancia máxima del AVC | 36 |
| Capacitor de antena | 1 |

## Bandas (Bands list)

| N.º | Banda | Modo | Desde | Hasta | Unidad |
|---|---|---|---|---|---|
| 1 | FM | FM | 87.90 | 107.90 | MHz |
| 2 | LW | AM | 153 | 279 | kHz |
| 3 | MW | AM | 530 | 1700 | kHz |
| 4 | NDB | AM | 280 | 470 | kHz |
| 5 | 630M | LSB | 472 | 479 | kHz |
| 6 | 160M | LSB | 1800 | 2000 | kHz |
| 7 | 120M | AM | 2300 | 2495 | kHz |
| 8 | 90M | AM | 3200 | 3400 | kHz |
| 9 | 80M | LSB | 3500 | 4000 | kHz |
| 10 | 75M | AM | 3900 | 4000 | kHz |
| 11 | 60M | AM | 4750 | 5060 | kHz |
| 12 | 60M | LSB | 5250 | 5450 | kHz |
| 13 | 49M | AM | 5900 | 6200 | kHz |
| 14 | 40M | LSB | 7000 | 7300 | kHz |
| 15 | 41M | AM | 7200 | 7600 | kHz |
| 16 | 31M | AM | 9400 | 9900 | kHz |
| 17 | 30M | USB | 10100 | 10150 | kHz |
| 18 | 25M | AM | 11600 | 12200 | kHz |
| 19 | 22M | AM | 13570 | 13870 | kHz |
| 20 | 20M | USB | 14000 | 14350 | kHz |
| 21 | 19M | AM | 15100 | 15800 | kHz |
| 22 | 16M | AM | 17480 | 17900 | kHz |
| 23 | 17M | USB | 18068 | 18168 | kHz |
| 24 | 15M | AM | 18900 | 19020 | kHz |
| 25 | 15M | USB | 21000 | 21450 | kHz |
| 26 | 13M | AM | 21450 | 21850 | kHz |
| 27 | 12M | USB | 24890 | 24990 | kHz |
| 28 | 11M | AM | 25600 | 26100 | kHz |
| 29 | CB | AM | 26105 | 27985 | kHz |
| 30 | 10M | USB | 28000 | 29700 | kHz |
| 31 | HF | AM | 149 | 30000 | kHz |
| 32 | 6M | USB | 50000 | 54000 | kHz |
| 33 | AIR | AM | 118000 | 137000 | kHz |
| 34 | 2M | FM | 144000 | 148000 | kHz |
| 35 | MAR | FM | 156000 | 174000 | kHz |
| 36 | VHF | AM | 30000 | 280000 | kHz |

## Créditos que muestra H-RADIO (Developers)

Bernard Binns, Ricardo Lima Caratti (PU2CLR), Gert Baak (PE0MGB), Dimi @dsiberia9s (A-Explorer), Vadim Afonkin (Patch SSB), Dave Zantow (N9EWO), Antonino Russo (IU4ALH), Alexey Krupachev (RA3IAI), Alexandru Puiu (YO2LDK), Ulrich Schmidt (SSTV ideas). Todos los derechos reservados, @ 2025 HARDUINO, http://harduino.ru.
