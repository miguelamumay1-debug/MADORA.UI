# Madora 2 KOKONUT

**Nombre de publicación: KOKONUT 2**

## Novedades

- Editor de pantalla de bloqueo con fondo propio, estilos de distorsión y contorno, color del reloj y tamaño ajustable de «Continuar» con vista previa.
- Página Cuenta en Ajustes con avatar redondo, cambio de nombre y edad del perfil.
- Multimedia reemplaza el acceso musical a Aroa e integra biblioteca de canciones, imágenes y vídeos desde EASYROMS.
- Centro de notificaciones accesible con R2, con avisos de actualizaciones y nuevas instalaciones.
- Centro de notificaciones con búsqueda remota, estado de versión, aviso de actualización disponible y acción para descargar e instalar desde la consola.
- Ajustes presenta la cuenta, apariencia y pantalla de bloqueo en páginas dedicadas, con filas y encabezados ordenados.
- Guía de actualizaciones y CHANGELOG en pantalla completa, con lectura de GitHub en segundo plano para mantener la interfaz fluida.

## Mejoras y rendimiento

- Solid Glass ahora usa un relleno translúcido más tenue, contornos finos y sombra discreta; eliminé el halo y la franja refractiva que se veían demasiado fuertes en la pantalla de la R36S.
- Al volver de un juego o port, Madora cierra y vuelve a crear su ventana y renderer SDL para recuperar la pantalla KMS/DRM.
- La salida completa con FN + START termina en la pantalla principal y aparece con el fundido de regreso.
- La actualización pendiente muestra «INSTALANDO ACTUALIZACIONES DE MADORA» antes de abrir la interfaz; al completarse, reinicia la consola para arrancar con el paquete nuevo.
- El instalador de Windows descarga el paquete BOOT de la misma publicación para incorporar `boot.ini` y el logo, incluso cuando no están junto al `.exe`.
- El arranque muestra el logotipo Madora y «powered by madorA»; la animación de inicio presenta primero R36S y después Madora.
- OOBE conserva la configuración de usuario, avatares redondos, preferencias de pantalla y transiciones entre pasos.
- La pantalla de bloqueo entra con un dibujo central de consola de tres paneles y una aparición gradual.
- Multimedia reproduce audio compatible con SDL_mixer, previsualiza imágenes y abre vídeos con mpv o ffplay si están instalados.
- La interfaz identifica el lanzamiento como Madora 2 KOKONUT.

## Corrección de errores

- Evita volver a dibujar sobre un renderer KMS/DRM que un port pudo dejar inutilizable al salir.
- Las actualizaciones incompletas revierten los archivos temporales y abren la versión instalada que ya funcionaba.
- La lectura de las notas de GitHub ya no bloquea el hilo de dibujo de Ajustes ni deja la pantalla vacía mientras espera la red.
- FN inicia la pausa mientras sigue presionado (con una ventana corta para reconocer FN + START), para no esperar a que un port reaccione al soltar el botón; FN + START cierra la sesión del juego de forma explícita.
- La salida de Multimedia conserva las transiciones existentes de Madora.

## Avisos importantes

- El logotipo publicado en Releases conserva la numeración gráfica actual (v1); el nombre de esta versión de Madora es KOKONUT 2.
- Los vídeos necesitan que la consola tenga instalado `mpv` o `ffplay`; los archivos multimedia se buscan en `EASYROMS/madora/media`, `EASYROMS/madora/images` y `EASYROMS/madora/videos`.
- La lectura del CHANGELOG remoto necesita conexión; sin ella, Ajustes usa una copia local disponible.
