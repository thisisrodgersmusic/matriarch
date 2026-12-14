# Matriarch Lab 0.1.2

Sintetizador parafónico experimental en C++20 y JUCE 8.0.6. El panel se ha redibujado a partir de la fotografía frontal, sin logotipos ni marca de agua. El instrumento es independiente del fabricante. Quedan pendientes las mediciones contra una unidad física.

![Editor con el programa Jump](Documentation/Panel.png)

## Tocar y editar

El panel, los presets y las 49 teclas comparten una vista. Conecta un teclado MIDI o toca las teclas de la pantalla, de MIDI 36 a 84. Las ruedas controlan pitch bend y modulación. Empieza con el volumen bajo, especialmente al usar Drone, resonancia o realimentación altas. Dark Drone suena sin pulsar una tecla.

- Arrastra un mando arriba o abajo. Mayús permite ajustar con precisión y el doble clic recupera el valor inicial. El extremo derecho de la franja azul muestra el valor. Usa ⌘Z y ⇧⌘Z para deshacer y rehacer la última edición.
- Opción o Alt da acceso a un segundo ajuste. Rate/Div controla la duración de la puerta, Pitch Amt la sensibilidad a la velocidad, Octave 1 la afinación del primer VCO, Noise la saturación y Main Volume la calidad de sobremuestreo.
- En **Modular FM** el VCO2 alimenta el primer atenuador, cuya salida modula el tono del VCO1. Arrastra entre una salida y una entrada para conectar. Pulsa una entrada para retirar el cable. En los dos múltiplos la entrada está arriba a la izquierda. Con Opción o Alt, CV Out ofrece Wheel, Vel Out ofrece Pressure y VCF 1/2 Out ofrecen Delay L/R.
- **Paraphonic Chords** reparte las notas entre cuatro osciladores que comparten envolventes. Voice Mode selecciona uno, dos o cuatro grupos.
- El selector Mode recorre teclado libre, arpegiador, secuenciador y grabación. La franja muestra KEYS, ARP, SEQ o REC al pulsarlo. En REC, toca ocho notas en pantalla, con el do central como referencia. Sequence elige uno de cuatro patrones. Rest introduce un silencio, Tie prolonga el gate y Ratchet repite el paso. Pulsa Mode para salir. Para escuchar **Acid Sequence** mantén una tecla o usa Play. Hold retiene las notas virtuales. Usa dos pulsaciones en Tap para el tempo o en Sync/Tap para el tiempo del delay.

## Presets en la franja azul

**Fábrica** conserva Init y los doce presets originales. **Clásicos** contiene otras doce interpretaciones. Consulta las [referencias, decisiones de síntesis y sugerencias para tocarlas](Research/Sources/CLASSICS.md).

1. Pulsa el banco y usa las flechas junto a **Todos** para recorrer las categorías con sonidos. Las flechas junto al nombre cambian de preset. También puedes usar la rueda del ratón.
2. Pulsa la estrella para añadir o quitar el sonido de **Favoritos**. Un asterisco junto al nombre indica cambios desde la carga.
3. Pulsa **Guardar**, escribe el nombre en la misma franja, elige una categoría y pulsa **Confirmar** o Intro. Si ya existe, pulsa **Reemplazar** para confirmar. Escape o **Cancelar** conserva el sonido en edición. Tus archivos aparecen en **Propios**.
4. En macOS los archivos se guardan en `~/Library/Matriarch Lab/Presets` y las estrellas en `~/Library/Matriarch Lab/Favorites`. Para importar un archivo compatible, copia el .mlab en Presets y vuelve a pulsar Propios. El proyecto del DAW guarda los parámetros, el patrón y los cables. La cola del delay y las fases instantáneas se reinician.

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
