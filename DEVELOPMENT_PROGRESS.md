# Registro de desarrollo

1. Inventario y fuentes. Registradas nueve familias y dieciocho referencias reportadas. Faltan manual accesible, fotografías, identificación de revisión y tabla verificada de 90 puntos.
2. Componentes. Banco RC y diodo reproducido en SPICE. Se corrigió el desajuste de temperatura nominal del banco. Faltan circuitos SPICE por módulo.
3. Audio. Motor independiente en doble precisión con mixer, dos filtros y dos líneas de transferencia. Quedan pendientes identificación de parámetros, antialiasing de mayor rechazo y medición de carga en tiempo real.
4. Control. MIDI por muestra y automatización leída por bloque. Se corrigió la prioridad tras soltar sustain. Hay 22 salidas, 27 entradas, tres atenuadores, arpegiador y un patrón de ocho pasos. Faltan las 12 memorias de 256 pasos, grabación, sincronización externa, ratchet, tie, modos de prioridad, sample and hold y formas adicionales del LFO.
5. Panel vectorial, 64 parámetros de control, conexiones persistentes, 12 presets y teclado. Pendientes panel posterior, ruedas gráficas, deshacer y rehacer, ajustes globales y cotejo geométrico Classic.
6. Análisis reproducible con tonos y banco sintético. No hay grabaciones del equipo. Ningún componente está clasificado como CALIBRATED.
7. Binarios Linux y pruebas locales completados. Revisar BUILD_STATUS.md para los formatos Apple.

## Panel suministrado

Se conservaron las coordenadas originales de 1648 × 928 en Assets/Graphics/Panel.svg. Solo se retiraron los dos textos de marca. La imagen incrustada de 3296 × 1856 se genera con Inkscape para conservar tipografías y degradados entre plataformas. El editor anterior permanece como vista avanzada. El motor y los identificadores de estado no cambian.

## Versión 0.1.2

Se reemplazó la interfaz de dos vistas por un único frontal con 49 teclas, ruedas, 74 conectores, 2 faders y controles de interpretación. El SVG sin marcas se conserva como referencia histórica. El generador de la ilustración frontal también produce las coordenadas del editor.

Se ampliaron el motor a 28 fuentes y 46 destinos, la sincronización de los VCO y las opciones de modulación. Hay cuatro patrones de ocho pasos con grabación desde la pantalla, silencio, ligadura y repetición. El estado mantiene el orden de los parámetros originales y el rango de automatización de los cables mediante selectores auxiliares para las fuentes nuevas.

La franja permite cambiar de banco y categoría, marcar favoritos y guardar sin abrir ventanas. Se añadieron doce sonidos independientes de los doce de fábrica y de Init. [Validación y medidas](VALIDATION_REPORT.md) recoge las pruebas ejecutadas, incluidas las de compatibilidad y gestos.

## 0.2.0

Se documentó el punto de partida en [la auditoría](Documentation/AUDIT.md). Se añadieron tolerancias por unidad, fluctuaciones independientes, nuevas rutas de ambos paneles y las mediciones del motor. Los dos bancos suman 256 sonidos y se exportan desde el mismo código que los reproduce. Los esquemas JSON se generan desde el codec y los mapas desde las definiciones del instrumento.

Se integraron el navegador, las ruedas dinámicas, el ajuste de ángulos, el escalado y los controles de unidad. Se conservan los identificadores del host y se migran las selecciones anteriores. [Validación](VALIDATION_REPORT.md) recoge el fallo inicial de precisión, su corrección y las pruebas de cierre.
