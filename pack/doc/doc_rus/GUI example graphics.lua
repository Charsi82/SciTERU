-- графопостроитель
require "gui"

local scalex_default = 50
local scaley_default = 50
local scalex = scalex_default
local scaley = scaley_default
local draw_greed = true
local draw_hatch = true
local func_idx = 1
local funcs = {
	{fn = function(x) return math.sin(x*x) end, status = "y = sin(x^2)"},
	{fn = function(x) return 2*x-1 end, status = "y = 2x-1"},
	{fn = function(x) return x^2 end, status = "y = x^2"},
	{fn = function(x) return x^3 end, status = "y = x^3"},
	{fn = function(x) return math.sin(x) end, status = "y = sin(x)"},
	{fn = function(x) return math.cos(x) end, status = "y = cos(x)"},
	{fn = function(x) return math.tan(x) end, status = "y = tan(x)", from = -math.pi/2, to = math.pi/2},
	{fn = function(x) return math.log(x) end, status = "y = ln(x)", from = 0.001, to = 8},
}

local wnd = gui.window("Графопостроитель")
wnd:position(250, 250)
wnd:size(600, 500)

-- располагаем по центру рабочего стола
gui.desktop():center(wnd)

-- toolbar
local btn_size = 24
local toolbar_panel = wnd:add_panel("top", btn_size)
local callbacks = {}

-- spoiler
local sp_min_size = 20
local sp_max_size = 100
local spanel = wnd:add_panel("left", sp_min_size, true)
-- spanel:set_align("right", sp_min_size, true)
local btn = spanel:add_button("+")
btn:size(sp_min_size, sp_min_size)
local expanded = false
local function get_spbtn_tt_text() return expanded and 'Свернуть' or 'Развернуть' end
local spbtn_tt = spanel:add_tooltip(btn:get_ctrl_id(), false):set_text(get_spbtn_tt_text())
local scallbacks = {}

-- main panel
local panel = wnd:add_panel()
-- panel:set_background("#67C77A")
panel:set_background("#67C77A")

scallbacks[btn:get_ctrl_id()] = function(...)
	expanded = not expanded
	btn:set_text(expanded and '-' or '+')
	local w,h = spanel:size()
	local al = spanel:align()
	if al=="left" or al=="right" then
		spanel:size(expanded and sp_max_size or sp_min_size, h)
	else
		spanel:size(w, expanded and sp_max_size or sp_min_size)
	end
	spbtn_tt:set_text(get_spbtn_tt_text())
	wnd:resize(true)
end

spanel:on_command(function(id, state)
	local cb_func = scallbacks[id]
	if cb_func then
		cb_func(state)
		return true
	end
	return false
end)

local function update_status()
	wnd:status_setpart(0, funcs[func_idx].status or '')
end

local buttons = {
	{
		caption = "<-",
		tips= "Сброс масштаба",
		action = function()
			scalex = scalex_default
			scaley = scaley_default
			panel:invalidate()
		end
	},
	{
		caption = "+",
		tips= "Увеличить масштаб",
		action = function()
			scalex = scalex + 5
			scaley = scaley + 5
			panel:invalidate()
		end
	},
	{
		caption = "-",
		tips= "Уменьшить масштаб",
		action = function()
			scalex = scalex - 5
			scaley = scaley - 5
			if scalex<5 then scalex = 5 end
			if scaley<5 then scaley = 5 end
			panel:invalidate()
		end
	},
	{
		caption = "#",
		tips= "Отбражать сетку",
		action = function()
			draw_greed = not draw_greed
			panel:invalidate()
		end
	},
	{
		caption = "'",
		tips= "Отбражать штрихи",
		action = function()
			draw_hatch = not draw_hatch
			panel:invalidate()
		end
	},
	{
		caption = "Fn",
		tips= "Выбор функции",
		action = function()
			func_idx = func_idx + 1
			if func_idx > #funcs then func_idx = 1 end
			update_status()
			panel:invalidate()
		end
	}
}

for i = 1, #buttons do
	local btn = toolbar_panel:add_button(buttons[i].caption or "btn")
	btn:position((i - 1) * btn_size + 1, 0)
	btn:size(btn_size, btn_size)
	-- btn:set_icon([[toolbar\cool.dll]], i - 1)
	toolbar_panel:set_tiptext(btn:get_ctrl_id(), buttons[i].tips or "tips", '', false)
	callbacks[btn:get_ctrl_id()] = function(...)
		-- print('btn_' .. i .. '_clicked', ...)
		buttons[i].action()
	end
end

toolbar_panel:on_command(function(id, state)
	local cb_func = callbacks[id]
	if cb_func then
		cb_func(state)
		return true
	end
	return false
end)

local function draw_greed_impl(tdc, center_x, center_y, hatchX, hatchY)
	local w, h = panel:size()
	tdc:set_pen("#808080", 1)
	for i = -hatchX, hatchX do if i ~= 0 then tdc:draw_line(center_x + i * scalex, center_y - h, center_x + i * scalex, center_y + h) end end
	for i = -hatchY, hatchY do if i ~= 0 then tdc:draw_line(center_x - w, center_y + i * scaley, center_x + w, center_y + i * scaley) end end
end
local function draw_hatch_impl(tdc, center_x, center_y, hatchX, hatchY)
	-- local w, h = panel:size()
	tdc:set_pen("#0F0080", 2)
	for i = -hatchX, hatchX do if i ~= 0 then tdc:draw_line(center_x + i * scalex, center_y - 2, center_x + i * scalex, center_y + 2) end end
	for i = -hatchY, hatchY do if i ~= 0 then tdc:draw_line(center_x - 2, center_y + i * scaley, center_x + 2, center_y + i * scaley) end end
end

local function draw_curve(tdc, center_x, center_y)
	local minx = funcs[func_idx] and funcs[func_idx].from or -8
	local maxx = funcs[func_idx] and funcs[func_idx].to or 8
	local w, h = panel:size()
	local parts = 500
	local t = {}
	local func = funcs[func_idx].fn or function(x) return x end
	for i = 0, parts do
		local x = minx + (maxx - minx) * i / parts
		-- print(x, f(x))
		-- table.insert(t, {x = center_x + x * scalex//1, y = center_y - f(x) * scaley//1})
		table.insert(t, math.ceil(center_x + x * scalex))
		table.insert(t, math.ceil(center_y - func(x) * scaley))
	end
	tdc:polyline(table.unpack(t))
end

panel:on_paint(function(tdc) -- print('paint')
	tdc:set_pen("#0F0080", 1)
	local w, h = panel:size()
	-- X axis
	local pos_y = h // 2
	tdc:move_to(5, pos_y)
	tdc:line_to(w - 5, pos_y)
	tdc:line_to(w - 10, pos_y + 5) -- arrow
	tdc:move_to(w - 5, pos_y)
	tdc:line_to(w - 10, pos_y - 5)

	-- Y axis
	local pos_x = w // 2
	tdc:move_to(pos_x, h - 5)
	tdc:line_to(pos_x, 5)
	tdc:line_to(pos_x + 5, 10) -- arrow
	tdc:move_to(pos_x, 5)
	tdc:line_to(pos_x - 5, 10)

	if draw_greed then draw_greed_impl(tdc, pos_x, pos_y, (w - 15) // (scalex * 2), (h - 15) // (scaley * 2)) end
	if draw_hatch then draw_hatch_impl(tdc, pos_x, pos_y, (w - 15) // (scalex * 2), (h - 15) // (scaley * 2)) end
	-- tdc:reset_pen()
	tdc:set_pen("#002FF2", 1, gui.style_pen.SOLID)
	draw_curve(tdc, pos_x, pos_y)

	-- center point
	tdc:set_pen("#FF0022", 4, gui.style_pen.SOLID)
	tdc:rectangle(pos_x, pos_y, pos_x + 2, pos_y + 2)
	tdc:set_pen("#FF0022", 1, gui.style_pen.SOLID)
	-- tdc:polyline(0, 0, 100,200, 200, 100)
	-- tdc:polybezier(0, 0, 100,100)
end)
-- show and run
wnd:statusbar()
update_status()
wnd:show()
wnd:loop()
print('done')
