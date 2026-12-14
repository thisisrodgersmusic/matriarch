# Cuaderno de diseño previo al prototipo 0.1

Fuente de partida única para atribuciones al aparato: especificación aportada, §§4–17. El manual de enero de 2023 y la ficha TL074 devolvieron 403. Research/Sources/links.txt es una lista de consultas pendientes. No se han inspeccionado placas, esquemas de servicio ni capturas físicas. Clasificamos incluso los identificados por terceros como REPORTED. Las referencias históricas orientan hipótesis.

|Bloque|Hipótesis de circuito y reducción propuesta|Prueba discriminante pendiente|
|---|---|---|
|VCO|Suma de CV (U5/U13), convertidor exponencial, corriente que carga C hasta umbral, reset por interruptor, comparador y clamp PWM. Integrar carga normalizada, corregir discontinuidades con PolyBLEP.|Medir pendiente, tiempo de reset y ancho según CV y temperatura.|
|Mixer|Suma resistiva de cuatro osciladores y ruido hacia etapa bipolar con sesgo. Aproximar el par diferencial por tanh desplazada y eliminar DC mediante acoplamiento RC.|Barrido de nivel y THD par/impar con una y dos entradas.|
|VCF|Cuatro celdas de transconductancia con C y retorno negativo global. Integrador trapezoidal por polo, solución implícita de la realimentación con no linealidad de entrada. HP por suma binomial de estados.|Respuesta compleja por modo, caída de graves y umbral de oscilación.|
|EG y VCA|Carga hacia tensión superior al umbral de ataque y descarga RC hacia sustain o cero. Ganancia controlada exponencial para celda tipo 2164, asignación exacta desconocida.|Medir constantes de tiempo y dB/V.|
|BBD|Cadena equivalente de 4096 transferencias a doble reloj, conservar carga de cada muestra hasta su salida con pérdida acumulada. Filtrar entrada y reconstrucción según reloj.|Contar chips y medir ruido, sangrado y respuesta por tiempo.|
|Salida|U40 y U39, mezcla lineal y polo RC de salida. No se conoce dónde aplicar los capacitores reportados.|Medir impedancia, ganancia y frecuencia de corte con carga.|
|CV|Fuentes ideales, tensiones virtuales, entrada desconecta su normalización. Una muestra de retardo por conexión.|Confirmar inventario, niveles, sumadores y cargas de los 90 puntos.|
