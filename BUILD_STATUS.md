# Compilación 0.1

- Verificados en Linux x86_64 con CMake 3.31.6, Ninja 1.13.2 y JUCE 8.0.6 los destinos Standalone y VST3. JUCE generó el manifiesto VST3. Se probó el procesador y se inspeccionó la captura del editor, sin DAW, pantalla interactiva ni dispositivo de audio. La apertura y guardado mediante diálogo de archivos queda sin prueba interactiva.
- Scripts/Build/cloud.sh prepara dependencias de usuario fuera del checkout. Se ejecutó dos veces. APT emitió advertencias de permisos de limpieza de su caché global. No se requirió instalación global. Scripts/Build/verify.sh configura, compila y ejecuta CTest. No hay servicios persistentes.
- .github/workflows/mac.yml prepara compilación universal, CTest, verificación lipo, pkgbuild y auval. Scripts/Packaging/mac.sh pasó bash -n. No se ha ejecutado el flujo de GitHub Actions ni se han obtenido artefactos Apple. Quedan pendientes pluginval para AU y VST3, prueba en Logic Pro, instalación limpia del PKG, firma, notarización y revisión de licencias.
- Los commits locales y el borrador del entorno se gestionan por separado. La publicación del entorno no equivale a enviar commits a GitHub.
