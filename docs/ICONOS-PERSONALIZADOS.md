# Iconos personalizados de Madora

Sube tus iconos a la tarjeta SD, dentro de:

```text
EASYROMS/madora/icons/
```

En algunas instalaciones, la misma carpeta aparece como `/roms/madora/icons/` o `/roms2/madora/icons/`. No hace falta volver a compilar ni cambiar el instalador: Madora busca los archivos ahí al iniciar.

Usa el identificador del elemento como nombre y formato PNG, JPG o JPEG. Para conservar transparencia y bordes suaves, se recomienda PNG cuadrado de 512 × 512 píxeles.

Ejemplos:

```text
drawer_store.png
drawer_portmaster.png
drawer_settings.png
emu_gba.png
emu_nds.png
port_Celeste.png
rom_gba_MiJuego.png
```

Las imágenes se aplican a los elementos de Home y del cajón de aplicaciones. Para los ports, el identificador incluye `port_` seguido del nombre de su script. Para los emuladores, usa `emu_` seguido del nombre de la carpeta del sistema.
