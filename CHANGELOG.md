# Madora 1.0 AERO RAY · Alpha

## Renderizado sólido · Sin glass

- Elimina por completo los paneles esmerilados, reflejos y transparencias de los iconos.
- Dibuja iconos, controles y paneles con superficies sólidas para reducir trabajo gráfico.
- Retira «Frost de iconos» de Ajustes; ya no hay una opción de glass que no tenga efecto.

## Vidrio esmerilado · Solo en iconos

- Retira el efecto glass de los paneles y controles de Ajustes y del carrusel de juegos; ahora usan superficies sólidas.
- Conserva el material únicamente en las bases de los iconos y lo hace más opaco y esmerilado.
- Renombra el control visual a «Frost de iconos» para describir lo que realmente modifica.

## Arranque · Indicador circular

- Cambia la pantalla de arranque a negro sólido con un indicador giratorio de ocho puntos grises centrado, como en la referencia.
- Elimina marcas, ondas y barra de carga del arranque.

## Madora · Wordmark, Ajustes y máscaras de icono

- Retira el emblema gráfico del encabezado y del arranque; la marca se dibuja como texto.
- Ordena Ajustes como en la demo: rail superior de iconos, lista compacta a la izquierda y panel de detalle a la derecha.
- Reduce el vidrio en cada fila de Ajustes y mantiene las opciones activas fáciles de leer.
- Refuerza el fondo mate y el recorte redondeado de portadas/iconos para que la carátula no se mezcle con el fondo animado.
- Encaja el selector Inicio / Emuladores / Favoritos dentro de una cápsula uniforme.

## Vidrio SDL · Ajuste visual

- Repara la causa de la apariencia plana: el motor forzaba la opacidad de las tarjetas y ocultaba el fondo.
- Añade superficie translúcida con luz vertical, borde interior, reflejo superior y sombra breve.
- Mantiene el fondo dinámico difuminado detrás de Ajustes y permite regular la transparencia desde Personalización.
- Aplica el mismo material a paneles, tarjetas, categorías y controles sin cambiar el renderizador SDL2.

## AERO RAY

- Integra el vídeo del logotipo en el arranque con fundido y rótulo de versión alpha.
- Completa «Toda la librería»: muestra juegos, ports y aplicaciones en páginas de tarjetas redondeadas.
- Añade un pequeño rebote y fundido al fondo dinámico al cambiar de juego, con relieve claro en la carátula enfocada.
- Añade un halo radial suave en los bordes, adaptado al modo claro u oscuro y precargado como textura ligera.
- Hace translúcidos los fondos de los sliders para dejar visible la escena detrás y mejorar el contraste del control.
- Conserva la instalación anterior hasta que Madora cierre correctamente; si falla el primer arranque, el activador vuelve a la copia segura.

## Activador visible 2.0

- Muestra las etapas de instalación, actualización y arranque en la consola.
- Guarda diagnósticos en EASYROMS/madora/activation.log.
- Restaura la versión anterior si un paquete de actualización no se instala.
- Deja de editar boot.ini y de enmascarar servicios de Plymouth al activar Madora.

## Motor visual experimental para LÖVE 11.5

- Añade en `love/madora` un motor ligero de shaders con temas claro y oscuro, fondo animado y puntos reutilizables.
- Incluye panel de vidrio esmerilado, brillo limitado al elemento activo, transición de acento y adaptación de resolución.
- Añade el shader y el helper motor.boton para cápsulas oscuras con brillo satinado y contadores violeta.
- Añade una demo ejecutable a 640 × 480 y documentación de integración.

## Ajustes y bloqueo: corrección visual

- Ajusta las coordenadas y separación de las tarjetas y categorías al diseño HTML.
- Mantiene la transición de salida hasta terminar y anima las tarjetas al cambiar de categoría.
- Añade movimiento ambiental y amplía el reloj del bloqueo.

## Ajustes y bloqueo visual

- Personalización con paleta de 72 colores, seis fondos y editor de reloj, fecha y avisos.
- Guarda la disposición y el tamaño del reloj por usuario. El editor guarda con START y cancela con B.
- Panel de Ajustes con entrada deslizante de 0,65 s y vista previa del bloqueo.

## Ajustes y emuladores

- Nuevos acentos Glaciar, Cobre y Lima en Personalización.
- Ajustes muestra selectores y estados más claros con la paleta del tema activo.
- Corrige la restauración de PPSSPP independiente y amplía la detección de núcleos y ejecutables.
- Una selección explícita de núcleo no vuelve silenciosamente al emulador predeterminado si falta RetroArch.

## Personalización de Inicio

- Ajustes con colores vinculados al modo claro u oscuro y desplazamiento más rápido.
- Temas de Inicio Dinámico, Cuadrícula Wii y LITE, guardados por usuario.
- Selector de fondo de pantalla desde Personalización.

## Ajustes deslizantes

- Panel horizontal de categorías, tarjetas de 54 px y confirmación de apagado y reinicio.
- Selección de núcleos instalados y PPSSPP independiente cuando esté disponible.
- Prototipo independiente en preview/ajustes.html.

## Restablecimiento de suspensión

- Recupera el manejo de sesiones de la versión del 22 de diciembre (`ea81432`), con lanzamiento directo, pausa, reanudación y cierre por árbol de procesos.
- Retira la supervisión adicional y las excepciones de Audiofilus introducidas después de esa versión. Se conservan las animaciones y el diseño actuales.

## Audiofilus, sonido y navegación

- Audiofilus ahora conserva su servicio de reproducción mientras Madora deja su interfaz en segundo plano; cerrar su interfaz devuelve el control a Inicio sin detener la música.
- FN y el botón de encendido suspenden la interfaz del port de forma coherente; el botón de encendido también inicia la suspensión del dispositivo y vuelve a la pantalla de bloqueo al reanudar.
- Quita la barra de búsqueda de Ajustes y deja el encabezado con el título y los indicadores del sistema.
- Muestra avisos en una píldora animada y enseña el volumen en un control vertical deslizante a la derecha al usar los botones de volumen.
- Refuerza el contraste y la lectura de las categorías y opciones seleccionadas en Ajustes.
- Al cerrar Audiofilus de forma explícita, detiene también su servicio de audio aunque haya quedado independiente de la sesión de su interfaz.

## Consistencia completa en Ajustes

- Aplica la misma base de tarjetas redondeadas, separaciones y contraste a todas las categorías y filas de Ajustes.
- Da a cada tipo de opción un control alineado: interruptores, barras deslizantes, selectores y acciones.
- Mantiene el foco visible con una marca de acento y superficies más claras, sin depender solo de un contorno fino.

## Ajustes, Software y paneles

- Reordena la cabecera de Ajustes para quitar el logotipo duplicado; la marca Madora queda reservada para Inicio.
- Integra Novedades y Actualizaciones como una vista completa dentro de Software, con pestañas, notas de GitHub, versión, commit y acceso a la búsqueda/instalación.
- Rediseña Notificaciones como carrusel horizontal con tarjeta enfocada, tarjetas laterales y puntos de posición; la navegación lateral usa un resorte para moverlas.
- Alinea el Centro de control con el prototipo y da más espacio a las cuatro acciones rápidas y los controles de brillo y volumen.

## Rediseño visual Doggy

- Aplica la paleta oscura Doggy y Poppins como tipografía principal, con acentos suaves y superficies planas.
- Renueva las barras superiores de Inicio y Ajustes con marca, estado del sistema, notificaciones y perfil.
- Alinea la selección de pestañas, ajustes y pantallas de bienvenida con el nuevo contraste del tema.

## Corrección de suspensión de ports

- Mantiene identificados los ports que se desacoplan de su lanzador o crean una sesión propia.
- Durante suspensión, reanudación y cierre también busca ports desacoplados aunque el script lanzador siga activo.
- Suspender, reanudar y cerrar un port ahora alcanza también sus procesos separados; evita que una sesión anterior quede dibujándose sobre Madora.
- Refresca el árbol de procesos mientras el juego está activo para reducir la ventana en la que un port podría quedar sin registrar.

## Nueva interfaz Madora Doggy

- Incorpora el prototipo navegable 640 × 480 con arranque animado, carrusel horizontal, paneles, notificaciones y centro de control.
- Cambia la interfaz nativa a diez categorías de ajustes en el orden solicitado y mantiene sus opciones conectadas a los servicios del sistema.
- Asigna X al centro de control y Y a las notificaciones. Start conserva el menú de aplicaciones.
- Actualiza el arranque de la consola con las cinco piezas de color, la expansión central, la marca Madora y el fundido de salida.
- Publica el paquete y el instalador como Madora Doggy con su logotipo de versión.
- Reemplaza la imagen estática de arranque ArkOS en perfiles BOOT de 640×480 con el logotipo Madora Doggy basado en el HTML adjunto; el instalador conserva el logo original como `logo.bmp.bak`.
- Usa el mismo arte en el inicio animado de la interfaz y mantiene el kernel, el DTB y el arranque base requeridos por cada consola.

## Sesiones y movimiento

- Permite cerrar un juego suspendido con X desde la pantalla de bloqueo y confirmar el cierre.
- Limpia la solicitud de apertura al cancelarla y conserva el seguimiento de procesos hijos.
- Añade rebote al carrusel infinito y desplazamiento animado en Ajustes.
- Alinea la biblioteca del emulador y sus fondos con la vista virtual.

## Fluidez del carrusel y biblioteca

- Sincroniza desplazamiento y tamaño con una cámara continua que conserva velocidad al cambiar de dirección.
- Unifica el carrusel de juegos del emulador con la pantalla de inicio.
- Reduce las llamadas de dibujo de paneles redondeados en SDL2 compatible y evita redibujar la vista virtual cuando está quieta.
- Reutiliza imágenes reducidas en la vista virtual para disminuir el coste de cada cuadro.

## Animaciones rápidas y nítidas

- Acorta la respuesta del carrusel con un resorte fijo más rápido y una parada estable.
- Anima por separado la expansión de cada carátula y la barra inferior, siguiendo el prototipo entregado.
- Mantiene las carátulas a opacidad completa durante el desplazamiento para evitar que se apaguen al cambiar de selección.
- Cambia el fondo mediante un fundido breve con desenfoque ligero, sin mover la escena de lado.
- Acompasa el renderizador de respaldo a 60 Hz; el renderizador acelerado conserva VSync.
- Conserva la expansión elástica de la barra inferior y la flotación suave de la tarjeta activa.

## Madora Doggy — 22 de diciembre de 2026

- Sustituye las seis carátulas genéricas de GBA, N64, NDS, PS1, PSP y SNES por iconos 3D a color con fondo transparente.
- Actualiza sus fondos con seis paisajes suaves coordinados, recortados y ajustados a 640×480.
- Conserva las hojas originales generadas en `assets/emulators/source/` y usa los recortes directamente desde las rutas de arte existentes.
- Identifica la versión actual como Madora Doggy en la interfaz, los ajustes, el instalador y el constructor de imagen.
- Comprueba automáticamente las actualizaciones de Madora y el catálogo oficial de PortMaster al iniciar y cada seis horas, sin abrir su ventana gráfica.
- Notifica ports nuevos del catálogo y compara el MD5 remoto con el guardado por PortMaster para indicar qué ports instalados tienen actualización disponible.
- Conserva las notificaciones recientes entre sesiones y permite abrir la sección de actualizaciones correspondiente al seleccionar una alerta.

## Instalador de imagen ArkOS4Clone — 18 de diciembre de 2026

- El instalador puede unir y descomprimir ArkOS4Clone, mostrar los perfiles DTB de la imagen y pedir que se elija la consola antes de grabar una SD.
- Acepta el archivo `.img` directamente; los formatos `.img.xz` y `.7z.001` quedan como alternativas comprimidas.
- Detecta discos extraíbles, muestra el modelo y la capacidad del destino y pide confirmación antes de borrar la tarjeta.
- Aplica el perfil DTB, `boot.ini` y el logo seleccionado después de escribir la imagen.
- Parchea el primer arranque para restaurar Madora después de que ArkOS recrea EASYROMS e inicia el activador automáticamente; el instalador existente también aplica esta protección.
- Al instalar Madora sobre una SD ya grabada, lee los perfiles DTB desde BOOT y permite elegir modelo/pantalla; el perfil actual queda preseleccionado y los archivos de arranque se respaldan.

## Pulido visual y sonoro — 22 de diciembre de 2026

- Antialias de cobertura subpíxel en esquinas de carátulas y controles para reducir bordes dentados.
- Transición lateral del carrusel más larga, con curva de entrada/salida suave, fundido de tarjetas y soporte para desplazamientos de varias posiciones.
- Entrada y regreso a juegos con fundido más lento y sincronizado.
- Añade `Digital Dreams.mp3` como tema de menú prioritario y suaviza/limita la repetición rápida de los efectos de navegación.
- Añade desplazamientos breves y suaves entre pasos del asistente.

## Constructor local de imagen para ArkOS4Clone

- Añade un constructor que toma ArkOS4Clone 20261126, conserva sus particiones y perfiles de arranque por consola, instala Madora como interfaz principal y produce una imagen SD `.img.xz` con suma SHA-256.
- El constructor trabaja sobre una copia, deja el archivo base intacto y no graba tarjetas SD.
- Añade un iniciador que conserva la restauración de EmulationStation y aplica actualizaciones pendientes de Madora al arrancar.
- No se publica ni se genera una imagen final desde este equipo todavía: la actualización del kernel WSL fue bloqueada por el entorno local.

## Shaders planos y transiciones coordinadas

- Reemplaza los shaders de barras con una versión plana de dos colores, sin gradientes ni efectos añadidos.
- Simplifica las transiciones a un fundido de entrada o salida con progreso compartido para mantener sincronizados paneles, tarjetas y etiquetas.
- Documenta que el orden y el movimiento pertenecen al layout 640×480; los shaders solo dibujan el relleno plano y el fundido, con fallback SDL.

## Renderizado SDL plano

- Actualiza el motor SDL usado por las vistas para dibujar superficies mates de un solo relleno, contorno de foco y fondo uniforme; elimina sombras y capas superpuestas.
- Quita parámetros de cristal que no intervenían en el renderizado para evitar controles visuales sin efecto.

## Carátulas de emuladores y selección activa

- Incorpora las seis carátulas 192×128 y sus seis fondos 640×480 para PSP, GBA, PS1, NDS, N64 y SNES; PS1 se asigna al sistema interno `psx`.
- Usa las carátulas y fondos del sistema en la biblioteca, el carrusel y la vista de juegos de cada emulador.
- Al iniciar una ROM, vuelve a resolver el comando con la preferencia de emulador guardada para evitar usar un comando anterior en caché.
- Unifica el redondeado de rellenos, contornos e imágenes con una misma curva y radios alineados a la cuadrícula de 8 px.

## Cuadrícula 640×480 y biblioteca — 18 de diciembre de 2026

- Reordena la pantalla de inicio, las tarjetas de biblioteca, los cuadros de perfil, el teclado y los paneles de Ajustes sobre una cuadrícula de 8 px con márgenes seguros de 16 px, encabezado de 32 px y pie de 32 px.
- Unifica el recorte de las portadas y reduce los radios desiguales que hacían que las imágenes parecieran flotantes dentro de sus marcos.
- Retira el catálogo propio de Madora y sus pantallas e iconos; PortMaster instalado sigue disponible como utilidad del sistema.
- Añade un trabajador asíncrono para importar `gamelist.xml` de EmulationStation, mostrar progreso, pausar o cancelar, guardar un índice JSON y limitar miniaturas de caché a 256 px.
- Añade shaders GLES pequeños para barras y transiciones, con la especificación del fallback de primitivas SDL y las coordenadas de la interfaz en `docs/ui-grid-640x480.md`.

## Revisión de KOKONUT 2 — 18 de diciembre de 2026

- Ajusta el carrusel para que las carátulas visibles queden dentro del área segura; el marco y la imagen usan la misma geometría alineada a 8 px y un solo panel.
- El importador ahora respeta pausa/cancelación entre sistemas y juegos, e informa mientras lee los `gamelist.xml`.
- Corrige la especificación de cuadrícula para que describa las posiciones reales del inicio y deja explícito que los shaders son fuentes de referencia sin conexión al `SDL_Renderer` actual.
- Corrige la altura faltante del panel de búsqueda en Ajustes que detenía la compilación ARM64.

## Instalador multi consola y ajustes de bloqueo — 18 de diciembre de 2026

- El instalador detecta el DTB referido por el `boot.ini` actual y solo aplica el perfil oficial cuando coincide; conserva el BOOT original si no puede identificarlo.
- Añade el perfil incluido R36S/RG351MP y permite seleccionar un ZIP BOOT de otra consola con `boot.ini`, `logo.bmp` y el DTB requerido; `Image` se instala cuando viene incluido.
- Respalda `boot.ini`, `logo.bmp`, `Image` y cada DTB que vaya a reemplazar con archivos `.bak`.
- Ajustes de pantalla de bloqueo ahora permite configurar, cambiar y quitar un PIN numérico de seis dígitos con confirmación y comprobación del PIN actual.
- La pantalla de PIN permite recorrer el teclado numérico con la cruceta y confirmar con A; al elegir en el arranque un perfil con PIN, pide el código antes de abrir el inicio.
- El PIN queda guardado en el archivo local del perfil; los fondos de bloqueo se seleccionan y persisten desde el explorador de imágenes.
- Los ajustes de pantalla de bloqueo ahora aplican el color del reloj, los efectos de distorsión, el estilo de contorno y el tamaño del botón de desbloqueo.

## Inicio, ajustes y pantalla de bloqueo — 12 de diciembre de 2026

- Inicio acerca la portada principal y el carrusel a la referencia de Stitch, y ordena los datos del juego debajo de las carátulas.
- Añade pestañas visibles para biblioteca, volver a jugar y aplicaciones, enlazadas a la cruceta; aumenta el tamaño y el contraste de búsqueda, accesos, texto e iconos.
- La navegación lateral de Ajustes gana espacio, etiquetas más legibles e iconos por sección.
- La pantalla de bloqueo reorganiza reloj, perfil, sesión suspendida y recomendaciones; sus carátulas pequeñas se reducen antes de procesarse para evitar trabajo y memoria innecesarios.
- La interfaz usa el modo de pantalla disponible cuando supera 640×480 y un filtrado de mejor calidad. La R36S conserva su resolución física nativa de 640×480.

## Rediseño Stitch de Inicio y arranque — 11 de diciembre de 2026

- Inicio usa el fondo dinámico de la carátula seleccionada con una capa oscura ligera; el fundido cambia al mismo tiempo que el foco y evita efectos de desenfoque costosos.
- La zona principal muestra sistema, nombre, estado y botón Jugar; la tira horizontal ensancha la tarjeta enfocada y mueve las carátulas vecinas en la misma transición.
- Los accesos inferiores abren Perfil, Tienda, Capturas, Controles y Ajustes. START o X abre la Biblioteca; FN + X busca por nombre de juego o sistema; FN + R3 guarda una captura.
- La barra superior y las indicaciones inferiores siguen el marco compacto de Stitch, y las pantallas usan transiciones breves para responder con fluidez.
- El arranque muestra R36S y «Powered by», sin la marca Madora en el logo.

## Transición coordinada del carrusel — 11 de diciembre de 2026

- Al moverse entre juegos, la carátula enfocada se contrae mientras la siguiente se expande; ambas y las demás carátulas se desplazan en la misma transición.
- El contorno y la etiqueta de foco acompañan el movimiento con fundidos sincronizados, y el título cambia con un deslizamiento y fundido breve.
- La transición usa una curva suave de aproximadamente 180 ms para mantener una respuesta rápida y continua.

## Carrusel horizontal de juegos recientes — 11 de diciembre de 2026

- La carátula seleccionada se ensancha horizontalmente desde el lado izquierdo y las siguientes quedan alineadas a su derecha, como en la referencia de Stitch.
- El ancho cambia con una transición suave al moverse entre juegos; se mantienen la barra superior, pestañas, biblioteca y controles inferiores.
- La cruceta izquierda y derecha cambia de juego; arriba y abajo lleva el foco entre juegos y pestañas.

## Biblioteca vertical con expansión — 11 de diciembre de 2026

- Inicio presenta los juegos y emuladores como una lista vertical de tres filas visibles.
- La cruceta arriba y abajo recorre la lista; al llegar al final se puede cambiar de pestaña. Ya no abre la Biblioteca al pulsar abajo.
- La fila enfocada se expande con animación y la carátula crece junto con el panel; al cambiar de selección, la fila anterior se contrae suavemente.
**Nombre de publicación: KOKONUT 2**

## Buscador de actualizaciones — 11 de diciembre de 2026

- El verificador recibe la ruta EASYROMS activa, tanto si la consola usa `/roms` como `/roms2`.
- La búsqueda espera hasta 35 segundos una respuesta de GitHub y explica si hay una versión nueva, si Madora ya está actualizada o si no hubo conexión.
- Si el servidor tarda demasiado o no se puede leer el resultado, Ajustes y Notificaciones muestran un mensaje útil en lugar de quedarse sin respuesta.

## Ajuste visual de navegación — 10 de diciembre de 2026

- La barra superior ahora concentra búsqueda, ajustes, notificaciones, Wi-Fi, batería, hora y perfil en una fila compacta.
- El Inicio presenta un juego reciente en una carátula horizontal que se despliega con fundido al seleccionarlo; título y tipo aparecen debajo, sin una placa flotante.
- Inicio, Tienda, Multimedia, Galería, Archivos y Ajustes se abren desde la Biblioteca en una lista vertical navegable con la cruceta.
- Los iconos de navegación, OOBE, Biblioteca y Multimedia se dibujan con la fuente Material Icons de Google, incluida localmente para funcionar sin internet.
- La selección usa contornos completos y el foco ya no agranda las tarjetas de forma brusca.
- La barra inferior muestra los controles MADORA, búsqueda, ajustes y selección con un diseño fijo.

## Rediseño mate y transiciones unificadas

- Se retiró el motor Glass y se sustituyó por paneles mate opacos, fondos limpios y contornos simples en todas las vistas.
- Las opciones de opacidad y refracción del cristal ya no se guardan ni aparecen en Ajustes; los valores antiguos del archivo de usuario se ignoran al cargarse.
- El selector de perfiles usa las mismas superficies y paleta de Madora; al confirmar o volver, avatar y juegos comparten el mismo fundido de escena con movimiento breve.
- Los perfiles hacen una entrada corta con fundido y escala contenida, mientras el movimiento de selección es idéntico al ritmo de las tarjetas de juego.

## Revisión visual de Stitch

- Se sustituyó el nombre y uso del pintor antiguo por `MadoraDesignEngine`, compartido por Inicio, Ajustes, bloqueo, OOBE, perfiles, tienda, multimedia y archivos.
- El motor unifica fondos, tarjetas, botones, chips y filas seleccionadas con superficies opacas, radios consistentes y un acento de selección; no dibuja desenfoque ni refracción.
- Inicio muestra los juegos recientes con carátula y metadatos; la Biblioteca reúne las aplicaciones del sistema en una lista vertical.
- El OOBE presenta las cuatro etapas de Stitch (Perfil, Sistema, Wi-Fi y Favoritos), manteniendo los campos y opciones completos que ya recoge.
- La pantalla de bloqueo ya no dibuja la cuadrícula ni el contorno antiguo de consola. Ahora presenta reloj grande, perfil, sesión suspendida, recomendaciones laterales y accesos de desbloqueo.
- Ajustes usa una barra de búsqueda superior, navegación lateral de diez secciones en el orden de la referencia y filas planas con divisores para reducir el aspecto de mosaicos.

## Nueva experiencia basada en Stitch

- Inicio adopta una barra superior compacta con búsqueda, ajustes, notificaciones, reloj, red, batería y perfil, siguiendo el diseño de consola Deck del proyecto Madora.
- Ajustes presenta las diez secciones en el orden de la referencia: Pantalla y audio, Red y Wi-Fi, Controles, Fondo y personalización, Carátulas de juegos, Emuladores, Ajustes dArkOS, Sistema y actualizaciones, Apagado y avanzados, y Más ajustes.
- Las opciones existentes se reagruparon conservando sus acciones y preferencias; cuenta, colecciones y scraper siguen disponibles dentro de Más ajustes.
- La cabecera de Ajustes ahora incluye regreso al Inicio, búsqueda, modo visual, hora y avatar.

## Corrección del botón de encendido

- La suspensión ya no fuerza el brillo de hardware a cero antes de dormir; así Madora evita dejar la retroiluminación bloqueada si el firmware no puede suspender.
- Al volver del reposo se reconstruye la ventana y el renderer SDL antes de mostrar la lockscreen, y se restaura el brillo configurado.
- Si el sistema no logra suspender, Madora vuelve a la lockscreen con un aviso en vez de quedarse con la pantalla negra.
- El evento de encendido se toma del dispositivo físico aunque comparta nodo con el mando, y se ignora el evento de despertar para evitar una segunda suspensión inmediata.

## Ajuste visual de transición

- Las tarjetas usan capas mate ligeras y contornos claros para que el contenido siga siendo protagonista.
- Las ventanas entran y salen con un movimiento corto y desaceleración suave; al abrir o cerrar una app, su icono acompaña el fundido con una expansión leve y ecos casi invisibles.

## Correcciones de estabilidad y fluidez

- El centro R2 ahora muestra actividad general (instalaciones, cambios y avisos); la búsqueda e instalación de actualizaciones se inicia desde Ajustes.
- La tecla física de encendido dedicada queda bajo control de Madora durante su ejecución: fundido a negro, suspensión del sistema y regreso a la pantalla de bloqueo al reanudar.
- El avatar y la barra superior solo se muestran en Inicio y dejan libre el encabezado de las listas de emuladores y juegos.
- La salida normal de un juego ya no vuelve a escanear toda la biblioteca; solo se refresca al cerrar PortMaster.
- Los paneles se dibujan directamente en el renderer sin efectos de refracción ni texturas grandes por tarjeta.
- Las preferencias por sistema fuerzan el core seleccionado de RetroArch o Drastic al lanzar una ROM; las preferencias antiguas de cores se migran automáticamente.
- Ajustes agrupa primero Juegos, Emuladores y Colecciones, y mantiene juntos los controles de interfaz, sonido, mandos, scraper, red y sistema.

## Novedades

- Editor de pantalla de bloqueo con fondo propio, estilos de distorsión y contorno, color del reloj y tamaño ajustable de «Continuar» con vista previa.
- Página Cuenta en Ajustes con avatar redondo, cambio de nombre y edad del perfil.
- Multimedia reemplaza el acceso musical a Aroa e integra biblioteca de canciones, imágenes y vídeos desde EASYROMS.
- Centro de notificaciones accesible con R2 para avisos generales de actividad y nuevas instalaciones.
- Búsqueda e instalación de actualizaciones desde Ajustes, con descarga en la consola y reinicio al terminar.
- Ajustes presenta la cuenta, apariencia y pantalla de bloqueo en páginas dedicadas, con filas y encabezados ordenados.
- Guía de actualizaciones y CHANGELOG en pantalla completa, con lectura de GitHub en segundo plano para mantener la interfaz fluida.

## Mejoras y rendimiento

- Se retiraron Solid Glass, sus controles de configuración y la cuadrícula de fondo anterior; Madora ahora usa superficies mate compatibles con la nueva UI.
- Al volver de un juego o port, Madora cierra y vuelve a crear su ventana y renderer SDL para recuperar la pantalla KMS/DRM.
- La salida completa con FN + START termina en la pantalla principal y aparece con el fundido de regreso.
- La actualización pendiente muestra «INSTALANDO ACTUALIZACIONES DE MADORA» antes de abrir la interfaz; al completarse, reinicia la consola para arrancar con el paquete nuevo.
- El instalador de Windows descarga el paquete BOOT de la misma publicación para incorporar `boot.ini` y el logo, incluso cuando no están junto al `.exe`.
- El arranque muestra el logotipo Madora y «powered by madorA»; la animación de inicio presenta primero R36S y después Madora.
- OOBE conserva la configuración de usuario, avatares redondos, preferencias de pantalla y transiciones entre pasos.
- La pantalla de bloqueo entra con un movimiento vertical breve y un fundido; los ajustes existentes para reloj siguen guardados.
- Multimedia reproduce audio compatible con SDL_mixer, previsualiza imágenes y abre vídeos con mpv o ffplay si están instalados.
- En KOKONUT 2, la interfaz identificaba el lanzamiento como Madora 2 KOKONUT.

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
# Madora Doggy — corrección de suspensión de ports

## Corrección de errores
- Los lanzadores de ports y juegos ahora quedan bajo un supervisor que recoge los procesos que se separan o cambian de grupo.
- Suspender, reanudar y cerrar usan los procesos identificados de la sesión activa; evitan actuar sobre un grupo ajeno si se reutiliza un PID.
- Si la reanudación no puede completar el cambio, la sesión vuelve a quedar suspendida para que no se mezclen el juego y la interfaz.

# Madora Doggy — actualización de interfaz

## Novedades
- Centro de control y notificaciones en una hoja inferior inspirada en el prototipo, con entrada y salida animadas.
- Pantalla de bloqueo con reloj, avisos y fondo animado en bucle.
- Nueva sección **Software** con búsqueda de actualizaciones, versión, commit y notas.

## Mejoras
- Ajustes a pantalla completa, sin tarjetas exteriores y con una cabecera legible sobre las opciones desplazables.
- El avatar se muestra en la configuración de la cuenta, no en la cabecera general de Ajustes.
- El fondo de bloqueo se reduce a cuadros de 320×240 para bajar el coste de memoria y renderizado.
- El seguimiento normal de juegos reduce las lecturas de `/proc`; el rastreo ampliado de procesos desacoplados se reserva para suspender o cerrar.

## Corrección de errores
- El acceso a la comprobación de actualizaciones desde una notificación abre ahora la sección Software.

## Avisos importantes
- Los cuadros del fondo animado se generan en GitHub Actions a partir de `assets/lockscreen/madora-fondo.mp4`.
## Madora Shop y sonido

- Madora Shop muestra el catálogo oficial de PortMaster y permite instalar el port seleccionado mediante HarbourMaster.
- La tienda funciona en segundo plano y conserva el catálogo local para consultarlo sin conexión. Las instalaciones requieren conexión y PortMaster.
- La música de fondo se selecciona desde Ajustes > Sonido. Multimedia conserva las fotos y vídeos.
- Se añaden los iconos de Madora Shop y Madora Online. El servicio online todavía no está configurado.

## Diseño de Ajustes y Tienda

- Ajustes utiliza el panel oscuro, las pestañas y las tarjetas de la referencia.
- Tienda incorpora destacado, cuadrícula de tres columnas y ficha de cada port.
- La tienda mantiene el catálogo real y la instalación mediante PortMaster.

## Tienda de actualizaciones

- Las versiones con nombre se descargan desde Tienda > Updates.
- Ajustes > Software instala el paquete descargado y reinicia la consola.
- GitHub publica el nombre de la versión junto al paquete.
