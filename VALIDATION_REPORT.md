# Validación de 0.2.0

En Linux x86_64, `bash Scripts/Build/verify.sh` compiló VST3 y Standalone. CTest pasó 8 de 8 en 33,43 s con GCC y -O1. La versión anterior tenía seis pruebas y 25 programas contando Init. La prueba de tonos `python3 Tests/Regression/tones.py` pasó y produjo 5,00035 y 10,00039.

|Comprobación|Resultado|
|---|---|
|components, modules, response y routing|Pasaron las regresiones de componentes, frecuencias de muestreo, respuesta del ladder y rutas.|
|analog|Se comprobaron afinación, formas de onda, mixer, filtros, ADSR, VCA, BBD y reproducibilidad. [Resultados numéricos y rendimiento](Research/Analog.md).|
|render|257 nombres y firmas de audio distintas, energía positiva y salida finita y acotada. [Rangos por banco](Research/Sources/BANKS.md).|
|host|Estado anterior y actual, archivos, favoritos y aislamiento de la unidad. El límite inicial de semillas perdió precisión en JUCE. Se redujo el intervalo a 1–4 194 305 y se repitió la prueba con valores consecutivos.|
|exchange|Once archivos y tres bancos pasaron la ida y vuelta. Se rechazaron archivos malformados. También se validaron con jsonschema Draft 2020-12 y se ejecutó el ejemplo de la guía.|
|pluginval 1.0.4|VST3 Linux, nivel 5, semilla 7351, sin GUI. Resultado SUCCESS.|
|Editor|El modo gráfico de host ejecutó gestos y produjo las capturas siguientes. Se revisaron las cuatro posiciones de los cuatro VCO y la separación de las ruedas respecto de las etiquetas.|
|Mapas|El generador en modo --check confirmó 111 ajustes de sonido, 235 parámetros del host, 90 tomas, 23 posiciones de onda y 49 desviaciones.|

[50 %](Documentation/Panel856.png) · [100 %](Documentation/Panel.png) · [200 %](Documentation/Panel3424.png) · [Ondas](Documentation/Waveforms.png) · [Biblioteca](Documentation/Browser.png) · [Conexiones](Documentation/Rear.png) · [Ajustes](Documentation/Settings.png)

[Estado de la compilación universal](BUILD_STATUS.md). Las mediciones se refieren al software. Quedan pendientes la comparación con un aparato físico y la prueba interactiva en Logic Pro.

## Archivo histórico

### Validación y calibración 0.1.2

Linux x86_64, GCC 14.2, Release con -O1. Seis pruebas CTest pasaron en build-cloud. Cada resultado describe el modelo 0.1.2. Ningún valor es una medición de hardware.

|Prueba|Resultado|
|---|---|
|components|RC de 10 kΩ y 100 nF tras 1 ms a 48 kHz, 0,632121 V. Diodo genérico a 550 mV, 1,44454 µA. Comparador, limitación, switch, par y VCA dentro de sus aserciones.|
|modules|44,1 / 48 / 96 / 192 kHz. A 440 Hz el error acumulado de fase en un segundo fue inferior a 0,000001 ciclos. Delay fijado a 250 ms, umbral de 0,01 superado a las muestras 11027 / 12002 / 24005 / 48011, respectivamente. Se comprobó sustain, descarga y barrido resonante.|
|render|Init, 12 presets de fábrica y 12 clásicos con salida finita y RMS entre 0,00989 y 0,12978 a 48 kHz. Se probaron ida y vuelta, silencio, ligadura y repetición del cuarto patrón y arpegio con 60 notas. Pruebas de prioridad, sustain, feedback y retirada de nota.|
|host|Procesador JUCE instanciado directamente. Nota MIDI en la muestra 127. Máximo previo 4,51e−10, valor inicial 0,000149806 y pico posterior 0,199916 con mezcla de delay cero. Bloques de 512 y 79 muestras, double y float. Estado de parámetros, patrón y cableado recuperado.|
|response|LP y HP a 96 kHz, seis frecuencias entre 125 y 8000 Hz, error inferior a 0,001 dB respecto a la función bilineal ideal de cuatro polos con entrada de amplitud 0,001. LP a 4 y 8 kHz, −49,39 y −73,30 dB. Autooscilación tras impulso a resonancia máxima, RMS 0,09759. Compresión del mixer comprobada a dos niveles.|
|routing|Se conectó cada fuente a todas las entradas a la vez variando parámetros entre extremos en cuatro tasas. No se detectaron valores no finitos ni salida superior a escala completa. No demuestra equivalencia de rutas físicas.|

## Referencias independientes

Ejecutar `ngspice -b Simulation/SPICE/reference.cir`. Con ngspice 44.2 los resultados fueron 0,6321204 V y −1,444544 µA por la fuente. Temperatura nominal y de operación de 26,85 °C. El signo de SPICE refleja la orientación de la fuente. La herramienta local avisó que faltaba spinit y completó las medidas con los modelos del netlist. El test C++ compara con estos valores fijos.

Ejecutar `python3 Tests/Regression/tones.py` con NumPy. En una señal de referencia de 440 Hz con segundo armónico al 10 % y una segunda señal a +5 cents se midieron +5,00035 cents y 10,00039 % de THD. Dos compilaciones locales generaron demos idénticas con cmp.

## Comparación física pendiente

Registrar número de revisión, calentamiento, estado global, posición de cada potenciómetro, cableado, nivel de interfaz y frecuencia de muestreo. Grabar sin normalización y sin efectos la misma nota sostenida en ambos sistemas. Recortar tramos estacionarios equivalentes sin ataque y exportar en PCM16. Ejecutar por canal, por ejemplo para A4:

```sh
python3 Simulation/Python/compare.py equipo.wav modelo.wav 440 --channel 0
```

La comparación aplica ventana Hann, interpolación parabólica del pico y proyección sobre diez armónicos. El THD considera H2 a H10. No usar para acordes o barridos. Medir también impulsos, PWM, hard sync, FM, envolventes y decaimiento de repeticiones. Los objetivos de 1 cent, 0,5 dB de respuesta, 1 dB en armónicos y 3 % de duración no se han contrastado con un Matriarch.

## Editor y archivos 0.1.2

Se ejecutó `bash Scripts/Build/verify.sh` en Linux. La prueba host comprueba índices de parámetros antiguos, restauración de un estado anterior a 0.1.2, conservación del rango normalizado de los cables, bancos, categorías, estrella persistente, guardado, bloqueo de sobrescritura y recuperación en otra instancia de la biblioteca. El estado de prueba incorpora una conexión nueva y un paso del tercer patrón.

Con `build-cloud/host Documentation/Panel.png` se simuló el paso de tecla blanca a negra, su liberación, la conexión y desconexión de un cable, una salida alternativa, un fader, Sync, cambio de banco, filtrado por categoría y edición de nombre con cancelación. Se comprobaron píxeles de los módulos y teclas a 856, 1284 y 1712 píxeles de ancho. Se revisó visualmente la captura a 1712 × 752. Estas pruebas se ejecutan directamente en el editor JUCE. Quedan pendientes pruebas manuales en Logic y cotejo con el instrumento físico.
