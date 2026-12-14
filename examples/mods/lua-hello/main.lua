-- lua-hello: the smallest script mod (notes/modding.md, "Script mods").
-- init runs once when the mod is applied, frame once a frame, overlay when
-- the overlay is drawn (yfm.draw works only there). Nothing to compile: the
-- same file runs on every platform.
local frames = 0

function init()
    yfm.log("lua-hello: started, Lua %s", _VERSION)
end

function frame()
    frames = frames + 1
    -- Once a second or so (the game runs at 60 frames a second), say so.
    if frames % 600 == 0 then yfm.log("lua-hello: %d frames", frames) end
end

function overlay()
    local w, h, scale = yfm.draw.size()
    local text = "Hello from Lua: " .. frames
    local wide = yfm.draw.text_width(text, scale)
    local x, y = (w - wide) // 2, h // 8
    yfm.draw.fill(x - 8 * scale, y - 12 * scale, wide + 16 * scale, 24 * scale, 0x101014, 200)
    yfm.draw.text(x, y, text, 0xFFD060, scale)
end

-- A save state loaded: the game is another, so what was counted of it is
-- not this one's.
function reset()
    frames = 0
end
