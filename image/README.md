# Imagen Madora para consolas RK3326

La salida de este constructor es una imagen cruda de tarjeta SD, comprimida como `.img.xz`; **no es una ISO**. Parte de una imagen ArkOS4Clone ya descargada y agrega Madora Doggy como interfaz principal. Conserva el firmware de arranque, el selector de consola/DTB y el contenido existente de EASYROMS. No graba ni modifica una tarjeta física.

## Crear la imagen

1. Usa una computadora Linux con soporte de loop devices, FAT, ext4 y NTFS. Se requieren herramientas `xz`, `losetup`, `mount`, `rsync`, `parted`, `e2fsck`, `fsck.vfat` y `readelf`, acceso root y espacio libre suficiente para una imagen de 12 GiB más la compresión temporal.
2. Compila Madora para ARM64 con las dependencias SDL2 indicadas en el `README` del proyecto, de modo que el ejecutable quede en `build/madora-ui`. También puede usarse un ejecutable ARM64 comprobado llamado `madora-ui` en la raíz del repositorio.
3. Conserva una copia de la base original y ejecuta:

   ```sh
   sudo ./image/build-madora-image.sh /ruta/ArkOS4Clone-20261126.img.xz /ruta/Madora-Doggy.img.xz
   ```

El proceso verifica la base comprimida, trabaja sobre una copia, agrega la UI y el iniciador de Madora y verifica los sistemas de archivos antes de comprimir. La imagen original no cambia. El archivo `.sha256` se genera junto a la salida.

## Compatibilidad y límites

- El constructor exige la estructura de tres particiones BOOT, Linux y EASYROMS y busca el iniciador de EmulationStation en las dos rutas usadas por el instalador de Madora.
- El constructor conserva los `boot.ini`, kernels y DTB del firmware base porque identifican el modelo y el panel. El selector de ArkOS4Clone sigue eligiendo el perfil correcto. El logo de BOOT se reemplaza cuando el formato coincide y se guarda una copia `.bak`.
- Para perfiles cuya pantalla use la misma resolución y profundidad BMP que el logo Madora, el constructor instala el logo estático Doggy en la partición BOOT y guarda `logo.bmp.bak`. El arranque animado aparece después, al iniciar la interfaz Madora. U-Boot no puede ejecutar la animación HTML.
- No se copian juegos ni BIOS. La imagen adjunta contiene varias herramientas y recursos del firmware base; antes de distribuir públicamente una imagen derivada hay que conservar los avisos de licencia de sus componentes y revisar los derechos de cada recurso incluido.
- Para instalarla en una SD hay que escribir la imagen completa con una herramienta de grabación de discos. Eso borra el contenido de la SD elegida; este constructor no realiza esa operación.

## Base y atribución

La base de trabajo del usuario es **ArkOS4Clone 20261126**. El código fuente del proyecto ArkOS4Clone publica una licencia MIT, pero la imagen agrega componentes de otros proyectos con sus propias licencias. Mantén los créditos y avisos originales que vienen en la base. Consulta el [repositorio ArkOS4Clone](https://github.com/lcdyk0517/arkos4clone) y sus [notas de la versión 20261126](https://github.com/lcdyk0517/arkos4clone/releases/tag/20261126).
