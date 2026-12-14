# Compilación 0.1.2

- Linux x86_64 con CMake 3.31.6, Ninja 1.13.2 y JUCE 8.0.6. Se compilaron Standalone y VST3, se generó el manifiesto y pasaron las seis pruebas de CTest con `bash Scripts/Build/verify.sh`. La prueba adicional de interacción y captura se ejecutó con `build-cloud/host Documentation/Panel.png`. La regresión de tonos se ejecutó con Python y NumPy.
- `Scripts/Build/cloud.sh` prepara dependencias de usuario fuera del checkout. Sin servicios persistentes. La imagen y la disposición de los controles están incluidas en la compilación.
- [Universal macOS](https://github.com/thisisrodgersmusic/matriarch/actions/workflows/mac.yml) ejecuta la compilación universal, CTest, verificación de ambas arquitecturas, creación del PKG, comprobación de su contenido y auval. Consulta el resultado del trabajo asociado al commit. El PKG solo se publica si pasan todas las verificaciones. Un fallo de CTest se vuelve a ejecutar para dejar su código de salida en las anotaciones del trabajo y detiene la entrega.
- Quedan pendientes prueba interactiva en Logic Pro, pluginval, instalación limpia, firma de distribución, notarización y revisión de licencias.
