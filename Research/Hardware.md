# Del instrumento al preset

## Evidencia y límites

La fotografía frontal aportada al proyecto orienta la posición y la rotulación. Para los conectores se cotejaron los 90 identificadores del [diagrama independiente de patching](https://github.com/jewelbox81/matriarch-patch-app/blob/0c6d47e8af8e00523028b931acb35c108e24a937/index.html). [ports.csv](ports.csv) vincula cada `reference_id` con un punto gráfico. Coinciden las direcciones de las 82 tomas que el diagrama clasifica como entrada o salida. Las otras ocho pertenecen a dos múltiples pasivos. Las coordenadas corresponden al dibujo virtual. No se pudo consultar el [manual oficial](https://cdn.inmusicbrands.com/Moog/Matriarch/Matriarch_Manual_012023.pdf) ni verificar el plano trasero acotado o el esquema de una revisión concreta.

Los [ajustes globales documentados por terceros](https://github.com/mreid/matriarch-editor/blob/06ed1f4c80c80903ce8566caa8440b654526b3c8/js/parameters.js#L106-L168) describen ajustes de reloj, CV bipolar o unipolar y gates de 5 o 10 V. El plugin utiliza su propia configuración fija. Las [pruebas independientes con firmware 1.3.0](https://github.com/benjamindehli/matriarch-firmware-fixes/blob/1dba2ea9d7eb6afbfdbf48a48463aa4ab1c6c773/README.md) describen retardos de liberación de unos 125 ms en parafonía con otras notas sostenidas. Es una observación ajena y dependiente del firmware. Al comparar una transcripción conviene comprobar por separado legato, staccato y pedal.

### Componentes

El [inventario](../COMPONENT_BOM.csv) contiene hipótesis por verificar en placa. Se desconoce la revisión. [Analog.md](Analog.md) recoge la bibliografía de modelos de circuito y los límites de las pruebas SPICE.

| Evidencia | Referencia y consecuencia |
|---|---|
| Datos de componente | La [ficha Xvive MN3005, pág. 2](https://github.com/modularev/BBD-Delay/blob/59b89c1f31b34522ee40fcb6d498e9ee9cb7cf17/Datasheets/XVIVE%20AUDIO%20MN3005.pdf) especifica 4096 etapas y 20,48–204,8 ms. Con dos transferencias por ciclo, 4096 / (2 × 10000) = 204,8 ms. El modelo usa 4096 etapas equivalentes por lado y extiende el intervalo a 20–1500 ms. Quedan sin confirmar la identidad y el número de chips físicos. |
| Partes reportadas | TL074 en U5/U13 para CV y FM, LM393 para pulsos, CD4066 para conmutación, SSI2164 para ganancia, BJT en mixer y ladder, 1N4148 en D4 para protección. D8/D12/D16 y los operacionales U39A/B y U40 quedan sin identificar. |
| Valores reportados | C348/C355 de 1,2 nF, C347/C354 de 270 pF y C301/C302/C15/C18/C19/C24 de 470 pF. Se desconoce qué posiciones usan C0G. Faltan resistencias equivalentes para calcular polos con 1/(2πRC), ganancias y polarización. |
| Modelo reducido | Las tolerancias, correlaciones, semillas y desviaciones por instancia se detallan en [ANALOG_ENGINE_MAP](../Documentation/ANALOG_ENGINE_MAP.json). Sus amplitudes son experimentales. |

## Panel posterior y conexiones

El panel agrupa los 16 puntos traseros en el orden del diagrama desplegado. La separación se adaptó al espacio disponible. Cambiar de cara conserva el grafo. Cada cable guarda el panel de sus dos extremos, incluso cuando coinciden. La vista y el color carecen de efecto eléctrico.

| Grupo de izquierda a derecha | Función virtual |
|---|---|
| ClockOut, Reset, Run, ClockIn | Pulso de paso, reinicio por flanco ascendente, habilitación por nivel y avance por flanco ascendente del ARP/SEQ. El jack frontal Clock modifica la tasa interna a 1 V/oct. |
| KBGate, Pressure, KBVelocity, KBCV, Wheel, Expression | Gate del teclado, presión de canal, velocidad, última nota respecto de MIDI 60 a 1 V/oct limitada a ±5 V, CC1 y CC11. Las salidas frontales Pitch, Gate y Velocity siguen el patrón activo. |
| Feedback2, DelaySync, DelayR, DelayL | El CV derecho sustituye al CV común y se suma al mando de feedback a 0,2/V. Sync mide el periodo entre flancos. R y L entregan solo el efecto. |
| EuroR, EuroL | Mezcla estéreo después del delay, antes del volumen y el filtro de salida. |

El instrumento entrega audio estéreo al anfitrión y recibe MIDI. La entrada de audio externa, las salidas físicas principales, de auriculares y Eurorack, el pedal, MIDI DIN IN/OUT/THRU, USB y la alimentación no aparecen como buses de cableado físico. El DAW administra los dispositivos externos. CC64 representa el pedal de sustain. EuroR/L son señales internas.

[PATCH_POINTS](../Documentation/PATCH_POINTS.json) distingue 51 destinos y 35 fuentes lógicas. El motor acepta una fuente por destino y ramificación libre. Cada MULT fija una entrada y tres réplicas de una fuente, sin modelar carga ni conexión de dos generadores entre sí. Cada atenuador multiplica la entrada por el mando más CV/5 limitado a ±1. La salida Aux rotulada TRI OUT genera actualmente una senoide.

Al conectar Mix1–4 se sustituye el VCO correspondiente. FilterIn sustituye la mezcla y alimenta también el segundo filtro salvo en serie, donde la normal del segundo es la salida del primero. Filter2 sustituye esa normal. Pitch1–4, PWM, corte y FM modulan el camino existente. Al retirar el cable se recupera la normal de la tabla.

Cada cable lee la muestra anterior, incluso en realimentación. A 48 kHz añade 20,83 µs por salto. El cambio de fuente se funde en 2 ms excepto en entradas lógicas, con umbral mayor de 1 V. El motor limita las fuentes virtuales a ±10 V y sustituye valores no finitos por cero. Las escalas nominales son convenciones DSP. No deben usarse para conectar equipos reales.

## Transcripción manual de patchbooks

1. Trabajar sobre una copia de [Init](../Documentation/Examples/Init.matriarch). Registrar título, autor, página, revisión, ajustes globales y campos ilegibles en la descripción. Conservar los valores iniciales donde falte información y enumerarlos como pendientes. Este método admite material obtenido legítimamente de Exploration Patch Book, Lisa Bella Donna, Lightbath, Patching with Intention, RobeMusic o Anton Anru. No se presupone acceso a esas colecciones.
2. Buscar cada etiqueta en [HARDWARE_CONTROL_MAP](../Documentation/HARDWARE_CONTROL_MAP.json). Medir en sentido horario desde las doce, con ángulos negativos a la izquierda. Las tres equivalen a +90°. Para mandos continuos convertir el ángulo en fracción del recorrido y aplicar la inversa de [PARAMETER_MAP](../Documentation/PARAMETER_MAP.json). Guardar el valor físico en `parameters`. Las curvas reales y la calibración admiten error.
3. Para selectores usar la posición discreta y el índice de [WAVEFORM_MAP](../Documentation/WAVEFORM_MAP.json). Leer los interruptores por posición y respetar el orden físico. Registrar afinación en cents y octavas con 8′ = 0. Anotar cualquier frecuencia, secuencia, asignación o modo fuera del rango del plugin.
4. Trazar solo cables visibles de salida a entrada. Usar los campos `id` de cada extremo, dirección y panel del mapa, el tipo de señal de la fuente y color 0–8. Identificar el cable mediante `to-` seguido del destino. Para una derivación repetir la fuente con destinos distintos. Los selectores de automatización y las coordenadas quedan fuera de `cables`.
5. Comparar con [Front Rear Routing](../Documentation/Examples/Front%20Rear%20Routing.matriarch). Pressure alimenta AttIn1 y Att1 modula Cut1 y Cut2. Probar presión de canal con nota sostenida y verificar ambos cortes tras guardar y volver a importar. Para reproducir una unidad concreta restaurar expresamente su referencia. Contrastar con grabación cuando exista y documentar cualquier diferencia antes de distribuir material autorizado.

Regenerar con `python3 Scripts/Build/maps.py` y comprobar con `python3 Scripts/Build/maps.py --check`. Los cambios del motor en escalas o normales requieren revisar también las anotaciones de ports.csv.
