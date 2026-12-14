# Matriarch Lab 0.1

Prototipo experimental independiente en C++20 y JUCE 8.0.6. La referencia de diseño es el Matriarch Classic. Los modelos son originales y provisionales. No hay validación electroacústica contra una unidad física ni afiliación al fabricante.

![Captura del editor en Linux](Documentation/Panel.png)

## Probar el instrumento

La vista inicial reproduce Assets/Graphics/Panel.svg sin los dos rótulos comerciales. El teclado dibujado tiene 42 teclas. Arrastra verticalmente los mandos, usa Mayús para ajuste fino y doble clic para restablecer. La ventana negra superior abre presets. Clic derecho en el panel abre la vista avanzada con todos los parámetros y conexiones. Pulsa BACK para volver.

El dibujo contiene funciones que el motor aún no ofrece, como sincronización de osciladores y grabación. Algunos mandos comparten parámetro (PWM, ruido y cantidad de envolvente). Cutoff 2 controla la separación. Las ruedas y los botones de transporte dibujados no actúan como controles independientes. Los indicadores del SVG son fijos y el valor se muestra durante el arrastre. Las instrucciones de colores de conectores y de secuenciador que siguen corresponden a la vista avanzada.

Conecta un teclado MIDI o usa el teclado inferior. Baja el volumen del monitor antes de usar Drone, resonancia alta o realimentación. El preset Dark Drone suena sin pulsar una tecla. Init vuelve al punto de partida.

- **Paraphonic Chords** distribuye notas entre cuatro VCO con envolventes comunes. Voices selecciona 1, 2 o 4 grupos.
- **Modular FM** conecta VCO2 a AttIn1 y Att1 a Pitch1. El control Atten1 determina la profundidad y el signo. Arrastra desde la fila naranja hasta una entrada blanca. Pulsa la entrada para desconectar. Cables alterna la visibilidad.
- **Acid Sequence** reproduce ocho pasos en corcheas mientras se mantiene una nota. Step1–8 ajustan desplazamientos en semitonos y −25 introduce un silencio. Arp recorre las notas en orden de pulsación.
- **Open / Save as** leen y escriben el estado del proyecto. Usa la extensión .mlab. El DAW también recibe los parámetros, cables y patrón. No se conservan muestras del delay ni fases transitorias.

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
