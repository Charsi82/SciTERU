-- "Пятнадцать"
require "gui"
require "shell"

local item_size = 50
local bg_color = "#67C77A"
local caption = "Пятнадцать"
local wnd = gui.window(caption, gui.style_window.SYSMENU)
wnd:position(250, 250)
wnd:size(30 + item_size * 4, 30 + 25 + item_size * 4)
-- располагаем по центру рабочего стола
gui.desktop():center(wnd)

local callbacks = {}

-- main panel
local panel = wnd:add_panel()
panel:set_background(bg_color)
local posx = 5
local posy = 5

-------- cell ---------
local mt_cell = {
	paint = function(self, tdc)
		if self.id < 16 then
			local x, y = self.lbl:position()
			tdc:draw_text(self.id, x + 17, y + 15)
		end
	end,
	init = function(self)
		self.lbl = panel:add_label(gui.text_align.BASELINE + gui.style_label.SUNKEN)
		self.lbl:position(posx + self.x * item_size, posy + self.y * item_size)
		self.lbl:size(item_size, item_size)
		return self
	end
}
local function cell(n) return setmetatable({x = (n - 1) % 4, y = (n - 1) // 4, id = n}, {__index = mt_cell}) end
-----------------------

local items = {}
for i = 1, 16 do table.insert(items, cell(i):init()) end

panel:on_paint(function(tdc) -- print('paint')
	tdc:set_bkmode(0) -- прозрачный фон текста
	tdc:color_text("#52406A") -- цвет текста
	table.foreach(items, function(t) t:paint(tdc) end)
end)

local function empty_index() return table.findkey(items, function(e) return e.id == 16 end) end

local function swap(i1, i2)
	local a, b = items[i1].id, items[i2].id
	items[i2].id = a
	items[i1].id = b
end

local function reset() for i = 1, 16 do items[i].id = i end end

local function mix()
	reset()
	for i = 1, 100 do
		local idx = math.random(15)
		swap(idx, idx + 1)
	end
end

local function check_win()
	local win = true
	for i = 1, 16 do win = win and items[i].id == i end
	if win then
		local ret = shell.msgbox("Вы выиграли! Перемешать?", caption, 4)
		if ret == 6 then
			mix()
			panel:invalidate()
		end
		wnd:set_fore()
		wnd:to_top()
	end
end

panel:on_key(function(key)
	-- print(key)
	if key == 112 then -- F1
		shell.msgbox("Управление стрелками клавиатуры\nR - восстановить\nM - перемешать", 'Помощь',
		             gui.style_msgbox.BTN_OK + gui.style_msgbox.ICON_ASTERISK)
		wnd:set_fore()
		wnd:to_top()
	end
	if key == 82 then -- r
		reset()
		panel:invalidate()
	end
	if key == 77 then -- m
		mix()
		panel:invalidate()
	end
	-- if key == 73 then -- i
		-- inverse = not inverse
	-- end
	if key == 37 then -- left
		local i16 = empty_index()
		if i16 == 1 or i16 == 5 or i16 == 9 or i16 == 13 then return end
		swap(i16, i16 - 1)
		panel:invalidate()
		check_win()
	end
	if key == 38 then -- up
		local i16 = empty_index()
		if i16 < 5 then return end
		swap(i16, i16 - 4)
		panel:invalidate()
		check_win()
	end
	if key == 39 then -- right
		local i16 = empty_index()
		if i16 == 4 or i16 == 8 or i16 == 12 or i16 == 16 then return end
		swap(i16, i16 + 1)
		panel:invalidate()
		check_win()
	end
	if key == 40 then -- down
		local i16 = empty_index()
		if i16 > 12 then return end
		swap(i16, i16 + 4)
		panel:invalidate()
		check_win()
	end
end)
wnd:show()
wnd:loop()
print('done')
