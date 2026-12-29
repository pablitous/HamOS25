# Cambios

[English](CHANGELOG.md) · **Español**

## 0.8.5

- Nueva banda **UHF**, de 400 a 470 MHz en NFM, con pasos de 12,5 kHz. Es menos sensible que las otras bandas, y pueden colarse señales fuertes de alrededor de 120 y 160 MHz.
- La banda marina (**MAR**) arranca en el canal 16, 156,800 MHz, y la perilla avanza de a un canal, en pasos de 25 kHz.
- En 2 metros, marina y UHF la frecuencia se muestra con tres decimales: 156,825 aparecía como 156.82.
- Al actualizar se conservan los ajustes, las memorias y los cambios en las bandas. Al volver a una versión anterior se borran los cambios en las bandas y las últimas frecuencias.

## 0.8.4

- Corrige la recepción de FM en 2 metros y marina: la señal llegaba pero la voz casi no se oía. Ahora se recibe como FM angosta y en pantalla dice **NFM**. Funciona en cualquier frecuencia de FM fuera de 64 a 108 MHz con el filtro en AUTO; al elegir otro filtro vuelve a la FM ancha.
- En NFM el medidor S marca menos que antes, porque mide al costado de la señal.
- El paso de sintonía muestra los decimales: 12,5 kHz aparecía como 12.

## 0.8.3

- El inglés pasa a ser el idioma principal. Una radio nueva, o una a la que se le borran los ajustes, arranca en inglés. Al actualizar, cada radio sigue en el idioma que tenía. Se cambia en **Menú > Idioma**.
- La página que muestra la radio por Wi-Fi está en inglés y en español, según el idioma elegido en la radio.
- La web y el simulador están en inglés y en español, con un botón para cambiar.

## 0.8.2

- La cascada de audio se corre con la perilla en LSB, USB y CW: cada señal queda en su lugar al sintonizar.
- La cascada de audio y la banda por barrido se ajustan al ruido de fondo. Antes, con mucho ruido, quedaba todo de un color y las señales no se distinguían.
- Corrige la banda por barrido: al tocar Barrer quedaba detenida en el primer punto.
- El barrido espera a que el chip termine de sintonizar cada punto antes de medir.
- Corrige unos puntos marcados que aparecían siempre en el borde derecho de la cascada de audio.
- La banda por barrido explica cómo empezar cuando todavía está vacía.

## 0.8.1

- Corrige el reinicio al pasar a SSTV y el aviso de falta de memoria con el Wi-Fi apagado. La imagen ocupa menos y siempre queda memoria libre.
- La batería se mide con la calibración del ESP32. Antes marcaba casi medio volt de menos.
- Porcentaje de batería en la pantalla principal. Al tocarlo cambia a voltaje; al tocar la hora se abre el reloj.
- Al mantener apretado el botón del modo, en los decodificadores, se abre la lista para elegir cualquiera. En FT8, FT4 y JT65, mantener apretado **Otra banda** muestra todas las bandas.
- Con el volumen en cero o en mute, el AGC queda quieto para que no se oiga su ruido.

## 0.8

- El firmware pasa a llamarse HamOS 25. Al actualizar se conservan los ajustes y las memorias.
- La pantalla de inicio muestra la dirección del proyecto en GitHub.
- La web puede cargar la última versión con un botón.

## 0.7.4

- FT8, FT4, JT65, CW, RTTY y las imágenes toman el audio de la entrada que llega limpia. Antes llegaba saturado o vacío.
- La pantalla de FT8 avisa si el volumen es muy bajo o muy alto para decodificar.

## 0.7.3

- Corrige un reinicio sin fin al arrancar con la hora automática apagada. Las versiones anteriores que ya traían ese ajuste tienen el error.

## 0.7.2

- Graba por USB el audio que recibe la radio, para estudiar fallas.

## 0.7.1

- Mide la velocidad real del audio y la corrige para los decodificadores.

## 0.7

- JT65.

## 0.6

- FT8 y FT4.
- Reloj con pila: DS3231, DS1307 y PCF8563.
- Al volver a una banda se usa el modo de esa banda.
