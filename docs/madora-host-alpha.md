# Madora Host Alpha 2.0

Host comparte la imagen del framebuffer Linux en la red local mediante un navegador. En la consola conecta Wi-Fi y abre **Ajustes → Red → Madora Host Alpha**. En la TV abre la dirección `http://IP-DE-LA-CONSOLA:8766` y pulsa **Pantalla completa**. La imagen se ajusta a 640 × 480 manteniendo las proporciones. Para terminar usa **Detener Madora Host**.

En **Calidad de transmisión** selecciona Estable (15 FPS), Equilibrado (20 FPS) o Fluido (30 FPS). El navegador muestra los FPS capturados y los FPS recibidos. La calidad seleccionada se aplica al volver a iniciar Host.

## Requisitos y límites de esta versión

- Python 3, FFmpeg con entrada `fbdev` y codificador MJPEG, y acceso de lectura a `/dev/fb0`.
- La TV y la consola deben estar en la misma red. El receptor necesita un navegador compatible con MJPEG multipart. Algunos navegadores de TV no lo admiten.
- Se transmite el framebuffer del sistema. Los juegos que dibujan directamente mediante GPU, DRM u otro framebuffer pueden aparecer en negro. Aún no se transmite audio ni se garantiza una tasa de 30/60 FPS. El codificador utiliza CPU y puede afectar al juego.
- El receptor conserva solo el cuadro más reciente y limita el búfer TCP para reducir retraso acumulado. La calidad MJPEG se ajusta por perfil.
- La transmisión HTTP local es visible para otros equipos de la red. Actívala solo en una red de confianza y detenla al terminar.
- Esta fase no incluye descubrimiento automático de televisores ni receptor nativo. No modifica la configuración del sistema ni instala paquetes automáticamente.

Para diagnosticar si FFmpeg tiene soporte de captura, ejecuta `ffmpeg -devices` en la consola y comprueba que aparece `fbdev`. Si la dirección no responde, comprueba que el proceso está activo, que la consola tiene IP y que el dispositivo de captura es accesible.
