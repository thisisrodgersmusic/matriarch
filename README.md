# Matriarch Lab 0.2.0

Sintetizador parafónico experimental en C++20 y JUCE 8.0.6. El panel se ha redibujado a partir de la fotografía frontal, sin logotipos ni marca de agua. El instrumento es independiente del fabricante. Quedan pendientes las mediciones contra una unidad física.

![Panel principal](Documentation/Panel.png)

## Tocar y editar

El panel, los presets y las 49 teclas comparten una vista. Conecta un teclado MIDI o toca las teclas de la pantalla, de MIDI 36 a 84. Las ruedas controlan pitch bend y modulación. Empieza con el volumen bajo, especialmente al usar Drone, resonancia o realimentación altas. Dark Drone suena sin pulsar una tecla.

- Arrastra un mando arriba o abajo. Mayús permite ajustar con precisión y el doble clic recupera el valor inicial. El extremo derecho de la franja azul muestra el valor. Usa ⌘Z y ⇧⌘Z para deshacer y rehacer la última edición.
- Opción o Alt da acceso a un segundo ajuste. Rate/Div controla la duración de la puerta, Pitch Amt la sensibilidad a la velocidad, Octave 1 la afinación del primer VCO, Noise la saturación y Main Volume la calidad de sobremuestreo.
- En **Modular FM** el VCO2 alimenta el primer atenuador, cuya salida modula el tono del VCO1. Arrastra entre una salida y una entrada para conectar. Pulsa una entrada para retirar el cable. En los dos múltiplos la entrada está arriba a la izquierda. **REAR** muestra las conexiones posteriores en el espacio del teclado. Arrastra una entrada ocupada hasta otra para mover el cable. Usa clic derecho para cambiar el color, **HIDE** para ocultarlos y **CLEAR** para desconectarlos.
- **Paraphonic Chords** reparte las notas entre cuatro osciladores que comparten envolventes. Voice Mode selecciona uno, dos o cuatro grupos.
- El selector Mode recorre teclado libre, arpegiador, secuenciador y grabación. La franja muestra KEYS, ARP, SEQ o REC al pulsarlo. En REC, toca ocho notas en pantalla, con el do central como referencia. Sequence elige uno de cuatro patrones. Rest introduce un silencio, Tie prolonga el gate y Ratchet repite el paso. Pulsa Mode para salir. Para escuchar **Acid Sequence** mantén una tecla o usa Play. Hold retiene las notas virtuales. Usa dos pulsaciones en Tap para el tempo o en Sync/Tap para el tiempo del delay.

## Presets en la franja azul

**Fábrica** y **Clásicos** contienen 128 sonidos cada uno. **Init** queda aparte. Clásicos combina doce referencias musicales y didácticas con 116 estudios propios de síntesis. Consulta la [guía de escucha y fuentes](Research/Sources/BANKS.md).

1. Pulsa el nombre para abrir la [biblioteca](Documentation/Browser.png). Filtra por banco o categoría, escribe en el buscador y usa las flechas e Intro. Escape cierra el desplegable.
2. La estrella guarda el sonido en **Favoritos**. Un asterisco indica cambios. **Guardar** crea un archivo propio. Si el nombre existe, confirma con **Reemplazar**. El navegador permite duplicar, renombrar y borrar archivos individuales editables.
3. **Importar** acepta .matriarch y .matriarchbank. **Exportar banco** usa la lista filtrada. Puedes [generar sonidos con Python](Documentation/PRESET_FORMAT.md) y partir de los [ejemplos incluidos](Documentation/Examples). Las dos colecciones ya vienen integradas.
4. En macOS se guardan los archivos en `~/Library/Matriarch Lab/Presets/`. User contiene sonidos propios, Imported los individuales importados y Banks los bancos importados. Los .mlab antiguos permanecen en la raíz. Los favoritos se guardan en `~/Library/Matriarch Lab/Favorites`.
5. [Settings](Documentation/Settings.png) permite cambiar la escala del 50 al 200 %, la tolerancia, la deriva, el ruido y la unidad. Al cambiar de preset se mantienen la unidad y su calibración. **Restore reference** recupera las del sonido. El proyecto guarda también la vista y el [panel trasero](Documentation/Rear.png). Las fases instantáneas y las colas del delay no se guardan.

## Instalar en macOS

Abre la [compilación Universal macOS](https://github.com/thisisrodgersmusic/matriarch/actions/workflows/mac.yml) de la revisión deseada. Con la sesión de GitHub iniciada, descarga el artefacto **universal-lab**, descomprime el ZIP y abre **Matriarch-Lab-unsigned.pkg**. Incluye AU, VST3 y aplicación independiente para Apple Silicon e Intel, con objetivo macOS 11 o posterior. El paquete carece de firma de distribución y notarización. macOS puede bloquear su apertura.

## Compilar

CMake 3.22+, Git y un compilador C++20. La configuración inicial descarga JUCE a un commit fijo. Para usar un checkout local añade `-DFETCHCONTENT_SOURCE_DIR_JUCE=/ruta/JUCE`. El instrumento funciona sin red. En Linux se requieren ALSA, FreeType, Fontconfig, X11, Xrandr, Xinerama, Xcursor y OpenGL con sus cabeceras. En macOS usa Xcode y añade `-DCMAKE_OSX_ARCHITECTURES="arm64;x86_64" -DCMAKE_OSX_DEPLOYMENT_TARGET=11.0` al configurar.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel 4
ctest --test-dir build -C Release --output-on-failure
build/demo build/demo.wav
```

Con generadores multiconfiguración el ejecutable demo puede estar en build/Release. Elige un archivo de salida nuevo. La demo contiene Analog Bass, Acid Sequence, Paraphonic Chords, Modular FM y BBD Atmospheres, tres segundos por preset. Es una renderización directa del DSP.

Para trabajar sin JUCE, configura otro directorio con `-DPLUGIN=OFF`. En la máquina Codex Debian 13, desde la raíz, ejecuta `bash Scripts/Build/cloud.sh` una vez y `bash Scripts/Build/verify.sh` para compilar y probar en build-cloud. Los artefactos están en Matriarch_artefacts/Release dentro del directorio de compilación.

Consulta [el estado de compilación](BUILD_STATUS.md), [la validación](VALIDATION_REPORT.md), [las limitaciones](ASSUMPTIONS.md) y [el avance](DEVELOPMENT_PROGRESS.md).

Para regenerar el panel desde la raíz, ejecuta `node Scripts/Build/panel.mjs` con Inkscape y Nimbus Sans Narrow instalados. La compilación habitual utiliza el PNG y el mapa de controles ya incluidos. Para probar gestos y exportar una captura, ejecuta `build-cloud/host Documentation/Panel.png`.
