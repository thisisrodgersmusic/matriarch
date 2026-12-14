# Fábrica y Clásicos · 256 sonidos

Cada banco contiene 128 programas. **Init** queda fuera de ambos y permite empezar desde cero. Los números de esta guía indican la posición dentro del banco completo, empezando en 1. La lista filtrada puede tener otra numeración.

- **Fábrica** conserva los doce sonidos iniciales del plugin y añade 116 diseños de producción musical. Prueba *Ink Tank* con la rueda de modulación, *First Snow* con presión de canal MIDI y *Paper Clip* variando el atenuador 1 para ajustar la FM.
- **Clásicos** conserva las [doce referencias musicales y didácticas anteriores](CLASSICS.md). Añade 116 estudios propios de síntesis clásica, organizados en 29 grupos de cuatro. Incluye instrumentos acústicos interpretados con osciladores, percusión sintética y técnicas de modulación. El banco abarca más que sonidos asociados a canciones.
- En ambos bancos, los programas **Drone** pueden sonar al cargarlos. Empieza a volumen bajo. En **Sequence** mantén una tecla y en **Arpeggio** prueba un acorde.

|Categoría|Fábrica|Clásicos|
|---|---:|---:|
|Bass|18|15|
|Lead|13|30|
|Brass|8|6|
|Keys|8|14|
|Pad|13|14|
|Pluck|9|12|
|Paraphonic|9|4|
|Sequence|9|5|
|Arpeggio|10|4|
|Drone|9|4|
|FX|9|16|
|Experimental|13|4|
|**Total**|**128**|**128**|

## Origen y programación

Los ajustes musicales se escribieron para Matriarch Lab. En [Factory.h](../../Source/Presets/Factory.h) y [Studies.h](../../Source/Presets/Studies.h) cada fila elige una combinación de fuentes, articulación, corte en Hz, resonancia, profundidad de envolvente en octavas, movimiento, eco y, cuando procede, patrón. [Voices.h](../../Source/Presets/Voices.h) convierte esas decisiones en parámetros y conexiones del motor. Las tablas de osciladores, envolventes y retardos se comparten. La selección de sonidos es fija y reproducible. La unidad analógica activa se configura por separado.

La referencia para los estudios es la serie de Gordon Reid *Synth Secrets*, publicada en *Sound On Sound*. Se consultaron las [transcripciones de la serie](https://github.com/micjamking/synth-secrets/tree/2bf08cffdfe4b1ac6d1d0d539bf274329515f409). Los enlaces de la tabla conducen directamente a los artículos correspondientes en esa revisión. En los metadatos de los estudios, «Synth Secrets» identifica la técnica consultada. Los autores de los artículos no programaron ni avalaron estos bancos.

La biblioteca usa síntesis propia sin muestras de terceros ni conversiones de bancos comerciales. Las decisiones de adaptación responden a las posibilidades del instrumento. Por ejemplo, *Jazz Drawbars* usa mezclas de registros en los cuatro VCO, *Tubular Bells* obtiene parciales con FM de VCO2 a FM1 a través del atenuador, y *Boom Kick* envía la envolvente del filtro al tono de dos osciladores. Para las cuerdas, los movimientos de anchura de pulso y del delay comparten la articulación parafónica del motor. Las posiciones de los mandos y los cables son diseños para este plugin. No se atribuyen a hojas de patch de un Matriarch físico.

## Guía de escucha de los estudios

|Clásicos|Capítulos|Programas en orden|Qué escuchar o tocar|
|---|---|---|---|
|013–016|[18](https://github.com/micjamking/synth-secrets/blob/2bf08cffdfe4b1ac6d1d0d539bf274329515f409/part-18.md)|Legato Sub, Priority Bass, Portamento Funk, Last Note Bass|Alterna notas ligadas y separadas. Escucha el portamento.|
|017–020|[10](https://github.com/micjamking/synth-secrets/blob/2bf08cffdfe4b1ac6d1d0d539bf274329515f409/part-10.md)|Pulse Bass, Rubber Octaves, Wah Funk, Sweep Bass|Compara PWM y barrido del filtro en el registro grave.|
|021–024|[14](https://github.com/micjamking/synth-secrets/blob/2bf08cffdfe4b1ac6d1d0d539bf274329515f409/part-14.md)|Organ Pedals, Double Stop, Deep Register, Four Foot Bass|Cambia el nivel de las capas a distintas octavas.|
|025–028|[18](https://github.com/micjamking/synth-secrets/blob/2bf08cffdfe4b1ac6d1d0d539bf274329515f409/part-18.md)|Prog Portamento, Monosynth Solo, Ribbon Lead, Square Solo|Alterna una frase legato y notas con ataques separados.|
|029–032|[51](https://github.com/micjamking/synth-secrets/blob/2bf08cffdfe4b1ac6d1d0d539bf274329515f409/part-51.md)|Theremin, Singing Reed, Slide Trombone, Steel Vibrato|Varía la presión de canal en Singing Reed.|
|033–036|[12](https://github.com/micjamking/synth-secrets/blob/2bf08cffdfe4b1ac6d1d0d539bf274329515f409/part-12.md) · [13](https://github.com/micjamking/synth-secrets/blob/2bf08cffdfe4b1ac6d1d0d539bf274329515f409/part-13.md)|Electric Reed, Fusion Lead, Brass FM, Glass Harmonics|Modifica el atenuador para oír el cambio de parciales de FM.|
|037–040|[25](https://github.com/micjamking/synth-secrets/blob/2bf08cffdfe4b1ac6d1d0d539bf274329515f409/part-25.md) · [26](https://github.com/micjamking/synth-secrets/blob/2bf08cffdfe4b1ac6d1d0d539bf274329515f409/part-26.md) · [27](https://github.com/micjamking/synth-secrets/blob/2bf08cffdfe4b1ac6d1d0d539bf274329515f409/part-27.md)|Muted Cornet, Orchestral Horn, Trumpet Section, Tuba|Mantén una nota mientras se abre el filtro.|
|041–044|[27](https://github.com/micjamking/synth-secrets/blob/2bf08cffdfe4b1ac6d1d0d539bf274329515f409/part-27.md)|Synth Fanfare, Pulse Brass, Arena Horns, Resonant Brass|Prueba acordes cortos y un acorde largo.|
|045–048|[24](https://github.com/micjamking/synth-secrets/blob/2bf08cffdfe4b1ac6d1d0d539bf274329515f409/part-24.md)|Chalumeau, Bassoon, Double Reed, English Horn|Deja pausas entre las notas para marcar la respiración.|
|049–052|[52](https://github.com/micjamking/synth-secrets/blob/2bf08cffdfe4b1ac6d1d0d539bf274329515f409/part-52.md) · [53](https://github.com/micjamking/synth-secrets/blob/2bf08cffdfe4b1ac6d1d0d539bf274329515f409/part-53.md) · [54](https://github.com/micjamking/synth-secrets/blob/2bf08cffdfe4b1ac6d1d0d539bf274329515f409/part-54.md)|Pan Pipes, Concert Flute, Bamboo Breath, Recorder|Prueba notas agudas y compara ataques de aire.|
|053–056|[46](https://github.com/micjamking/synth-secrets/blob/2bf08cffdfe4b1ac6d1d0d539bf274329515f409/part-46.md)|Vintage Ensemble, Orchestra Swell, String Section, Mellow Strings|Sostén un acorde y escucha el batido de las voces.|
|057–060|[48](https://github.com/micjamking/synth-secrets/blob/2bf08cffdfe4b1ac6d1d0d539bf274329515f409/part-48.md) · [49](https://github.com/micjamking/synth-secrets/blob/2bf08cffdfe4b1ac6d1d0d539bf274329515f409/part-49.md) · [50](https://github.com/micjamking/synth-secrets/blob/2bf08cffdfe4b1ac6d1d0d539bf274329515f409/part-50.md) · [51](https://github.com/micjamking/synth-secrets/blob/2bf08cffdfe4b1ac6d1d0d539bf274329515f409/part-51.md)|Solo Cello, Rosin, Fiddle, Double Bass|Combina frases ligadas y cambios de vibrato.|
|061–064|[42](https://github.com/micjamking/synth-secrets/blob/2bf08cffdfe4b1ac6d1d0d539bf274329515f409/part-42.md) · [43](https://github.com/micjamking/synth-secrets/blob/2bf08cffdfe4b1ac6d1d0d539bf274329515f409/part-43.md) · [44](https://github.com/micjamking/synth-secrets/blob/2bf08cffdfe4b1ac6d1d0d539bf274329515f409/part-44.md) · [45](https://github.com/micjamking/synth-secrets/blob/2bf08cffdfe4b1ac6d1d0d539bf274329515f409/part-45.md)|Parlor Piano, Honky Tonk, Stage Grand, Upright|Compara ataques suaves y fuertes en Parlor Piano.|
|065–068|[43](https://github.com/micjamking/synth-secrets/blob/2bf08cffdfe4b1ac6d1d0d539bf274329515f409/part-43.md) · [44](https://github.com/micjamking/synth-secrets/blob/2bf08cffdfe4b1ac6d1d0d539bf274329515f409/part-44.md) · [45](https://github.com/micjamking/synth-secrets/blob/2bf08cffdfe4b1ac6d1d0d539bf274329515f409/part-45.md)|Electric Tines, Worn Felt, Harpsichord, Octave Piano|Escucha la caída del cuerpo después del ataque.|
|069–072|[55](https://github.com/micjamking/synth-secrets/blob/2bf08cffdfe4b1ac6d1d0d539bf274329515f409/part-55.md) · [56](https://github.com/micjamking/synth-secrets/blob/2bf08cffdfe4b1ac6d1d0d539bf274329515f409/part-56.md) · [57](https://github.com/micjamking/synth-secrets/blob/2bf08cffdfe4b1ac6d1d0d539bf274329515f409/part-57.md)|Jazz Drawbars, Church Organ, Rock Organ, Tremulant|Toca dos notas y mezcla los registros superiores.|
|073–076|[19](https://github.com/micjamking/synth-secrets/blob/2bf08cffdfe4b1ac6d1d0d539bf274329515f409/part-19.md)|Dual Saw Octaves, Double Manual, Two Reeds, Split Register|Sostén una nota grave mientras mueves la superior.|
|077–080|[28](https://github.com/micjamking/synth-secrets/blob/2bf08cffdfe4b1ac6d1d0d539bf274329515f409/part-28.md) · [29](https://github.com/micjamking/synth-secrets/blob/2bf08cffdfe4b1ac6d1d0d539bf274329515f409/part-29.md) · [30](https://github.com/micjamking/synth-secrets/blob/2bf08cffdfe4b1ac6d1d0d539bf274329515f409/part-30.md)|Nylon Guitar, Steel String, Pizzicato, Mandolin|Deja silencios para acortar cada pulsación.|
|081–084|[40](https://github.com/micjamking/synth-secrets/blob/2bf08cffdfe4b1ac6d1d0d539bf274329515f409/part-40.md)|Tubular Bells, Temple Chime, Celesta, Handbells|Varía el atenuador 1 en las dos primeras campanas.|
|085–088|[47](https://github.com/micjamking/synth-secrets/blob/2bf08cffdfe4b1ac6d1d0d539bf274329515f409/part-47.md)|String Machine, PWM Choir, Silk Strings, Low Ensemble|Cambia la profundidad del PWM con un acorde sostenido.|
|089–092|[61](https://github.com/micjamking/synth-secrets/blob/2bf08cffdfe4b1ac6d1d0d539bf274329515f409/part-61.md) · [62](https://github.com/micjamking/synth-secrets/blob/2bf08cffdfe4b1ac6d1d0d539bf274329515f409/part-62.md)|Tape Orchestra, Analog Chorus, Echo Chamber, String Halo|Baja la mezcla del delay y compara la anchura estéreo.|
|093–096|[33](https://github.com/micjamking/synth-secrets/blob/2bf08cffdfe4b1ac6d1d0d539bf274329515f409/part-33.md) · [34](https://github.com/micjamking/synth-secrets/blob/2bf08cffdfe4b1ac6d1d0d539bf274329515f409/part-34.md)|Boom Kick, Disco Kick, Click Kick, Electro Tom|Escucha el descenso de tono después del golpe.|
|097–100|[35](https://github.com/micjamking/synth-secrets/blob/2bf08cffdfe4b1ac6d1d0d539bf274329515f409/part-35.md) · [36](https://github.com/micjamking/synth-secrets/blob/2bf08cffdfe4b1ac6d1d0d539bf274329515f409/part-36.md)|Roll Snare, Wire Snare, Noise Burst, Brush Kit|Ajusta el ruido respecto al cuerpo tonal.|
|101–104|[38](https://github.com/micjamking/synth-secrets/blob/2bf08cffdfe4b1ac6d1d0d539bf274329515f409/part-38.md) · [39](https://github.com/micjamking/synth-secrets/blob/2bf08cffdfe4b1ac6d1d0d539bf274329515f409/part-39.md)|Closed Hat, Open Hat, Ride Bell, Crash|Cambia de registro para desplazar los parciales metálicos.|
|105–108|[41](https://github.com/micjamking/synth-secrets/blob/2bf08cffdfe4b1ac6d1d0d539bf274329515f409/part-41.md)|Cowbell, Tuned Claves, Agogo, Wood Block|Compara campanas agudas y golpes de madera medios.|
|109–112|[31](https://github.com/micjamking/synth-secrets/blob/2bf08cffdfe4b1ac6d1d0d539bf274329515f409/part-31.md) · [32](https://github.com/micjamking/synth-secrets/blob/2bf08cffdfe4b1ac6d1d0d539bf274329515f409/part-32.md)|Kettle Drum, Floor Tom, Low Gong, Orchestra Hit|Separa las notas para escuchar la resonancia tras el ataque.|
|113–116|[16](https://github.com/micjamking/synth-secrets/blob/2bf08cffdfe4b1ac6d1d0d539bf274329515f409/part-16.md) · [17](https://github.com/micjamking/synth-secrets/blob/2bf08cffdfe4b1ac6d1d0d539bf274329515f409/part-17.md)|Stepped Pulse, Random Filter, Modular Bells, Shifting Width|Mantén una tecla. El muestreo y retención mueve el timbre.|
|117–120|[61](https://github.com/micjamking/synth-secrets/blob/2bf08cffdfe4b1ac6d1d0d539bf274329515f409/part-61.md) · [62](https://github.com/micjamking/synth-secrets/blob/2bf08cffdfe4b1ac6d1d0d539bf274329515f409/part-62.md)|Motorik, Clock Divider, Cathedral Arp, Disco Octaves|Prueba tres notas y varía la realimentación del delay.|
|121–124|[10](https://github.com/micjamking/synth-secrets/blob/2bf08cffdfe4b1ac6d1d0d539bf274329515f409/part-10.md)|Tambura, Pedal Pipe, Space Organ, Voltage Choir|Empieza a volumen bajo y mueve la velocidad del LFO.|
|125–128|[12](https://github.com/micjamking/synth-secrets/blob/2bf08cffdfe4b1ac6d1d0d539bf274329515f409/part-12.md) · [13](https://github.com/micjamking/synth-secrets/blob/2bf08cffdfe4b1ac6d1d0d539bf274329515f409/part-13.md)|Sci-Fi Scanner, Glass Marimba, Space Gong, Electric Kalimba|Explora el índice de FM con el primer atenuador.|

## Comprobación de los dos bancos

Se usó en Linux el patrón de [render.cpp](../../Tests/Integration/render.cpp) con una instancia nueva del motor por sonido. A 48 kHz se activaron juntas las notas MIDI 57 y 64, a velocidades normalizadas 0,8 y 1. Se soltaron en la muestra 35 000 y se analizaron 48 000 cuadros estéreo por programa. Se excluyó Init del recuento de bancos.

|Medida|Fábrica|Clásicos|
|---|---:|---:|
|RMS mínimo y máximo, escala lineal|0,010928–0,148867|0,006517–0,150929|
|Mayor valor absoluto de muestra|0,286947|0,295124|
|Programas con cables|59|54|
|Conexiones guardadas|153|140|
|Conexiones procedentes del panel trasero|8|5|

En una comprobación adicional se compararon los nombres, los vectores de parámetros con conexiones y los renders. Las 256 configuraciones resultaron distintas incluso al excluir el volumen principal y los nueve ajustes de Analog Unit. Los 256 renders dieron huellas diferentes al redondear cada muestra a PCM de 16 bits, empezando por 17 y multiplicando por 1 712 691 667 antes de sumar la siguiente muestra con aritmética modular de 64 bits. Los controles quedaron dentro de sus rangos y todas las muestras fueron finitas.

Esta prueba detecta duplicados exactos en el material generado. La cifra RMS depende de la articulación y del tiempo de observación, sobre todo en percusiones y ataques lentos. Queda pendiente evaluar por escucha el parecido entre timbres y medirlos frente al hardware o a grabaciones de referencia.
