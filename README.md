# HamOS 25 para ATS25 Ultra

Firmware libre para la BULOTI ATS25 Ultra. En las versiones hasta la 0.7.4 se llamaba HamSO25.

| Carpeta o archivo | Qué es |
|---|---|
| `simulador.html` | HamOS 25 en el navegador, sin la radio |
| `web/index.html` | Web de backup, carga de firmware y pantalla de la radio en vivo |
| `firmware/` | Código en C++ |
| `docs/` | Datos de la radio y mapa de pines |
| `CHANGELOG.md` | Cambios de cada versión |

## Simulador

Abrí `simulador.html` con doble clic. Usa el mismo código de pantalla que la radio, con señales inventadas.

## Web de backup y firmware

Abrí `web/index.html` con Chrome o Edge en la computadora. Es un solo archivo y no necesita internet. Publicada en GitHub ofrece además cargar la última versión con un botón.

1. Prendé la radio, enchufala por USB y tocá **Conectar la radio**.
2. Tocá **Hacer el backup**. Al terminar se descarga un `.bin` con la memoria completa.
3. Guardá ese archivo en dos lugares, sin cambiarle el nombre. No lo publiques: puede incluir la activación y claves de Wi-Fi.

**Escribir en la radio** se habilita con un backup. Sirve para restaurarlo o para cargar una imagen completa en un solo `.bin`. Si la radio ya tiene HamOS 25, al cargar otra versión se conservan los ajustes, las memorias y las redes Wi-Fi.

**Pantalla de la radio** funciona solo con HamOS 25 cargado. Muestra la pantalla en vivo por el cable (desde la versión 0.4), saca capturas en PNG y graba video sin audio. También permite manejar la radio con el mouse o el teclado.

## Bandas

En **Bandas**, tocá **Editar** y después la banda. Se cambian el nombre, el modo, los límites y el paso. **Volver a la original** recupera esa banda y **Originales** las recupera todas.

## FT8, FT4 y JT65

En **Menú > Decodificar**, tocá el primer botón hasta llegar a **FT8**, **FT4** o **JT65**. La radio se pone sola en USB y en la frecuencia donde se juntan todos; **Otra banda** pasa a la siguiente. La perilla recorre los mensajes. Los llamados generales (CQ) salen en verde.

Cada fila muestra la hora UTC, la señal en dB, el tono en Hz y el mensaje. Con la hora de internet decodifica desde el primer turno completo. Sin hora exacta prueba distintos comienzos hasta encontrar el turno: puede tardar un par de minutos.

JT65 no necesita la hora: busca las señales a medida que llegan. Cada mensaje dura unos 47 segundos y aparece al terminar.

## Reloj con pila

Al prender, busca un DS3231, un DS1307 o un PCF8563 en el bus I2C (SDA 21, SCL 22). Si hay uno, toma la hora de ahí y lo corrige con la de internet. En **Menú > Reloj** se ve si lo encontró. No hace falta para usar la radio.

## Estado de las pruebas

| Parte | Probado en | En la radio real |
|---|---|---|
| Backup | ATS25 Ultra real y emulador | Sí |
| Carga de firmware | Emulador | Sí |
| Restauración del backup | Emulador | **No** |
| Pantallas y menús | Simulador, con miles de toques al azar | Se ven bien. Las correcciones de la 0.4 a la 0.8 están en prueba |
| Arranque de HamOS 25 | Emulador de ESP32 | Sí |
| Pantalla en vivo, captura y video | Firmware en el emulador, y web con una radio simulada | **No** |
| Conservar ajustes al cambiar de versión | Emulador, de la 0.3.1 a la 0.4 | **No** |
| Hora por internet | Solo compilado | **No** |
| Conexión a una red Wi-Fi | Solo compilado | Sí, en la 0.3.1 |
| Manejo del Si4732 y del mezclador | Chip simulado | **No** |
| Decodificadores de CW, RTTY y Feld Hell | Señales generadas | **No** |
| FT8 | 69 grabaciones reales de ft8_lib: 991 mensajes, contra 1048 de esa biblioteca. En ellas se probó también sin saber la hora | **No** |
| JT65 | Una grabación real de HF de WSJT-X: 8 mensajes. Señales generadas: 60 de 60 a −20 dB, 48 de 60 a −21 dB y ningún mensaje inventado en 200 minutos de ruido. Los distintivos con prefijo o sufijo (`KP4/K1ABC`) están **sin revisar** | **No** |
| FT4 | Señales generadas y una grabación real de WSJT-X: 5 mensajes | **No** |
| Reloj con pila | Chips simulados | **No** |
| SSTV | 18 modos contra audio de PySSTV, con ruido y sintonía corrida. Robot 72 y Wraase SC2-60 están, sin probar | **No** |
| Fax meteorológico | Señal generada | **No** |
| Bluetooth, propagación, ajustes por la web de la radio, LNA, batería | Solo compilado | **No** |

## Falta respecto de H-RADIO

- Los decodificadores que H-RADIO nombra ya están todos.

## Pruebas

Están en `firmware/test`: interfaz (`ui_test.mjs` y `rules_test.cpp`), pantalla en vivo (`live_test.cpp`), chip de radio (`radio_test.cpp`), FT8 y FT4 (`ft8_test.cpp`), JT65 (`jt65_test.cpp`), velocidad real del audio (`pace_test.cpp`), reloj con pila (`rtc_test.cpp`), texto (`decoder_test.cpp`), imágenes (`image_test.cpp`), SSTV (`sstv_make.py` y `sstv_test.cpp`) y propagación (`solar_test.cpp`).

## Compilar

- Firmware: con PlatformIO, `pio run` dentro de `firmware`. La imagen completa queda en `.pio/build/ats25-ultra/firmware.factory.bin`.
- Simulador: con Emscripten, `firmware/sim/build.sh`.
- Web: `npm install` y `npm run build` dentro de `web`.

Para otra radio se copia `firmware/src/boards/ats25_ultra.h`, se cambian los pines y se agrega una sección en `platformio.ini`.

## Publicar una versión

1. Cambiá `APP_VERSION` en `firmware/src/ui/ui.h`.
2. Agregá arriba en `CHANGELOG.md` una sección con ese número, por ejemplo `## 0.9`.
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
