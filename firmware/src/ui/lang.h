// Todos los textos de la pantalla. Para sumar un idioma: una columna más acá y su nombre en LANG_NAMES.
#pragma once
#include <stdint.h>

enum Lang : uint8_t { ES, EN, LANG_COUNT };
constexpr const char* LANG_NAMES[LANG_COUNT] = {"Español", "English"};

#define TEXTS(X)                                                                      \
  X(AUDIO, "Audio en vivo", "Live audio")                                             \
  X(BAND_SCOPE, "Banda por barrido", "Band sweep")                                    \
  X(SCOPE, "Osciloscopio", "Oscilloscope")                                            \
  X(EXPAND, "Ampliar", "Expand")                                                      \
  X(SHRINK, "Reducir", "Shrink")                                                      \
  X(SWEEPING, "Barriendo, sin audio", "Sweeping, no audio")                           \
  X(NOT_SWEPT, "Sin barrer", "Not swept yet")                                         \
  X(SWEEP_HINT, "Tocá Barrer para ver las señales de alrededor", "Tap Sweep to see nearby signals") \
  X(AGO, "Hace %d s", "%d s ago")                                                     \
  X(SPAN_AUDIO, "0 a %d kHz", "0 to %d kHz")                                          \
  X(PER_DIV, "3 ms por división", "3 ms per division")                                \
  X(FILTER, "Filtro", "Filter")                                                       \
  X(STEP, "Paso", "Step")                                                             \
  X(MODE, "Modo", "Mode")                                                             \
  X(BAND, "Banda", "Band")                                                            \
  X(BANDS, "Bandas", "Bands")                                                         \
  X(BAND_DOWN, "Banda −", "Band −")                                                   \
  X(BAND_UP, "Banda +", "Band +")                                                     \
  X(MEMORY, "Memoria", "Memory")                                                      \
  X(MENU, "Menú", "Menu")                                                             \
  X(SWEEP, "Barrer", "Sweep")                                                         \
  X(STOP, "Parar", "Stop")                                                            \
  X(CENTER_IT, "Centrar", "Center")                                                   \
  X(CLOSE, "Cerrar", "Close")                                                         \
  X(PAGE, "%d de %d", "%d of %d")                                                     \
  X(ON, "Sí", "On")                                                                   \
  X(OFF, "No", "Off")                                                                 \
  X(NO_AUDIO, "Sin audio", "No audio")                                                \
  X(DELETE_ONE, "Borrar", "Delete")                                                   \
  X(CLEAR, "Limpiar", "Clear")                                                        \
  X(TYPE_FREQ, "Escribí la frecuencia", "Type the frequency")                         \
  X(NEED_FREQ, "Escribí una frecuencia", "Type a frequency first")                    \
  X(OUT_OF_RANGE, "Esa frecuencia está fuera de rango", "That frequency is out of range") \
  X(AGC_ON, "AGC activado", "AGC on")                                                 \
  X(AGC_OFF, "AGC desactivado", "AGC off")                                            \
  X(SHOT_OK, "Captura lista", "Screenshot saved")                                     \
  X(LANGUAGE, "Idioma", "Language")                                                   \
  X(MEMORIES, "Memorias", "Memories")                                                 \
  X(SHOT, "Captura", "Screenshot")                                                    \
  X(DISPLAY_SET, "Pantalla", "Display")                                               \
  X(BATTERY, "Batería", "Battery")                                                    \
  X(ABOUT, "Información", "About")                                                    \
  X(BLUETOOTH, "Bluetooth", "Bluetooth")                                              \
  X(WIFI, "Wi-Fi y web", "Wi-Fi and web")                                             \
  X(DECODE, "Decodificar", "Decode")                                                  \
  X(STATIONS, "Emisoras", "Stations")                                                 \
  X(ALARMS, "Alarmas", "Alarms") \
  X(BAD_MODE, "Ese modo no va en esta frecuencia", "That mode does not fit this frequency") \
  X(NO_BAND, "Ninguna banda tiene esa frecuencia", "No band has that frequency") \
  X(RECEPTION, "Recepción", "Reception") \
  X(SOUND, "Sonido", "Sound") \
  X(CLOCK, "Reloj", "Clock") \
  X(SCAN, "Búsqueda", "Scan") \
  X(SYSTEM, "Equipo", "System") \
  X(AGC, "AGC automático", "Automatic AGC") \
  X(ATT, "Atenuador", "Attenuator") \
  X(LNA, "Amplificador de antena", "Antenna amplifier") \
  X(AVC, "Ganancia máxima", "Maximum gain") \
  X(SOFT_MUTE, "Silencio suave", "Soft mute") \
  X(STEREO, "FM estéreo", "FM stereo") \
  X(RDS, "RDS", "RDS") \
  X(DEEMPH, "Deénfasis de FM", "FM de-emphasis") \
  X(US50, "50 µs", "50 µs") \
  X(US75, "75 µs", "75 µs") \
  X(ANT_CAP, "Sintonía de antena", "Antenna tuning") \
  X(AUTO, "Auto", "Auto") \
  X(BFO_CAL, "Corrección de SSB", "SSB correction") \
  X(CW_PITCH, "Tono de CW", "CW pitch") \
  X(BEEP, "Sonido al tocar", "Touch sound") \
  X(MUTE_START, "Arrancar en silencio", "Start muted") \
  X(SLEEP, "Apagar el audio en", "Turn audio off in") \
  X(BRIGHT, "Brillo", "Brightness") \
  X(SAVER, "Apagar pantalla en", "Turn screen off in") \
  X(PALETTE, "Colores del waterfall", "Waterfall colors") \
  X(PAL_CLASSIC, "Clásico", "Classic") \
  X(PAL_FIRE, "Fuego", "Fire") \
  X(PAL_GREY, "Gris", "Gray") \
  X(PAL_GREEN, "Verde", "Green") \
  X(DIGITS, "Color de frecuencia", "Frequency color") \
  X(COL_WHITE, "Blanco", "White") \
  X(COL_AMBER, "Ámbar", "Amber") \
  X(COL_CYAN, "Celeste", "Cyan") \
  X(COL_GREEN, "Verde", "Green") \
  X(FLIP, "Pantalla al revés", "Upside down") \
  X(CLK_SOURCE, "Poner en hora", "Set the clock") \
  X(CLK_AUTO, "Automático", "Automatic") \
  X(CLK_HAND, "A mano", "By hand") \
  X(C_NONE, "Sin hora: conectá el Wi-Fi o ponela a mano", "No time: join Wi-Fi or set it by hand") \
  X(C_HAND, "Hora puesta a mano", "Time set by hand") \
  X(C_RDS, "Hora tomada de la emisora (RDS)", "Time from the station (RDS)") \
  X(C_NET, "Hora tomada de internet", "Time from the internet") \
  X(C_RTC, "Hora tomada del reloj con pila", "Time from the battery clock") \
  X(CLK_KEPT, "Al apagar, la guarda el reloj %s", "The %s clock keeps it when off") \
  X(CLK_LOST, "Al apagar la radio, la hora se pierde", "The time is lost when the radio is off") \
  X(TIMEZONE, "Huso horario", "Time zone") \
  X(HOUR, "Hora", "Hour") \
  X(MINUTE, "Minutos", "Minutes") \
  X(THRESH, "Parar con señal", "Stop at signal") \
  X(DWELL, "Quedarse", "Stay for") \
  X(ALARM, "Alarma", "Alarm") \
  X(ALARM_DO, "Al sonar", "When it rings") \
  X(DO_BEEP, "Pitido", "Beep") \
  X(DO_RADIO, "Prender radio", "Turn radio on") \
  X(BT_OFF, "Apagado", "Off") \
  X(BT_TX, "A auriculares", "To headphones") \
  X(BT_RX, "Como parlante", "As a speaker") \
  X(B_OFF1, "A auriculares: escuchás la radio en ellos", "To headphones: hear the radio on them") \
  X(B_OFF2, "Como parlante: el celular suena en la radio", "As a speaker: your phone plays here") \
  X(B_OFF3, " ", " ") \
  X(B_TX1, "Módulo encendido", "Module is on") \
  X(B_TX2, "Poné los auriculares en modo de emparejar", "Put the headphones in pairing mode") \
  X(B_TX3, "Dejalos cerca: se conectan solos, sin lista", "Keep them close: they join by themselves") \
  X(B_RX1, "Módulo encendido, la radio queda en silencio", "Module is on, the radio is muted") \
  X(B_RX2, "Buscá la radio en el Bluetooth del celular", "Look for the radio in your phone's Bluetooth") \
  X(B_RX3, "Al apagar la radio vuelve a Apagado", "It goes back to Off when the radio is off") \
  X(WIFI_OFF, "Apagado", "Off") \
  X(WIFI_NET, "A una red", "Join a network") \
  X(WIFI_AP, "Red propia", "Own network") \
  X(PICK_NET, "Elegir red", "Pick a network") \
  X(KNOB_REV, "Invertir la perilla", "Reverse the knob") \
  X(KNOB_STEP, "Pulsos por paso", "Pulses per step") \
  X(CALIBRATE, "Calibrar el táctil", "Calibrate touch") \
  X(FACTORY, "Volver a fábrica", "Factory reset") \
  X(RESTART, "Reiniciar", "Restart") \
  X(DO_IT, "Abrir", "Open") \
  X(SURE, "Tocá otra vez para confirmar", "Tap again to confirm") \
  X(NEVER, "Nunca", "Never") \
  X(SEEK_UP, "Buscar arriba", "Seek up") \
  X(SEEK_DOWN, "Buscar abajo", "Seek down") \
  X(SCAN_BAND, "Recorrer la banda", "Scan the band") \
  X(SCAN_MEM, "Recorrer memorias", "Scan memories") \
  X(SCAN_SET, "Ajustes de búsqueda", "Scan settings") \
  X(SCANNING, "Buscando, tocá para parar", "Scanning, tap to stop") \
  X(NOTHING, "No se encontró nada", "Nothing found") \
  X(SAVE, "Guardar", "Save") \
  X(SAVED, "Memoria guardada", "Memory saved") \
  X(ERASED, "Memoria borrada", "Memory erased") \
  X(MEM_FULL, "No queda lugar", "Memory is full") \
  X(MEM_EMPTY, "Todavía no hay memorias", "No memories yet") \
  X(NAME_IT, "Nombre", "Name") \
  X(SPACE, "Esp", "Spc") \
  X(PASSWORD, "Clave de la red", "Network password") \
  X(LOOKING, "Buscando redes", "Looking for networks") \
  X(JOINING, "Conectando", "Connecting") \
  X(REVERSE, "Invertir", "Reverse") \
  X(FT_HINT, "Los mensajes aparecen al final de cada turno", "Messages show up at the end of each slot") \
  X(FT_HINT2, "Sin hora exacta: busco el turno, puede tardar", "No exact time: finding the slot, please wait") \
  X(FT_STATE, "%d de %d s   %d mensajes", "%d of %d s   %d messages") \
  X(FT_AUDIO, "Audio: nivel %d, %d muestras/s", "Audio: level %d, %d samples/s") \
  X(FT_LOW, "Llega poco audio: poné el volumen entre 42 y 50", "Low audio: set the volume between 42 and 50") \
  X(FT_HIGH, "Audio saturado: poné el volumen entre 42 y 50", "Audio overload: set the volume between 42 and 50") \
  X(FT_COUNT, "%d mensajes", "%d messages") \
  X(FT_HUNT, "Buscando el turno", "Finding the slot") \
  X(FT_BAND, "Otra banda", "Next band") \
  X(FT_OLD, "%d más nuevos abajo", "%d newer below") \
  X(DEC_HINT, "Sintonizá hasta ver letras claras", "Tune until the letters look clear") \
  X(WAITING, "Esperando una imagen", "Waiting for a picture") \
  X(RECEIVING, "Recibiendo", "Receiving") \
  X(COMPLETE, "Terminada", "Finished") \
  X(BEGIN, "Empezar", "Start") \
  X(ALIGN_HINT, "Tocá el borde de la imagen para alinearla", "Tap the edge of the picture to align it") \
  X(NO_MEMORY, "No hay memoria: apagá el Wi-Fi", "Not enough memory: turn Wi-Fi off") \
  X(NO_MEMORY2, "No hay memoria: reiniciá la radio", "Not enough memory: restart the radio") \
  X(NEEDLE, "Medidor de aguja", "Needle meter") \
  X(FM_FROM, "Comienzo de FM", "FM starts at") \
  X(FM_LOW, "64 MHz", "64 MHz") \
  X(FM_HIGH, "87,9 MHz", "87.9 MHz") \
  X(MW_STEP, "Onda media", "Medium wave") \
  X(MW_10, "América, 10 kHz", "Americas, 10 kHz") \
  X(MW_9, "Resto, 9 kHz", "Elsewhere, 9 kHz") \
  X(I_SOLAR, "Propagación en HF", "HF propagation") \
  X(L_SFI, "Flujo solar", "Solar flux") \
  X(L_SPOTS, "Manchas solares", "Sunspots") \
  X(L_AK, "Índices A y K", "A and K indices") \
  X(L_DATED, "Datos de", "Data from") \
  X(COND_GOOD, "buena", "good") \
  X(COND_FAIR, "regular", "fair") \
  X(COND_POOR, "mala", "poor") \
  X(COND_DAY, "Día %s, noche %s", "Day %s, night %s") \
  X(SOLAR_NET, "Se baja de internet: conectá el Wi-Fi", "Comes from the internet: connect Wi-Fi") \
  X(EDIT, "Editar", "Edit") \
  X(ORIGINALS, "Originales", "Originals") \
  X(EDIT_BAND, "Editar banda", "Edit band") \
  X(FROM, "Desde", "From") \
  X(TO, "Hasta", "To") \
  X(RESTORE_ONE, "Volver a la original", "Back to the original") \
  X(PICK_BAND, "Tocá la banda que querés cambiar", "Tap the band to change") \
  X(BAND_RANGE, "\"Desde\" tiene que ser menor que \"Hasta\"", "\"From\" must be lower than \"To\"") \
  X(RESTORE, "Restaurar", "Restore") X(RESTORED, "Bandas originales", "Original bands are back") \
  X(ALREADY, "Ya es la original", "Already the original") \
  X(W_OFF, "Apagado", "Off") \
  X(W_JOINING, "Conectando", "Connecting") \
  X(W_OK, "Conectado", "Connected") \
  X(W_AP, "Red propia encendida", "Own network is on") \
  X(W_FAIL, "No se pudo conectar", "Could not connect") \
  X(SOLAR_ASKING, "Pidiendo los datos", "Asking for the data") \
  X(SOLAR_FAIL, "No llegaron (%s), pruebo de nuevo", "No data (%s), trying again") \
  X(SPLASH, "Pantalla de inicio", "Start screen") \
  X(S_VERSION, "Versión %s para %s %s", "Version %s for %s %s") \
  X(S_LOOKING, "Buscando", "Looking for it") \
  X(S_MEMS, "%d guardadas", "%d saved") \
  X(S_FREE, "Software libre, licencia GPL 3", "Free software, GPL 3 license") \
  X(RINGING, "Alarma: tocá para apagarla", "Alarm: tap to stop it") \
  X(SLEEPING, "Audio apagado", "Audio is off") \
  X(I_DEVICE, "Equipo", "Device") \
  X(I_CIRCUIT, "Circuito", "Circuit") \
  X(I_FIRMWARE, "Firmware", "Firmware") \
  X(I_CHIP, "Chip de radio", "Radio chip") \
  X(I_STATUS, "Recepción actual", "Current reception") \
  X(I_WIFI, "Wi-Fi", "Wi-Fi") \
  X(I_RDS, "RDS", "RDS") \
  X(I_NET, "Red y batería", "Network and battery") \
  X(I_BANDS, "Bandas", "Bands") \
  X(I_CREDITS, "Créditos", "Credits") \
  X(L_MAKER, "Fabricante", "Manufacturer") \
  X(L_MODEL, "Modelo", "Model") \
  X(L_PARTS, "Componentes", "Components") \
  X(L_SERIAL, "Número de serie", "Serial number") \
  X(L_CPU, "Procesador", "Processor") \
  X(L_FLASH, "Memoria flash", "Flash memory") \
  X(L_PANEL, "Pantalla", "Display") \
  X(L_VERSION, "Versión", "Version") \
  X(L_BUILD, "Compilado", "Built") \
  X(L_HEAP, "Memoria libre", "Free memory") \
  X(L_TEMP, "Temperatura", "Temperature") \
  X(L_UPTIME, "Encendida hace", "Running for") \
  X(L_BATT_PIN, "Batería y carga", "Battery and charge") \
  X(L_KNOB, "Perilla", "Knob") \
  X(L_RESET, "Reset del Si4732", "Si4732 reset") \
  X(L_LIGHT, "Luz de pantalla", "Backlight") \
  X(L_DEC, "Decodificador", "Decoder") \
  X(L_SPEC, "Espectro de audio", "Audio spectrum") \
  X(L_MIXER, "Mezclador", "Mixer") \
  X(L_FOUND, "Responde", "Responding") \
  X(L_PART, "Integrado", "Part") \
  X(L_COMP, "Componente", "Component") \
  X(L_REV, "Revisión", "Revision") \
  X(L_PATCH, "Parche SSB", "SSB patch") \
  X(L_FREQ, "Frecuencia", "Frequency") \
  X(L_BANDMODE, "Banda y modo", "Band and mode") \
  X(L_CHIPF, "Frecuencia en el chip", "Frequency at the chip") \
  X(L_LO, "Oscilador", "Oscillator") \
  X(L_LEVEL, "Señal y ruido", "Signal and noise") \
  X(L_SQL, "Squelch", "Squelch") \
  X(L_GAIN, "AGC y atenuador", "AGC and attenuator") \
  X(L_NAME, "Emisora", "Station") \
  X(L_TYPE, "Tipo", "Type") \
  X(L_TEXT, "Texto", "Text") \
  X(L_TIME, "Hora de la emisora", "Station time") \
  X(L_STATE, "Estado", "State") \
  X(L_NET, "Red", "Network") \
  X(L_IP, "Dirección web", "Web address") \
  X(L_SIGNAL, "Señal", "Signal") \
  X(L_CHARGE, "Carga", "Charge")

enum Text : uint8_t {
#define X(id, es, en) T_##id,
  TEXTS(X)
#undef X
  T_COUNT
};
extern Lang lang;
const char* tr(Text t);
