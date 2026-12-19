# Importador local de metadatos

`src/core/ScraperWorker.hpp` contiene el trabajador desacoplado del render SDL. La pantalla de Ajustes inicia, pausa o cancela el hilo; la UI solo consulta una instantánea de progreso protegida por atomics y mutex.

## Flujo

1. Recorre las carpetas de sistemas bajo la raíz EASYROMS configurada.
2. Lee los `gamelist.xml` existentes de EmulationStation y extrae ruta, título, descripción, desarrollador, género, año e imagen.
3. Si una imagen supera 256 px en su dimensión mayor, crea una miniatura PNG dentro de `madora/cache/thumbnails`.
4. Escribe el índice en `madora/cache/scraper-index.json` mediante un archivo temporal y renombrado al finalizar, para evitar dejar un índice parcial.

El progreso y el texto de estado se muestran en Ajustes y, mientras trabaja, como indicador compacto en la barra superior. La cancelación descarta el índice temporal; pausar detiene el indexado sin bloquear el hilo de presentación.

## Alcance actual

Este paso importa metadatos que EmulationStation ya obtuvo. No realiza solicitudes a ScreenScraper, TheGamesDB ni libretro, y no descarga medios. Conectar proveedores remotos requiere implementar adaptadores, manejo de credenciales y límites de solicitudes; el diseño deja ese trabajo separado del render y del formato local.

## Carátulas futuras

Las portadas existentes asociadas en `gamelist.xml` se conservan y se indexan con el resto de los medios. Las nuevas carátulas de sistemas/emuladores que se entreguen después pueden añadirse al recurso visual de cada elemento sin cambiar el esquema del índice de juegos.
