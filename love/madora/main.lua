-- Demo for motor.lua. Run with: love love/madora
local motor = require("motor")

local swatches = {
    { 0.34, 0.56, 0.98 }, -- azul hielo
    { 0.72, 0.46, 0.92 }, -- violeta
    { 0.23, 0.76, 0.58 }, -- menta
    { 0.96, 0.54, 0.36 }, -- coral
}
local selected = 1
local expanded = 0
local targetExpanded = 0
local selectedColor = swatches[selected]
local motorTheme = "claro"

function love.load()
    love.window.setMode(640, 480, { resizable = false, vsync = 0, msaa = 0, highdpi = false })
    love.window.setTitle("Madora · Shader demo")
    motor.iniciar()
end

local function cardRect(index)
    local base = 86
    local gap = 18
    local x = 68 + (index - 1) * (base + gap)
    if index > selected then x = x + expanded end
    return x, 190, index == selected and (base + expanded) or base, 94
end

function love.update(dt)
    motor.actualizar(dt)
    expanded = expanded + (targetExpanded - expanded) * math.min(1, dt * 13)
    targetExpanded = 46
end

function love.draw()
    motor.componer(function()
        motor.fondo(selectedColor)
        love.graphics.setColor(0.12, 0.16, 0.24, 0.78)
        love.graphics.rectangle("fill", 20, 22, 600, 436, 24, 24)
        love.graphics.setColor(1, 1, 1, 0.96)
        love.graphics.print("madora", 42, 38, 0, 1.4, 1.4)
        love.graphics.setColor(0.70, 0.76, 0.88, 1)
        love.graphics.print("LIGHT / DARK · FROSTED PANELS", 42, 70)
        love.graphics.setColor(0.87, 0.90, 0.97, 0.75)
        love.graphics.print("← → cambia el acento    TAB cambia el tema", 42, 106)

        for i, swatch in ipairs(swatches) do
            local x, y, w, h = cardRect(i)
            love.graphics.setColor(0.055, 0.075, 0.12, 0.25)
            love.graphics.rectangle("fill", x, y + 7, w, h, 18, 18)
            love.graphics.setColor(swatch[1], swatch[2], swatch[3], 1)
            love.graphics.rectangle("fill", x, y, w, h, 18, 18)
            love.graphics.setColor(1, 1, 1, i == selected and 0.94 or 0.58)
            love.graphics.setLineWidth(i == selected and 3 or 1)
            love.graphics.rectangle("line", x + 1.5, y + 1.5, w - 3, h - 3, 18, 18)
            love.graphics.setLineWidth(1)
            love.graphics.setColor(1, 1, 1, 0.90)
            love.graphics.printf(({ "HOME", "GAMES", "MEDIA", "TOOLS" })[i], x, y + 42, w, "center")
        end
    end)

    local x, y, w, h = cardRect(selected)
    -- The glass shader samples the already rendered scene behind this rounded mask.
    motor.usar("vidrio", { x = 42, y = 322, ancho = 556, alto = 82, opacidad = 0.80, difuminado = 4.0 }, function()
        love.graphics.rectangle("fill", 42, 322, 556, 82, 24, 24)
    end)
    love.graphics.setColor(1, 1, 1, 0.97)
    love.graphics.print("Panel de vidrio esmerilado", 66, 340)
    love.graphics.setColor(0.75, 0.80, 0.90, 1)
    love.graphics.print("Desenfoque del fondo · borde suave · bajo coste", 66, 371)

    -- The highlight mask covers only the selected tile.
    motor.usar("brillo", { x = x, y = y, ancho = w, alto = h }, function()
        love.graphics.rectangle("fill", x, y, w, h, 18, 18)
    end)
    love.graphics.setColor(1, 1, 1, 0.68)
    love.graphics.print(motor.modoLigero() and "Modo ligero" or "640 × 480", 525, 430)
end

function love.keypressed(key)
    motor.actividad()
    if key == "left" then
        selected = math.max(1, selected - 1)
        selectedColor = swatches[selected]
    elseif key == "right" then
        selected = math.min(#swatches, selected + 1)
        selectedColor = swatches[selected]
    elseif key == "tab" then
        motor.tema(motorTheme == "oscuro" and "claro" or "oscuro")
        motorTheme = motorTheme == "oscuro" and "claro" or "oscuro"
    elseif key == "escape" then
        love.event.quit()
    end
end

function love.mousepressed()
    motor.actividad()
end

-- LÖVE's default loop targets the display refresh rate. This small loop lets
-- the motor sleep at 15 FPS after the UI has been idle for eight seconds.
function love.run()
    if love.load then love.load(love.arg.parseGameArguments(arg), arg) end
    if love.timer then love.timer.step() end
    local nextFrame = love.timer and love.timer.getTime() or 0
    return function()
        if love.event then
            love.event.pump()
            for name, a, b, c, d, e, f in love.event.poll() do
                if name == "quit" then
                    if not love.quit or not love.quit() then return a or 0 end
                elseif love.handlers[name] then love.handlers[name](a, b, c, d, e, f) end
            end
        end
        local dt = love.timer and love.timer.step() or 0
        if love.update then love.update(dt) end
        if love.graphics and love.graphics.isActive() then
            love.graphics.origin()
            love.graphics.clear(0.025, 0.03, 0.045, 1)
            love.draw()
            love.graphics.present()
        end
        if love.timer then
            local limit = motor.limiteFPS()
            nextFrame = nextFrame + 1 / limit
            local wait = nextFrame - love.timer.getTime()
            if wait > 0 then love.timer.sleep(wait) else nextFrame = love.timer.getTime() end
        end
    end
end
