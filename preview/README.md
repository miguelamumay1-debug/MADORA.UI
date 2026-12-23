# Madora virtual

Desde la raíz del proyecto, ejecuta `python -m http.server 8765 --bind 127.0.0.1` y abre http://127.0.0.1:8765/preview/ .

La vista usa las carátulas de assets y lee las medidas y el resorte de src/ui/MotionSpec.hpp. Las etiquetas de ajustes se exportan desde SettingsView.hpp con `python preview/sync-settings.py`. Actualiza settings.json al cambiar los menús nativos.

Se puede navegar con botones en pantalla, teclado y mandos compatibles con Gamepad API. FN suspende la sesión virtual, FN + Start la cierra y FN + R3 descarga una captura. R2 abre notificaciones, Select abre ajustes y L1/R1 cambia las pestañas.

La vista está implementada en Canvas. Las sesiones, la red, las actualizaciones, el apagado y los archivos son ejemplos locales. El renderizador SDL de la consola sigue siendo independiente y el indicador de FPS de la vista mide el navegador.
