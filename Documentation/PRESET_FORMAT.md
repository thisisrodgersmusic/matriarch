# Crear y compartir sonidos con Matriarch Lab 0.2.0

El punto de partida es [Init](Examples/Init.matriarch). Descarga también [Fábrica](Examples/Factory.matriarchbank), [Clásicos](Examples/Classics.matriarchbank) o el [banco de once ejemplos](Examples/Example%20Bank.matriarchbank). Para transcribir un diagrama físico consulta la [guía de patchbooks](../Research/Hardware.md). El instrumento lee datos JSON y no ejecuta instrucciones de los archivos.

## Crear un sonido y un banco

Guarda este código como un script de Python y ejecútalo desde la carpeta Documentation. Requiere Python 3 y el paquete jsonschema para las dos comprobaciones finales. El ejemplo abre el filtro con la presión MIDI por medio del primer atenuador. En un teclado sin presión se puede sustituir Pressure por Wheel para usar CC1.

```python
from pathlib import Path
import json
from jsonschema import Draft202012Validator

def leer(path):
    return json.loads(Path(path).read_text(encoding="utf-8"))

p = leer("Examples/Init.matriarch")
p.update(name="Presión", category="Lead", author="Estudio",
         description="Tocar con presión de canal", tags=["CV", "Lead"])
p["parameters"].update(wave1=2, cutoff=680, atten1=0.42)
p["cables"] = [
    dict(id="to-AttIn1", source="Pressure", destination="AttIn1",
         sourcePanel="rear", destinationPanel="front", signal="CV", color=4),
    dict(id="to-Cut1", source="Att1", destination="Cut1",
         sourcePanel="front", destinationPanel="front", signal="CV/audio", color=6)
]
b = dict(format="matriarchbank", formatVersion=1, pluginVersion="0.2.0",
         name="Solistas", presets=[p])
for path, schema, data in [("Presion.matriarch", "PRESET", p),
                           ("Solistas.matriarchbank", "BANK", b)]:
    Draft202012Validator(leer(schema + "_SCHEMA.json")).validate(data)
    Path(path).write_text(json.dumps(data, ensure_ascii=False, allow_nan=False,
                                    indent=2) + "\n", encoding="utf-8")
```

Pulsa el nombre del sonido, elige **Importar** y selecciona el archivo. También puedes arrastrarlo al navegador. En **Importados** aparece la copia local. **Guardar como** crea una versión en **Propios**. **Exportar banco** toma la lista filtrada, así que limpia los filtros para exportar una colección completa. Los sonidos de un banco requieren nombres únicos.

## Contrato de intercambio

JSON en UTF-8 sin BOM, con claves únicas y todos los campos indicados. El lector distingue mayúsculas. Utiliza números finitos en decimal y punto para las fracciones. Para los selectores e interruptores usa enteros. Evita las claves desconocidas, los campos nulos y las extensiones de sintaxis. El código de referencia es [Format.h](../Source/Presets/Format.h).

| Campo compartido | Tipo y significado |
|---|---|
| format | Cadena `matriarch` para un preset de hasta 65 536 bytes o `matriarchbank` para un banco de hasta 32 MiB |
| formatVersion | Entero 1 para este contrato |
| pluginVersion | Cadena de 1 a 32 caracteres que identifica el editor de origen |
| name | De 1 a 60 caracteres. Sin espacios exteriores, punto inicial, caracteres de control, barras ni dos puntos. Usa un nombre válido de archivo |

El banco añade solo `presets`, una lista ordenada de 1 a 512 objetos de preset completos. El lector rechaza nombres repetidos sin distinguir mayúsculas. El orden define la posición en el banco. Los bancos integrados tienen 128 entradas cada uno. Init se carga aparte.

| Campo adicional del preset | Tipo y significado |
|---|---|
| category | Cadena de 1 a 64 caracteres. Las categorías visibles incluyen Bass, Lead, Brass, Keys, Pad, Sequence, FX, Other, Pluck, Paraphonic, Arpeggio, Drone y Experimental |
| author, description | Cadenas de hasta 128 y 2048 caracteres respectivamente, admiten texto vacío |
| tags | Lista de hasta 32 cadenas de 1 a 64 caracteres |
| unitAlgorithm | Entero 1, versión de la generación de tolerancias |
| parameters | Objeto con los 111 valores de sonido en unidades del motor |
| cables | Lista de 0 a 51 conexiones. La lista vacía recupera las rutas internas |

## Parámetros, afinación y cables

En [PARAMETER_MAP](PARAMETER_MAP.json) selecciona los registros cuyo campo `persistence` incluye `parameters`. Los demás parámetros del host representan rutas de automatización. Guarda Hz para cutoff y rate, segundos para envolventes y delay, cents para tune, BPM para tempo y fracciones de 0 a 1 para niveles normalizados. Respeta minimum, maximum, increment, unit y enum de cada ID. La curva de pantalla se aplica únicamente al convertir el recorrido de un control. [WAVEFORM_MAP](WAVEFORM_MAP.json) asocia cada índice con su ángulo y símbolo. En los VCO, 0 selecciona triángulo, 1 sierra, 2 cuadrada y 3 pulso. Los cuatro patrones incluyen ocho pasos cada uno, con desplazamientos en semitonos, silencio en −25 y máscaras de ocho bits para ligaduras y repeticiones.

Busca los extremos por su ID lógico en [PATCH_POINTS](PATCH_POINTS.json). Cada cable contiene siete propiedades obligatorias tal como se muestran en el ejemplo. El ID se forma concatenando `to-` y el destino. Los paneles son `front` o `rear`. El tipo signal corresponde a la fuente y admite CV, audio, CV/audio o gate. El índice de color es un entero de 0 a 8. Una salida admite varios destinos y una entrada solo admite una fuente. Las réplicas de los múltiplos comparten señal. Las coordenadas pertenecen al editor. Cada salto añade una muestra de retardo, incluso al cerrar un lazo. Consulta [HARDWARE_CONTROL_MAP](HARDWARE_CONTROL_MAP.json) para situar los controles y revisar las aproximaciones.

## Identidad del instrumento y proyecto

Los valores iniciales de analogAmount, tolerance, pitchDrift, pitchVariance y circuitNoise son 0,45, 0,5, 0,35, 0,3 y 0,18. Tienen recorrido de 0 a 1. El ruido musical se controla por separado. El [mapa del motor](ANALOG_ENGINE_MAP.json) documenta las desviaciones individuales. Las dos semillas son enteros entre 1 y 4 194 305. El intervalo permite conservar valores adyacentes con la representación de JUCE.

- unitSeed determina la fabricación virtual y recalibrate vale 0 o 1. Al cambiar de preset se conservan ambos ajustes de la unidad activa. **Restaurar unidad** aplica la referencia almacenada dentro del sonido. **Randomize Unit** solicita otra unidad.
- dynamicSeed controla la secuencia dinámica con deterministic en 1. Con 0, el procesador usa una semilla de interpretación. Para comparar resultados empieza con el motor reiniciado, el mismo ejecutable, la misma unidad, frecuencia de muestreo y eventos en las mismas muestras.
- El estado del proyecto conserva los parámetros, la unidad, la referencia, la selección y la vista. Los favoritos y las rutas de la biblioteca son locales. La fase instantánea, la carga del filtro y la cola del BBD no forman parte del preset.

## Migraciones y validación

La versión JSON inicial es 1. El lector rechaza versiones y algoritmos desconocidos. Los [esquemas del preset](PRESET_SCHEMA.json) y [del banco](BANK_SCHEMA.json) usan JSON Schema 2020-12. El lector comprueba además los tamaños, la sintaxis, la identidad de puertos y las colisiones antes de aplicar los datos. Para regenerar ejemplos y esquemas ejecuta `build-cloud/export_presets Documentation/Examples` desde la raíz y verifica los mapas con `python3 Scripts/Build/maps.py --check`.

El formato de proyecto JUCE es independiente. Al leer estados anteriores a la versión 3 se trasladan los antiguos índices de Clásicos 13–24 a 129–140. Los selectores adicionales de cable preservan los rangos anteriores. Los archivos binarios .mlab de la raíz de Presets se leen desde **Propios**. Usa **Guardar como** para crear el JSON. Si se conserva el nombre, la copia nueva tiene prioridad y se mantiene el original.
