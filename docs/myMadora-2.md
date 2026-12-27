# myMadora 2.0

El instalador conserva el asistente de instalación de SD y añade el centro de gestión de myMadora.
La compilación de GitHub publica `myMadora.exe` junto al nombre anterior para mantener la compatibilidad.

## Conectar la consola

1. Instala o actualiza Madora con esta versión. La consola necesita Python 3 y conexión Wi-Fi.
2. En la consola abre **Ajustes → Red → myMadora por Wi-Fi**. Pulsa otra vez la opción para mostrar el PIN si todavía aparece el mensaje de inicio. La dirección está en **Red → Dirección IP**.
3. En el PC abre **Abrir myMadora**, introduce la IPv4 y el PIN y pulsa **Conectar**. Ambos equipos deben estar en la misma red local. La conexión usa el puerto TCP 8765 y HTTP local sin cifrado. Úsala en una red de confianza.
4. La biblioteca muestra la batería cuando el sistema ofrece una lectura y ordena los juegos por aperturas registradas desde la instalación de esta versión. Selecciona un juego para bloquearlo o permitirlo. El bloqueo se aplica al iniciar desde Madora y se comparte entre perfiles.
5. Al terminar elige **Desconectar myMadora** en la consola. El servicio también se detiene al cerrar Madora.

El control parental limita el lanzamiento desde Madora. Una persona con acceso directo a los archivos de la SD o a otros lanzadores puede eludirlo. No sustituye los controles del sistema operativo.

## Personalización

En **Personalización → Abrir editor de logo de arranque** se puede elegir una imagen, cambiar el fondo y ajustar texto y tamaño. El editor exporta un BMP RGB de 24 bits de 640 × 480. Guarda el archivo en el destino correspondiente a tu consola. La ubicación y formato de arranque dependen del modelo. El editor no modifica automáticamente `boot.ini` ni el contenido de la partición de arranque.
