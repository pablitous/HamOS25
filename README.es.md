# HamOS 25 para ATS25 Ultra

[English](README.md) · **Español**

Firmware libre para la BULOTI ATS25 Ultra, con cascada, medidor de aguja y decodificadores de CW, RTTY, Hell, SSTV, fax, FT8, FT4 y JT65. En español e inglés.

**[Cargar HamOS 25 desde la web](https://pablitous.github.io/HamOS25/?lang=es)** · [Probar el simulador](https://pablitous.github.io/HamOS25/simulador.html?lang=es) · [Descargar la última versión](https://github.com/pablitous/HamOS25/releases/latest)

| | |
|---|---|
| ![Pantalla principal con la cascada de audio](docs/img/principal.png) | ![Cascada ampliada](docs/img/cascada.png) |
| ![Barrido](docs/img/barrido.png) | ![Mensajes de FT8 recibidos en 40 metros](docs/img/ft8.png) |
| ![Medidor de aguja](docs/img/aguja.png) | ![Osciloscopio](docs/img/osciloscopio.png) |
| ![Imagen recibida por SSTV](docs/img/sstv.png) | ![Elección de banda](docs/img/bandas.png) |
| ![Elección de decodificador](docs/img/decodificadores.png) | ![Menú](docs/img/menu.png) | 
| ![Menú](docs/img/info.png) | ![Pantalla de inicio](docs/img/inicio.png) |

Las capturas son de una ATS25 Ultra real, salvo la de SSTV, la lista de decodificadores y la pantalla de inicio, que salen del simulador.

## Cargar el firmware

Hace falta Chrome o Edge en una computadora y un cable USB de datos. Los enlaces de este archivo abren la web en español; el idioma se cambia con el botón de arriba a la derecha.

1. Entrá a **https://pablitous.github.io/HamOS25/?lang=es**.
2. Prendé la radio, enchufala por USB y tocá **Conectar la radio**.
3. Tocá **Hacer el backup**. Al terminar se descarga un `.bin` con la memoria completa. Guardalo en dos lugares, sin cambiarle el nombre, y no lo publiques: puede incluir la activación y claves de Wi-Fi.
4. Tocá **Cargar HamOS 25** y esperá a que termine sin desenchufar.

La radio arranca en inglés; para pasarla a español, entrá a **Menu > Language**. Si ya tiene HamOS 25, se conservan el idioma, los ajustes, las memorias y las redes Wi-Fi. El backup también se carga desde la misma web, para volver al firmware anterior.

## Contenido

| Carpeta o archivo | Qué es |
|---|---|
| `simulador.html` | HamOS 25 en el navegador, sin la radio |
| `web/index.html` | Web de backup, carga de firmware y pantalla de la radio en vivo |
| `firmware/` | Código en C++ |
| `docs/` | Datos de la radio y mapa de pines |
| `CHANGELOG.es.md` | Cambios de cada versión |

## Simulador

Abrí el [simulador](https://pablitous.github.io/HamOS25/simulador.html?lang=es), o `simulador.html` con doble clic. Usa el mismo código de pantalla que la radio, con señales inventadas. El archivo abre en inglés; se pasa a español con el botón de arriba o desde el menú de la radio.

## Más sobre la web

También funciona sin internet: abrí `web/index.html` con Chrome o Edge. En ese caso no aparece el botón que carga la última versión.

**Escribir en la radio** se habilita con un backup. Sirve para restaurarlo o para cargar una imagen completa en un solo `.bin`.

**Pantalla de la radio** funciona solo con HamOS 25 cargado. Muestra la pantalla en vivo por el cable (desde la versión 0.4), saca capturas en PNG y graba video sin audio. También permite manejar la radio con el mouse o el teclado.

## Bandas

En **Bandas**, tocá **Editar** y después la banda. Se cambian el nombre, el modo, los límites y el paso. **Volver a la original** recupera esa banda y **Originales** las recupera todas.

## Decodificadores

Están en **Menú > Decodificar**. El primer botón de abajo dice cuál está en uso: un toque pasa al siguiente y mantenerlo apretado abre la lista.

## FT8, FT4 y JT65

Elegí **FT8**, **FT4** o **JT65** en la lista de decodificadores. La radio se pone sola en USB y en la frecuencia donde se juntan todos; **Otra banda** pasa a la siguiente y, si la mantenés apretada, muestra todas. La perilla recorre los mensajes. Los llamados generales (CQ) salen en verde.

Cada fila muestra la hora UTC, la señal en dB, el tono en Hz y el mensaje. Con la hora de internet decodifica desde el primer turno completo. Sin hora exacta prueba distintos comienzos hasta encontrar el turno: puede tardar un par de minutos.

JT65 no necesita la hora: busca las señales a medida que llegan. Cada mensaje dura unos 47 segundos y aparece al terminar.

## Reloj con pila

Al prender, busca un DS3231, un DS1307 o un PCF8563 en el bus I2C (SDA 21, SCL 22). Si hay uno, toma la hora de ahí y lo corrige con la de internet. En **Menú > Reloj** se ve si lo encontró. No hace falta para usar la radio.

## Estado de las pruebas

| Parte | Probado en | En la radio real |
|---|---|---|
| Backup | ATS25 Ultra real y emulador | Sí |
| Carga de firmware | Emulador | Sí |
| Restauración del backup | Emulador | Sí |
| Pantallas y menús | Simulador, con miles de toques al azar | Sí |
| Arranque de HamOS 25 | Emulador de ESP32 | Sí |
| Pantalla en vivo, captura y video | Firmware en el emulador, y web con una radio simulada | Sí |
| Conservar ajustes al cambiar de versión | Emulador, de la 0.3.1 a la 0.4 | Sí |
| Hora por internet | Solo compilado | Sí |
| Conexión a una red Wi-Fi | Solo compilado | Sí |
| Manejo del Si4732 y del mezclador | Chip simulado | Recibe en 40 y 20 metros. El mezclador, solo en 2 metros y UHF (NFM), con un handy cerca |
| Decodificadores de CW, RTTY y Feld Hell | Señales generadas | CW y RTTY sí, en la 0.8.1. Hell, Sí |
| FT8 | 69 grabaciones reales de ft8_lib: 991 mensajes, contra 1048 de esa biblioteca. En ellas se probó también sin saber la hora | Sí, en la 0.8.1 |
| JT65 | Una grabación real de HF de WSJT-X: 8 mensajes. Señales generadas: 60 de 60 a −20 dB, 48 de 60 a −21 dB y ningún mensaje inventado en 200 minutos de ruido. Los distintivos con prefijo o sufijo (`KP4/K1ABC`) están **sin revisar** | **No** |
| FT4 | Señales generadas y una grabación real de WSJT-X: 5 mensajes | **No** |
| Reloj con pila | Chips simulados | **No** |
| SSTV | 18 modos contra audio de PySSTV, con ruido y sintonía corrida. Robot 72 y Wraase SC2-60 están, sin probar | **No** |
| Fax meteorológico | Señal generada | **No** |
| Bluetooth, propagación, ajustes por la web de la radio, LNA, batería | Solo compilado | **No** |

## Pruebas

Están en `firmware/test`: interfaz (`ui_test.mjs` y `rules_test.cpp`), pantalla en vivo (`live_test.cpp`), chip de radio (`radio_test.cpp`), FT8 y FT4 (`ft8_test.cpp`), JT65 (`jt65_test.cpp`), velocidad real del audio (`pace_test.cpp`), reloj con pila (`rtc_test.cpp`), texto (`decoder_test.cpp`), imágenes (`image_test.cpp`), SSTV (`sstv_make.py` y `sstv_test.cpp`) y propagación (`solar_test.cpp`).

## Compilar

- Firmware: con PlatformIO, `pio run` dentro de `firmware`. La imagen completa queda en `.pio/build/ats25-ultra/firmware.factory.bin`.
- Simulador: con Emscripten, `firmware/sim/build.sh`.
- Capturas del simulador que usa este archivo: `KEEP=1 firmware/sim/build.sh` y `node firmware/sim/capturas.mjs`.
- Web: `npm install` y `npm run build` dentro de `web`.

Para otra radio se copia `firmware/src/boards/ats25_ultra.h`, se cambian los pines y se agrega una sección en `platformio.ini`.

## Publicar una versión

1. Cambiá `APP_VERSION` en `firmware/src/ui/ui.h`.
2. Agregá arriba en `CHANGELOG.es.md` una sección con ese número, por ejemplo `## 0.9`, y la misma en inglés en `CHANGELOG.md`.
3. Subí los cambios a `main`.

GitHub prueba, compila y publica sola: crea la versión con el `.bin` y los cambios, y actualiza la web. Si el número no cambió, compila para comprobar que todo anda y no publica una versión nueva.

La primera vez hay que elegir **GitHub Actions** en **Settings > Pages > Source** del repositorio.

## Licencia

GPL 3, en `LICENSE`. Los componentes de terceros conservan la suya.

## Componentes de terceros

- ft8_lib, de Kārlis Goba (tablas, CRC y armado de mensajes de FT8 y FT4), licencia MIT.
- JT65 sigue el protocolo y la tabla de prefijos de WSJT-X, de Joe Taylor (K1JT) y colaboradores, licencia GPL 3. La corrección Reed-Solomon usa el método de Phil Karn (KA9Q).
- LovyanGFX 1.2.7 (pantalla y táctil), licencia FreeBSD y MIT.
- Si5351Arduino, de Etherkit, licencia GPL 3.
- Parche de SSB para el Si4732, de Vadim Afonkin. Se toma de la librería PU2CLR SI4735 al compilar y no está en esta carpeta. No es software libre y su autor no quiere que se use con fines comerciales: las imágenes compiladas lo incluyen, así que no las vendas.
- Barlow y Barlow Semi Condensed (tipografías), licencia OFL 1.1.
- `esptool-js` 0.8.0, de Espressif, licencia Apache 2.0.
- `web/src/stubs`: programas auxiliares de `esptool-legacy-flasher-stub` v1.11.1, de Espressif, licencia GPL 2 o posterior. Código: https://github.com/espressif/esptool-legacy-flasher-stub
