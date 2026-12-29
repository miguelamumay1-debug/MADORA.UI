-- Madora visual engine for LÖVE 11.5.
-- Logical resolution: 640x480. All GPU resources are allocated in iniciar().
local motor = {}

local W, H = 640, 480
local normalW, normalH = 160, 120
local slowW, slowH = 80, 60
local bgCanvas, slowCanvas, dotsCanvas, sceneCanvas, maskCanvas
local buttonFont
local shaders, shaderUniforms = {}, {}
local theme = "claro"
local selected = { 0.38, 0.58, 0.98 }
local selectedFrom = { 0.38, 0.58, 0.98 }
local selectedTo = { 0.38, 0.58, 0.98 }
local transition = 1
local clock = 0
local bgAccumulator = 0
local idleSeconds = 0
local isIdle = false
local lowMode = false
local perfElapsed = 0
local perfFrames = 0
local performanceFPS = 60
local initialized = false
local reported = {}

local shaderBackground = [[
extern vec2 resolution;
extern vec3 accent;
extern float clock;
extern float darkMode;
vec4 effect(vec4 color, Image tex, vec2 uv, vec2 sc) {
    vec2 p = sc / resolution;
    vec3 top = darkMode > 0.5 ? vec3(0.055, 0.070, 0.105) : vec3(0.970, 0.980, 1.000);
    vec3 bottom = darkMode > 0.5 ? mix(top, accent, 0.24) : mix(top, accent, 0.12);
    vec3 c = mix(top, bottom, smoothstep(0.0, 1.0, p.y));
    float t = clock * 0.22;
    vec2 a = vec2(0.28 + 0.10 * sin(t), 0.32 + 0.10 * cos(t * 0.83));
    vec2 b = vec2(0.76 + 0.08 * cos(t * 0.71), 0.68 + 0.08 * sin(t * 0.91));
    float blobA = 1.0 - smoothstep(0.03, 0.42, length((p - a) * vec2(0.78, 1.0)));
    float blobB = 1.0 - smoothstep(0.02, 0.34, length((p - b) * vec2(0.82, 1.0)));
    c = mix(c, accent, blobA * (darkMode > 0.5 ? 0.18 : 0.10));
    c = mix(c, vec3(1.0), blobB * (darkMode > 0.5 ? 0.075 : 0.11));
    return vec4(c, 1.0) * color;
}
]]

-- Frosted glass samples the persistent scene behind the mask. The nine taps
-- stay within a tiny radius so this remains inexpensive at 640x480.
local shaderGlass = [[
extern Image backdrop;
extern vec2 resolution;
extern float darkMode;
extern float opacity;
extern float blur;
vec4 effect(vec4 color, Image mask, vec2 uv, vec2 sc) {
    float alpha = Texel(mask, uv).a;
    if (alpha <= 0.001) return vec4(0.0);
    vec2 px = vec2(1.0 / resolution.x, 1.0 / resolution.y) * blur;
    vec3 glass = Texel(backdrop, uv).rgb * 0.20;
    glass += Texel(backdrop, uv + vec2(px.x, 0.0)).rgb * 0.12;
    glass += Texel(backdrop, uv - vec2(px.x, 0.0)).rgb * 0.12;
    glass += Texel(backdrop, uv + vec2(0.0, px.y)).rgb * 0.12;
    glass += Texel(backdrop, uv - vec2(0.0, px.y)).rgb * 0.12;
    glass += Texel(backdrop, uv + px).rgb * 0.08;
    glass += Texel(backdrop, uv - px).rgb * 0.08;
    glass += Texel(backdrop, uv + vec2(px.x, -px.y)).rgb * 0.08;
    glass += Texel(backdrop, uv + vec2(-px.x, px.y)).rgb * 0.08;
    vec3 tint = darkMode > 0.5 ? vec3(0.13, 0.16, 0.23) : vec3(0.94, 0.97, 1.0);
    glass = mix(glass, tint, darkMode > 0.5 ? 0.46 : 0.36);
    float edge = max(0.0, Texel(mask, uv + vec2(px.x * 2.0, 0.0)).a - alpha);
    float topLight = (1.0 - smoothstep(0.0, 0.24, uv.y)) * 0.055;
    glass += vec3(topLight + edge * 0.14);
    return vec4(glass, alpha * opacity) * color;
}
]]

local shaderShine = [[
extern float progress;
extern vec2 resolution;
vec4 effect(vec4 color, Image mask, vec2 uv, vec2 sc) {
    float maskAlpha = Texel(mask, uv).a;
    float diagonal = uv.x + uv.y * 0.55;
    float band = exp(-pow((diagonal - progress) * 18.0, 2.0));
    float alpha = maskAlpha * band * 0.45;
    return vec4(1.0, 1.0, 1.0, alpha) * color;
}
]]

local shaderButton = [[
extern vec2 resolution;
extern vec4 buttonRect;
extern vec3 accent;
extern float active;
vec4 effect(vec4 color, Image mask, vec2 uv, vec2 sc) {
    float alpha = Texel(mask, uv).a;
    if (alpha <= 0.001) return vec4(0.0);
    float y = clamp((sc.y - buttonRect.y) / max(buttonRect.w, 1.0), 0.0, 1.0);
    vec3 top = active > 0.5 ? accent * 1.08 : vec3(0.30, 0.31, 0.34);
    vec3 bottom = active > 0.5 ? accent * 0.50 : vec3(0.075, 0.080, 0.095);
    vec3 face = mix(top, bottom, smoothstep(0.03, 0.97, y));
    float sheen = exp(-pow((y - 0.16) * 5.5, 2.0));
    face += vec3(1.0) * sheen * (active > 0.5 ? 0.12 : 0.10);
    vec2 px = vec2(1.0 / resolution.x, 1.0 / resolution.y);
    float rim = max(abs(Texel(mask, uv + vec2(px.x, 0.0)).a - alpha),
                    abs(Texel(mask, uv + vec2(0.0, px.y)).a - alpha));
    face += vec3(0.72, 0.74, 0.80) * rim * 0.26;
    return vec4(face, alpha) * color;
}
]]

local function logError(name, err)
    if reported[name] then return end
    reported[name] = true
    local line = "[motor] shader '" .. tostring(name) .. "' disabled: " .. tostring(err) .. "\n"
    if love and love.filesystem then
        pcall(love.filesystem.append, "madora-shaders.log", line)
    end
end

local function send(shader, name, value)
    if shader and shaderUniforms[shader] and shaderUniforms[shader][name] then
        local ok, err = pcall(shader.send, shader, name, value)
        if not ok then logError(name, err) end
    end
end

local function color3(value)
    if type(value) ~= "table" then return { selectedTo[1], selectedTo[2], selectedTo[3] } end
    local r, g, b = tonumber(value[1] or value.r) or 0.4,
                    tonumber(value[2] or value.g) or 0.6,
                    tonumber(value[3] or value.b) or 0.9
    if math.max(r, g, b) > 1 then r, g, b = r / 255, g / 255, b / 255 end
    return { math.max(0, math.min(1, r)), math.max(0, math.min(1, g)), math.max(0, math.min(1, b)) }
end

function motor.registrar(nombre, codigo)
    local ok, shader = pcall(love.graphics.newShader, codigo)
    if not ok then
        shaders[nombre] = false
        logError(nombre, shader)
        return false, shader
    end
    shaders[nombre] = shader
    local uniforms = {}
    for _, uniform in ipairs({ "resolution", "accent", "clock", "darkMode", "backdrop", "opacity", "blur", "progress", "buttonRect", "active" }) do
        local has, result = pcall(shader.hasUniform, shader, uniform)
        uniforms[uniform] = has and result or false
    end
    shaderUniforms[shader] = uniforms
    return true
end

function motor.iniciar()
    if initialized then return true end
    local ok, err = pcall(function()
        local settings = { format = "rgba8", readable = true, msaa = 0 }
        bgCanvas = love.graphics.newCanvas(normalW, normalH, settings)
        slowCanvas = love.graphics.newCanvas(slowW, slowH, settings)
        dotsCanvas = love.graphics.newCanvas(W, H, settings)
        sceneCanvas = love.graphics.newCanvas(W, H, settings)
        maskCanvas = love.graphics.newCanvas(W, H, settings)
        buttonFont = love.graphics.newFont(16)
        for _, canvas in ipairs({ bgCanvas, slowCanvas, dotsCanvas, sceneCanvas, maskCanvas }) do
            canvas:setFilter("linear", "linear")
        end
        love.graphics.setCanvas(dotsCanvas)
        love.graphics.clear(0, 0, 0, 0)
        love.graphics.setColor(1, 1, 1, 0.75)
        for y = 10, H, 20 do
            for x = 10, W, 20 do love.graphics.circle("fill", x, y, 2) end
        end
        love.graphics.setColor(1, 1, 1, 1)
        love.graphics.setCanvas()
    end)
    if not ok then logError("canvas", err); return false, err end
    motor.registrar("fondo", shaderBackground)
    motor.registrar("vidrio", shaderGlass)
    motor.registrar("brillo", shaderShine)
    motor.registrar("boton", shaderButton)
    initialized = true
    bgAccumulator = 1 / 15
    return true
end

function motor.tema(nombre)
    theme = nombre == "oscuro" and "oscuro" or "claro"
end

function motor.actividad()
    idleSeconds = 0
    isIdle = false
end

function motor.reposo(value)
    isIdle = value == true
    if not isIdle then idleSeconds = 0 end
end

function motor.limiteFPS()
    return isIdle and 15 or 60
end

function motor.actualizar(dt)
    if not initialized then return end
    dt = math.max(0, math.min(0.1, tonumber(dt) or 0))
    clock = clock + dt
    idleSeconds = idleSeconds + dt
    if idleSeconds > 8 then isIdle = true end
    if not isIdle then
        perfElapsed = perfElapsed + dt
        perfFrames = perfFrames + 1
        if perfElapsed >= 5 then
            performanceFPS = perfFrames / perfElapsed
            lowMode = performanceFPS < 45
            perfElapsed, perfFrames = 0, 0
        end
    end
    transition = math.min(1, transition + dt * 1.8)
    for i = 1, 3 do selected[i] = selectedFrom[i] + (selectedTo[i] - selectedFrom[i]) * (transition * transition * (3 - 2 * transition)) end
    bgAccumulator = bgAccumulator + dt
    local frameStep = lowMode and (1 / 8) or (1 / 15)
    if bgAccumulator >= frameStep then
        bgAccumulator = bgAccumulator % frameStep
        local canvas = lowMode and slowCanvas or bgCanvas
        love.graphics.push("all")
        love.graphics.setCanvas(canvas)
        love.graphics.clear(0, 0, 0, 0)
        local shader = shaders.fondo
        if shader then
            love.graphics.setShader(shader)
            send(shader, "resolution", { canvas:getWidth(), canvas:getHeight() })
            send(shader, "accent", selected)
            send(shader, "clock", clock)
            send(shader, "darkMode", theme == "oscuro" and 1 or 0)
        end
        love.graphics.setColor(1, 1, 1, 1)
        love.graphics.rectangle("fill", 0, 0, canvas:getWidth(), canvas:getHeight())
        love.graphics.setShader()
        love.graphics.setCanvas()
        love.graphics.pop()
    end
end

function motor.fondo(color)
    if not initialized then return end
    local nextColor = color3(color)
    local changed = false
    for i = 1, 3 do if math.abs(nextColor[i] - selectedTo[i]) > 0.002 then changed = true end end
    if changed then
        selectedFrom = { selected[1], selected[2], selected[3] }
        selectedTo = nextColor
        transition = 0
    end
    local canvas = lowMode and slowCanvas or bgCanvas
    local scale = lowMode and 8 or 4
    love.graphics.setColor(1, 1, 1, 1)
    love.graphics.draw(canvas, 0, 0, 0, scale, scale)
    love.graphics.draw(dotsCanvas, 0, 0)
end

function motor.componer(funcionDeEscena)
    if not initialized then if funcionDeEscena then funcionDeEscena() end; return end
    love.graphics.push("all")
    love.graphics.setCanvas(sceneCanvas)
    love.graphics.clear(0, 0, 0, 1)
    if funcionDeEscena then funcionDeEscena() end
    love.graphics.setCanvas()
    love.graphics.setColor(1, 1, 1, 1)
    love.graphics.draw(sceneCanvas, 0, 0)
    love.graphics.pop()
end

function motor.usar(nombre, parametros, funcionDeDibujo)
    if not initialized then if funcionDeDibujo then funcionDeDibujo() end; return end
    parametros = parametros or {}
    local shader = shaders[nombre]
    if not shader then
        if nombre == "brillo" then return end
        if nombre == "vidrio" then
            love.graphics.push("all")
            love.graphics.setColor(theme == "oscuro" and 0.16 or 0.92,
                                   theme == "oscuro" and 0.19 or 0.95,
                                   theme == "oscuro" and 0.27 or 1.0, 0.82)
            if funcionDeDibujo then funcionDeDibujo() end
            love.graphics.pop()
            return
        end
        if funcionDeDibujo then funcionDeDibujo() end
        return
    end
    love.graphics.push("all")
    love.graphics.setCanvas(maskCanvas)
    love.graphics.setScissor()
    if parametros.x and parametros.y and parametros.ancho and parametros.alto then
        love.graphics.setBlendMode("replace", "premultiplied")
        love.graphics.setColor(0, 0, 0, 0)
        love.graphics.rectangle("fill", parametros.x, parametros.y, parametros.ancho, parametros.alto)
        love.graphics.setBlendMode("alpha", "alphamultiply")
    else
        love.graphics.clear(0, 0, 0, 0)
    end
    love.graphics.setColor(1, 1, 1, 1)
    if funcionDeDibujo then funcionDeDibujo() end
    love.graphics.setCanvas()
    love.graphics.setColor(1, 1, 1, 1)
    love.graphics.setShader(shader)
    if nombre == "vidrio" then
        send(shader, "backdrop", sceneCanvas)
        send(shader, "resolution", { W, H })
        send(shader, "darkMode", theme == "oscuro" and 1 or 0)
        send(shader, "opacity", tonumber(parametros.opacidad) or 0.82)
        send(shader, "blur", tonumber(parametros.difuminado) or 2.4)
    elseif nombre == "brillo" then
        send(shader, "progress", (clock % 2.2) / 2.2 * 1.8 - 0.4)
        send(shader, "resolution", { W, H })
    elseif nombre == "boton" then
        send(shader, "resolution", { W, H })
        send(shader, "buttonRect", { parametros.x or 0, parametros.y or 0,
                                    parametros.ancho or W, parametros.alto or H })
        send(shader, "accent", parametros.acento or { 0.62, 0.25, 0.91 })
        send(shader, "active", parametros.activo and 1 or 0)
    else
        for key, value in pairs(parametros) do
            if not shaderUniforms[shader][key] then
                local ok, exists = pcall(shader.hasUniform, shader, key)
                shaderUniforms[shader][key] = ok and exists or false
            end
            send(shader, key, value)
        end
    end
    if parametros.x and parametros.y and parametros.ancho and parametros.alto then
        love.graphics.setScissor(parametros.x, parametros.y, parametros.ancho, parametros.alto)
    end
    love.graphics.draw(maskCanvas, 0, 0)
    love.graphics.setShader()
    love.graphics.pop()
end

-- Render a dark glossy capsule and an optional violet count/status badge.
function motor.boton(x, y, ancho, alto, texto, contador, opciones)
    opciones = opciones or {}
    local font = buttonFont or love.graphics.getFont()
    local radius = math.min(alto * 0.5, tonumber(opciones.radio) or alto * 0.5)
    motor.usar("boton", {
        x = x, y = y, ancho = ancho, alto = alto,
        activo = opciones.activo == true,
        acento = opciones.acento
    }, function()
        love.graphics.rectangle("fill", x, y, ancho, alto, radius, radius)
    end)

    local badge = contador ~= nil and tostring(contador) or nil
    local badgeW = badge and math.min(ancho * 0.42, math.max(42, font:getWidth(badge) + 24)) or 0
    if badge then
        local bh = alto - 12
        local bx, by = x + ancho - badgeW - 6, y + 6
        motor.usar("boton", {
            x = bx, y = by, ancho = badgeW, alto = bh,
            activo = true, acento = opciones.acento
        }, function()
            love.graphics.rectangle("fill", bx, by, badgeW, bh, bh * 0.5, bh * 0.5)
        end)
    end

    love.graphics.push("all")
    love.graphics.setFont(font)
    love.graphics.setColor(1, 1, 1, 0.97)
    local textX = x + 16
    local textW = ancho - (badge and badgeW + 22 or 28)
    local textY = y + (alto - font:getHeight()) * 0.5
    love.graphics.printf(tostring(texto or ""), textX, textY, math.max(1, textW), badge and "left" or "center")
    if badge then
        local bx = x + ancho - badgeW - 6
        love.graphics.printf(badge, bx, textY, badgeW, "center")
    end
    love.graphics.pop()
end

function motor.rendimiento()
    return { fps = performanceFPS, reducido = lowMode, reposo = isIdle }
end

function motor.modoLigero()
    return lowMode
end

return motor
