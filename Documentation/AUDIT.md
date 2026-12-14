# Auditoría previa de 0.1.2

Revisión de partida 9c5b817. El procesador JUCE expone un instrumento sin entrada y una salida estéreo. CMake produce VST3 y aplicación, además de AU en macOS. El flujo universal comprueba lipo, payload y auval. Se conservan los identificadores de producto y parámetros.

|Área|Estado observado|Trabajo necesario|
|---|---|---|
|Fuente y control|Cuatro integradores VCO libres, PolyBLEP en sierra y pulsos, sync abrupto. Una cola de prioridad MIDI, asignación 1/2/4, envolventes compartidas. Sin perfiles de fabricación.|Mantener la parafonía y separar fluctuación continua, evento de nota y tolerancia.|
|Cadena|Par diferencial y acoplo RC antes de dos ladders trapezoidales. Retorno no lineal implícito. ADSR por carga y descarga, VCA con transferencia estática. Dos BBD reducidos y filtros de salida. Valores provisionales del BOM, sin cotejo físico.|Conservar modelos, distinguir canales, contrastar sensibilidad y estabilidad.|
|Routing|28 fuentes, 46 destinos. Una muestra por cable, 74 tomas frontales contando múltiplos. Cuatro fuentes mediante Alt. No hay vista trasera. Los selectores auxiliares conservan el rango de v1.|Ampliar el mismo grafo preservando los índices y rangos normalizados de v1 y v2.|
|Estado|APVTS MatriarchV1 y XML binario .mlab. 12 sonidos por banco más Init. Nombres de favoritos por índice o hash. Carpeta JUCE de usuario Matriarch Lab/Presets. Sin bancos de intercambio ni ajustes de unidad.|Versionar JSON, migrar índices antiguos y conservar el acceso a los originales.|
|Editor|PNG 2x y geometría JSON, rango continuo del 50 al 200 %, mandos con barrido uniforme, ruedas blancas. Barra sin lista, búsqueda ni Settings.|Usar centros de símbolos, ruedas según el recorte aportado, lista y ajustes integrados.|
|Pruebas|Seis pruebas y captura opcional. MIDI por muestra, parámetros por bloque. El DAW no entrega las curvas de automatización al motor por muestra.|Probar semillas, cambios de bloque, 256 sonidos y round trips. Logic, mediciones de la unidad física y pluginval siguen siendo comprobaciones independientes.|
