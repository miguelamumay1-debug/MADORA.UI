# Activador de Madora 2.0

El instalador integra este script como el activador que instala Madora en `/opt/madora` y reemplaza el lanzador de EmulationStation por un wrapper que inicia Madora.

## Qué muestra

- Presenta fases numeradas durante la activación, actualización y arranque.
- Guarda las operaciones y errores en `EASYROMS/madora/activation.log`.
- Conserva una copia de EmulationStation como `emulationstation.sh.bak`.
- Al fallar una actualización, intenta restaurar la versión anterior y muestra el error.
- Al cerrarse Madora, registra el código de salida para facilitar el diagnóstico.

La versión 2.0 ya no cambia `boot.ini`, no enmascara servicios de Plymouth y no edita los archivos de inicio de sesión. Su trabajo se limita a instalar Madora, conectar el lanzador y procesar actualizaciones.

La pantalla de estado es texto en la consola, no una ventana gráfica. Algunas fallas de bajo nivel del sistema pueden ocurrir antes de que el script llegue a mostrarla.
