# Motor visual de Madora para LÖVE 11.5

Esta carpeta contiene motor.lua y un ejemplo ejecutable en main.lua. Requiere LÖVE 11.5. El motor usa el lenguaje de shaders de LÖVE, que LÖVE traduce para el controlador gráfico disponible, incluidas las rutas OpenGL ES compatibles.

## Ejemplo

Coloca ambos archivos juntos y ejecuta love love/madora. En la demo usa ← y → para cambiar el color y Tab para alternar claro/oscuro.

~~~lua
local motor = require("motor")

function love.load()
    love.window.setMode(640, 480, { vsync = 0, msaa = 0 })
    motor.iniciar()
end

function love.update(dt)
    motor.actualizar(dt)
end

function love.draw()
    motor.componer(function()
        motor.fondo({ 0.3, 0.55, 0.95 })
        -- Dibuja aquí el fondo y la UI que quedarán detrás del panel de vidrio.
    end)
    motor.usar("vidrio", {
        x = 40, y = 300, ancho = 300, alto = 90,
        difuminado = 4, opacidad = 0.82
    }, function()
        love.graphics.rectangle("fill", 40, 300, 300, 90, 22, 22)
    end)
    motor.boton(40, 180, 210, 54, "All Assets", "76731")
end
~~~

motor.fondo(color) interpola suavemente el color del juego. motor.tema("claro") o motor.tema("oscuro") cambia la paleta. motor.registrar(nombre, codigo) compila y valida uniforms. motor.usar(nombre, parametros, funcionDeDibujo) crea una máscara temporal en un Canvas persistente y dibuja el efecto dentro del rectángulo opcional x/y/ancho/alto, limitando el trabajo del shader al área visual. El ejemplo de LÖVE ajusta su bucle a 15 FPS después de ocho segundos sin entrada.

motor.boton(x, y, ancho, alto, texto, contador, opciones) dibuja la cápsula oscura satinada y, si se da un contador, la píldora violeta interior. Usa el shader boton para el cuerpo y la insignia. La demo presenta la misma apariencia en todas sus opciones.

El vidrio toma como fondo la escena dibujada previamente con motor.componer. Las texturas de escena y máscara, el patrón, los canvases de fondo y los tres shaders se crean una vez en motor.iniciar. El modo reducido se activa si la media de los últimos cinco segundos activos cae por debajo de 45 FPS y baja el fondo a 80 × 60, 8 FPS.
