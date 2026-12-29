# Mapa de pines de la ATS25 Ultra

[English](pines.md) · **Español**

Sale de leer el programa H-RADIO 4.21 AIR beta en el backup de esta radio (27/12/2026). El backup tiene guardado el modelo 10, que en la lista del programa es "ATS25Ultra".

La pantalla "Circuit elements" de la radio confirmó después todos los pines de I2C, perilla, batería, beeper, luz, LNA, Bluetooth, decodificador y espectro. Los de pantalla y táctil no aparecen ahí y salen solo del programa. Los demás datos están en [radio.es.md](radio.es.md).

No se midió nada en la placa. "Alta" quiere decir que el programa usa ese pin de forma directa y sin ambigüedad. "Media" quiere decir que el pin está claro, pero falta confirmar qué hace o cómo se activa.

## Pantalla y táctil (bus SPI compartido)

| Señal | GPIO | Confianza |
|---|---|---|
| SCLK | 18 | Alta |
| MISO | 19 | Alta |
| MOSI | 23 | Alta |
| CS de la pantalla ILI9488 | 15 | Alta |
| DC | 2 | Alta |
| RESET de la pantalla | 4 | Alta |
| CS del táctil (comandos tipo XPT2046) | 5 | Alta |
| Luz de pantalla | 14 | Alta |

## Radio (bus I2C)

| Señal | GPIO o dirección | Confianza |
|---|---|---|
| SDA | 21 | Alta |
| SCL | 22 | Alta |
| RESET del Si4732 | 12 | Alta |
| Si4732 | 0x63 | Alta |
| Si5351 | 0x60, cristal de 25 MHz | Alta |
| Reloj de 32,768 kHz para el Si4732 | salida CLK1 del Si5351 | Media |

## Perilla

| Señal | GPIO | Confianza |
|---|---|---|
| A | 17 | Alta |
| B | 16 | Alta |
| Pulsador | 33 | Alta |

## Resto

| Señal | GPIO | Confianza |
|---|---|---|
| Medición de batería | 35 | Alta |
| Estado de carga | 36 | Alta |
| Beeper | 13 | Alta |
| Habilitación del amplificador de antena (LNA), nivel alto | 26 | Alta |
| Bluetooth, encendido del módulo (nivel alto) | 27 | Alta |
| Bluetooth, modo parlante (nivel alto, junto con el 27) | 25 | Alta |
| Decodificador de CW y digitales | 39 | Alta |
| Espectro de audio | 32 | Alta |

Este modelo no usa pin de silencio de audio, de antena en alta impedancia ni de encendido.

## Cómo recibe cada banda

Sale de la misma lectura del programa. Son datos de funcionamiento, no código.

| Qué | Cómo |
|---|---|
| CLK1 del Si5351 | Reloj de 32,768 kHz del Si4732 |
| CLK0 del Si5351 | Oscilador del mezclador (SA612) |
| GPO 1 del Si4732 | 1 en AM y SSB, 0 en FM |
| GPO 2 del Si4732 | 1 cuando se usa el mezclador |
| Se usa el mezclador | En AM y SSB por encima de 30 MHz, y en FM fuera de 64 a 108 MHz |
| Oscilador | Frecuencia deseada menos la frecuencia intermedia |
| Frecuencia intermedia en AM y SSB | Entre 12,3 y 30 MHz, donde haya menos ruido |
| Frecuencia intermedia en FM ancha | Entre 75 y 86 MHz |

La FM angosta de 2 metros y marina (en pantalla, NFM) se recibe con el chip en modo AM, con el filtro de 6 kHz y sintonizado 8 kHz al costado de la estación. En el borde del filtro, los cambios de frecuencia pasan a ser cambios de amplitud, y eso es lo que el chip demodula. En modo FM común el chip espera los 75 kHz de desvío de una emisora, así que un handy, que usa entre 2,5 y 5 kHz, queda casi mudo. Se midió en la radio el 29 de diciembre de 2026.

HamOS 25 hace lo mismo a 9 kHz, que fue donde mejor se entendió la voz en esa prueba. Otros modelos con H-RADIO tienen un segundo mezclador para NFM; en este, esa opción está guardada como desactivada.

La banda UHF (400 a 470 MHz) es un agregado de HamOS 25. Cuando el mezclador necesita más de 220 MHz, el Si5351 se pone a un tercio de esa frecuencia y la mezcla la hace su tercera armónica: para 435 MHz, 138,6 MHz. La fundamental también mezcla, así que pueden oírse señales 19,25 MHz por encima y por debajo de ella.

El módulo Bluetooth (KCX) trabaja por su cuenta: no se conoce ningún cable de datos con el ESP32, así que HamOS 25 solo puede encenderlo y elegir el modo.

## Falta confirmar

- El divisor de tensión de la batería. HamOS 25 supone 2.

## Medido en la radio

Grabado por USB el 27/12/2026, en 7.074 USB, mirando las dos patas de audio a la vez. Nivel eficaz en pasos del conversor (el tope es 2048).

| Volumen | Pata 32 | Pata 39 |
|---|---|---|
| 5 | 142 (solo ruido propio) | 6 (nada) |
| 30 | 152 | 5 (nada) |
| 42 | 264, limpia | 1370, recortada el 41 % del tiempo |
| 63 | 1571, recortada el 43 % del tiempo | 1292, recortada |

Por eso todos los decodificadores usan la pata 32, con el volumen entre 42 y 50.

El parlante y la pata 32 comparten la misma salida del chip. El 28/12/2026 se probó silenciar solo el canal izquierdo o solo el derecho del Si4732 (propiedad `0x4001`): en los dos casos se calla todo y FT8 deja de recibir. Por eso no se puede cortar el parlante y seguir decodificando.

Bajar el volumen sí se puede, pero se pierden mensajes. En un cálculo con el ruido grabado de esta radio y señales reales de FT8 agregadas, de cada 100 mensajes que salen con volumen 46 quedan unos 90 con 38, 70 con 34 y 50 con 30.
