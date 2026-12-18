# Paquete BOOT personalizado por consola

El instalador acepta un ZIP de una consola por paquete. Pon los archivos en la raíz del ZIP o dentro de una carpeta `boot/`:

```text
mi-consola-boot.zip
└── boot/
    ├── boot.ini
    ├── logo.bmp
    ├── Image       (si boot.ini lo carga)
    ├── uInitrd     (si boot.ini lo carga)
    └── consola.dtb (el nombre debe coincidir con el DTB indicado en boot.ini)
```

El instalador valida que `boot.ini` y `logo.bmp` existan, que `logo.bmp` sea un BMP y que el DTB y los archivos `Image`/`uInitrd` referidos por `boot.ini` estén incluidos. Conserva una copia `.bak` de cada archivo de BOOT que reemplace. Un paquete personalizado debe contener los archivos correctos para el modelo y la versión de sistema de esa consola.

Para sumar un modelo al perfil oficial de Madora, agrega y verifica sus propios archivos BOOT antes de ofrecerlo como opción predeterminada. Si la detección automática no reconoce un DTB, el instalador deja intacto el BOOT existente y aun puede instalar los archivos de Madora en EASYROMS.
