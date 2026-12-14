# Estudio del motor y decisiones de modelado

## Evidencia antes de la implementación

Revisión de partida 9c5b817. El [inventario](../COMPONENT_BOM.csv) registra referencias comunicadas por terceros. No hay revisión de placa, esquema completo ni capturas de laboratorio que permitan identificar valores de este instrumento. Los C348 y C355 de 1,2 nF reportados no bastan para fijar un polo sin la resistencia equivalente. La hipótesis de un amplificador JFET TL074, comparador LM393, interruptor CD4066, diodo 1N4148, VCA SSI2164, transistores bipolares y BBD MN3005 sigue abierta. El banco SPICE del proyecto contrasta el RC ideal y el diodo aislado. No valida ninguno de esos números de parte.

- [MoogLadders, comparativa técnica](https://github.com/ddiakopoulos/MoogLadders/tree/a968ec6ddfe1cf9b228faea277cb0e66a060639a) describe cuatro polos con retorno negativo e identifica familias de soluciones. No garantiza estabilidad en todos los extremos. Se conserva la discretización trapezoidal del proyecto y su lazo implícito con iteración acotada. Se propone limitar la corriente diferencial de cada celda y propagar la derivada de las cuatro al solver. El ensayo de pequeña señal y la autooscilación permiten contrastar esta reducción.
- [Synth Secrets 22](https://github.com/micjamking/synth-secrets/blob/2bf08cffdfe4b1ac6d1d0d539bf274329515f409/part-22.md) expone la transferencia de muestras y el cambio de tiempo por reloj. La [documentación de ChowDSP](https://github.com/Chowdhury-DSP/chowdsp_utils/blob/e97b826ef3de0b0fd92b15cb2e286076f678d8b9/modules/dsp/chowdsp_dsp_utils/Delay/BBD/chowdsp_BBDDelayLine.h) confirma el uso de filtrado de entrada y salida y frecuencia de transferencia variable como estrategia de modelado. Se conserva la cadena propia de 4096 celdas equivalentes y Td = N / (2 Fclock). Pérdida acumulada, ancho de banda, saturación, acoplamiento y dispersión de reloj se modelan por canal. Falta medir el número real de etapas.
- El [registro de partida](../RESEARCH.md) justifica mantener el integrador de VCO con reset, mezclador bipolar sesgado y acoplamiento RC, dos envolventes RC y VCA exponencial. Se introducirán errores de seguimiento y amplitud por VCO, límite de pendiente efectivo, antialias de las esquinas y reinicios, variación del sesgo y escala de corriente del mixer, dispersión de constantes RC y diferencias de control y nivel en VCA. El ruido de circuito se inyectará en las etapas correspondientes.
- [Mapa de patching independiente](https://github.com/jewelbox81/matriarch-patch-app/blob/0c6d47e8af8e00523028b931acb35c108e24a937/index.html) y [ajustes globales](https://github.com/mreid/matriarch-editor/blob/06ed1f4c80c80903ce8566caa8440b654526b3c8/js/parameters.js) identifican entradas y salidas de control. Falta verificar escalas y prioridades con el aparato.

El modelo de unidad será reproducible, con tolerancias fijas y semillas dinámicas distintas, variación ligada a la asignación real de nota y deriva filtrada suave. Todos los límites propuestos son hipótesis conservadoras para ensayos. No hay variables ambientales. La constante de voltaje térmico de la ecuación bipolar se mantiene fija.

## Implementación 0.2 y límites experimentales

La versión 1 de fabricación asigna una dirección estable a cada uno de los 49 grupos de componentes. La diferencia de dos valores uniformes de 16 bits, dividida por 65535, produce una distribución triangular acotada entre −1 y 1 que favorece errores pequeños. Se multiplica por Analog Amount y Component Tolerance. Los valores siguientes son **límites de diseño con ambos controles al máximo**, elegidos para evitar que la unidad sustituya al ajuste musical del patch. Cada desviación queda fija hasta cambiar la unidad. Se interpola el paso entre perfiles en 50 ms.

|Grupo|Límites provisionales por lado|
|---|---|
|Cada VCO|3 cents de offset, 0,7 cents por octava de seguimiento, 1,4 puntos de ciclo útil, 2,5 % de amplitud y 0,8 puntos de simetría triangular|
|Mezclador|0,024 de sesgo normalizado, 3,5 % de ganancia de entrada y 5 % de frecuencia de acoplo|
|Cada ADSR|3,5 % de tiempo común a las ramas de carga y descarga, 0,8 % de nivel y 0,006 de margen de carga|
|Cada ladder|2,4 % de corte, 1,8 % de retorno y 4 % de coeficiente no lineal de las celdas|
|Cada VCA|1,2 % de pendiente y 1,6 % de nivel|
|Cada BBD|0,2 % de tiempo nominal, 0,8 % de transferencia acumulada y 3 % de ancho de banda|
|Cada salida|1,2 % de nivel y 2,5 % de posición del polo de salida|

Recalibrate suprime progresivamente offset y error de escala del VCO con constante de 20 ms y conserva el perfil. Randomize Unit elige otra semilla de fabricación. Reinicializar el motor reinicia las fases, los generadores y la carga almacenada. Durante la interpretación normal los cuatro integradores siguen funcionando incluso sin tecla. La sierra y los pulsos usan corrección PolyBLEP. El triángulo aplica PolyBLAMP en esquinas y el reset del esclavo usa el instante fraccionario del cruce del maestro. Son aproximaciones de longitud limitada, especialmente en PWM rápido y sincronización extrema.

Los generadores dinámicos separados de ruido del mezclador, amplificadores, BBD, generador musical, S&H y patrón se derivan de la semilla de interpretación. La deriva usa objetivos aperiódicos filtrados, una componente común de 1,9 s y dos individuales por VCO. La desviación máxima teórica de deriva es 3,11 cents a intensidad máxima. Pitch Variance añade hasta 2 cents por asignación, con transición de 4 ms. El contador de ataques por nota evita reasignar la variación a un VCO que conserva su nota al entrar otra voz.

El solver de los cuatro polos limita la corriente diferencial de cada etapa con una función algebraica suave. Actualiza la pendiente de la cadena y resuelve el retorno de la entrada con hasta diez evaluaciones de Newton acotadas. El delay interpola la entrada al transferir carga y aplica la eficiencia acumulada al leer la última celda. La ganancia del BBD, sus polos, el acoplo de reloj y el límite de salida siguen pendientes de calibración. Las fuentes Eurorack representan la mezcla anterior al volumen y filtro de salida. El desfase interno de un cable es de una muestra. Las señales continuas cambian de ruta con un fundido de 2 ms y los disparos responden al flanco. Las magnitudes continuas del panel se suavizan con constante de 5 ms.

## Regresión y rendimiento local

Se ejecutó `g++ -O2 -std=c++20 -I Source Tests/DSP/analog.cpp -o /tmp/analog-finish && /tmp/analog-finish` en Linux x86_64 y se repitió con `-O3 -ffp-contract=fast -march=native`. Ambas compilaciones pasaron las aserciones. Los resultados son del software a 48 kHz salvo indicación expresa.

|Ensayo|Resultado|
|---|---|
|VCO a 5 kHz|Fundamentales de triángulo, sierra, cuadrada y pulso de 0,7820, 0,6142, 1,2284 y 0,5577 de pico por proyección. La componente plegada a 23 kHz de la sierra bajó 8,75 dB frente a la rampa directa. Es un único bin, no un índice total de aliasing.|
|Afinación|A4 de la unidad 1 durante un segundo con valores de partida entre −0,210 y +0,062 cents. Con Analog Amount cero se comprobó 440 y 880 Hz y FM lineal hasta 1320 Hz.|
|Mezclador|Una, dos y cuatro fuentes coherentes de 200 Hz a 0,2 y drive 2 dieron fundamentales de 0,5734, 0,9291 y 1,1752 de pico. En el último caso H2 y H3 midieron 0,0496 y 0,2453. Dos senos de 200 y 670 Hz a 0,7 dieron intermodulación a 270 Hz de 0,1877.|
|Ladder|La prueba adicional `Tests/DSP/response.cpp` pasó a 96 kHz con error inferior a 0,001 dB frente al modelo bilineal de pequeña señal. Autooscilación a 48 kHz con RMS de 0,09777.|
|ADSR, VCA y estéreo|El retrigger conservó la carga y se comprobó legato. Se verificaron ENV, SPLIT y DRONE, ganancia de −20 dB y cierre a −160 dB. Con igual ajuste y ruido de circuito cero la diferencia estéreo de la cadena seca en DRONE fue −48,02 dB respecto al canal izquierdo con Analog Amount 0,45.|
|BBD|Con 250 ms y retorno 0,65 las tres sumas de cuadrados fueron 15,15, 4,95 y 1,63. La energía a 5500 Hz cayó 9,34 dB al pasar de 100 a 500 ms. Ruido y fuga de reloj aislados a escala unitaria dieron RMS 4,56 × 10⁻⁵ y 2,33 × 10⁻⁵. Con retorno 1,15 y 20 ms la cola creció hasta RMS 0,0277 en los últimos 100 ms del ensayo de 2 s.|
|Reproducibilidad|Igualdad muestra a muestra para grupos de 127 y 512 muestras en el mismo binario con idénticos eventos. Cambiar cada semilla por separado altera el render. Con Analog Amount cero, generador musical desactivado y secuenciador inactivo, ambas semillas produjeron la misma señal.|
|Tiempo de ejecución|Una pasada del motor estéreo a 2× interno durante 48 000 muestras tardó 0,105 s con GCC -O2 y 0,087 s con -O3 en esta máquina. La duración incluye asignación del vector de prueba y lectura del canal izquierdo. Carece de la carga de una interfaz, el DAW y otras instancias.|

Los tiempos son orientativos. No se certifica identidad binaria entre arquitecturas ni se han caracterizado transitorios de todos los cambios discretos. La prueba por grupos programa eventos y cambios de control en los mismos índices de muestra. Los parámetros automatizados por el host se leen al inicio de cada bloque y pueden variar de posición si el DAW cambia su segmentación. Quedan por medir tolerancias, saturación, niveles de CV, leyes de control, ruido y respuesta estéreo contra varias unidades físicas.
