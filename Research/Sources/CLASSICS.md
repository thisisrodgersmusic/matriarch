# Banco Clásicos

Los doce patches se programaron para este motor. Los títulos identifican referencias musicales y didácticas. Son interpretaciones propias sin audio, melodías, archivos de programa ni aval de los artistas. Las pistas con acordes se adaptaron a una arquitectura parafónica de cuatro osciladores con envolventes compartidas. Los ajustes están en [Classics.h](../../Source/Presets/Classics.h).

|Preset|Referencia estudiada|Decisión sonora y forma de tocar|
|---|---|---|
|Flash Light|Parliament, tres Minimoog superpuestos según el relato atribuido a Bernie Worrell [1]|Dos sierras, subgrave cuadrado y deslizamiento corto. Toca una línea monofónica en el registro grave.|
|Chameleon|Herbie Hancock, bajo de ARP Odyssey [1]|Pulso con modulación de anchura, sierra más tenue y caída rápida del filtro. Deja pausas entre notas.|
|Jump|Van Halen, metales del OB-Xa [1, 2]|Cuatro sierras ligeramente desafinadas, apertura breve y eco corto. Pulsa los acordes de golpe.|
|Blade Runner|Vangelis, Yamaha CS-80 [1]|Ataque lento, delay alternado y presión de canal MIDI por el atenuador 1 hacia los dos filtros. Sostén el acorde y aumenta la presión.|
|Acid Tracks|Phuture, Roland TB-303 [1]|Sierra, resonancia alta y patrón original a 123 BPM. Mantén una tecla grave y mueve Cutoff.|
|Thriller|Michael Jackson, acordes iniciales asociados al Prophet-5 [1]|Ataque marcado y refuerzo a la octava. Usa acordes cortos.|
|Take On Me|a-ha, pad de acompañamiento asociado al Prophet-5 [1]|Cuatro pulsos con PWM lento y apertura estéreo. Sostén un acorde abierto.|
|Everything in Its Right Place|Radiohead, teclas asociadas al Prophet-5 [1]|Triangulares y cuadradas filtradas, ataque suave y cola larga para acordes cercanos.|
|I Can't Go for That|Hall & Oates, referencia al Prophet-5 [1]|Se eligió un bajo de triangular grave y pulso contenido. Toca notas sincopadas.|
|Axel F|Harold Faltermeyer, referencia de estilo en el catálogo de Surge [3]|Sierra, cuadrada y pulso agudo, con eco corto. Prueba el vibrato con la rueda.|
|Popcorn|Hot Butter, referencia de estilo en el catálogo de Surge [3]|Triangular con un pequeño refuerzo de octava y filtro resonante de caída rápida. Toca staccato en el registro agudo.|
|Reid Trumpet|Ejemplo técnico de Gordon Reid [4]|Sierra a 4 pies, seguimiento completo, ataque de amplitud de 100 ms y contorno de filtro de 600 ms de ataque, 800 ms de caída y 50 % de sustain. Se adaptaron corte, profundidad, ganancia y release al modelo.|

## Fuentes y alcance

1. [Resumen histórico de subtractive-synthesizers.js, líneas 298–303](https://github.com/keunwoochoi/subtractive-synthesizers.js/blob/b9a43a7437027bde2e820dc180b51955869d3d6a/README.md#L298-L303). Es una fuente secundaria. Las atribuciones históricas de esas nueve canciones proceden del resumen. Sus enlaces a entrevistas y fabricantes quedaron sin verificación directa. Los parámetros de esta implementación se eligieron por diseño sonoro.
2. [Bristol, sección Oberheim OB-Xa](https://github.com/nomadbyte/bristol-fixes/blob/116fb8a2d21727676e21db5f1efe295c1ea22d61/README#L1368-L1376). Segunda referencia sobre el instrumento usado en Jump.
3. [Catálogo de patches de Surge XT](https://github.com/surge-synthesizer/surge/tree/cd2962fefa93194be81684a3a281aeef0b29a390/resources/data/patches_3rdparty). Solo se consultaron nombres y categorías, en particular *Axel's Brassy Lead* de John Valentine y *Popcorn Pluck* de Vospi. No se inspeccionó ningún FXP. El catálogo orienta el tipo de sonido, sin aportar datos de las sesiones originales.
4. Gordon Reid, [Synth Secrets, parte 26](https://github.com/micjamking/synth-secrets/blob/2bf08cffdfe4b1ac6d1d0d539bf274329515f409/part-26.md), Sound On Sound, junio de 2001. Se consultó la transcripción del artículo sobre síntesis de metales.

La prueba automática verifica que cada programa produce señal finita y acotada. La semejanza con grabaciones originales queda sin medir.
