-- рисуем фрактал Мандельброта
require "gui"

-- размер изображения
local main_size = 800
-- глубина итераций
local max_iterations = 64
-- масштаб
local zoom_default = 4

local zoom = zoom_default
local c = -0.35

do
	local wnd = gui.window("Mandelbrot")
	local width, height = main_size, main_size
	wnd:position(1920 / 2 - width / 2, 0)
	wnd:size(width, height + 32)
	gui.desktop():center_h(wnd)

	local panel_menu
	local points = {}
	local colors = {}
	local panel = wnd:add_panel()

	local bmp<close> = gui.bitmap(main_size, main_size)
	local colorize_index = 1
	local colorize_functions =
	{
	function(iter) return iter + iter ^ 3 * 42 + iter ^ 6 end,
	function(iter) return iter + iter *3 - 2 * iter * 9 end,
	function(iter) return iter - 3 * iter ^ 4 + 42*iter^3 end,
	function(iter) return iter + 32 * iter ^ 2 - 2 * iter ^ 9 end,
	function(iter) return iter - 32 * iter ^ 2 + 42 * iter ^ 7 end,
	}
	local function get_color(iter)
		if not colors[iter] then
			-- local rgb = iter + 22*iter*9
			-- local rgb = iter + iter^3 * 42 + iter^6
			-- local rgb = math.floor(iter + iter ^ 2+iter ^ 9)
			local rgb = colorize_functions[colorize_index](iter)

			local r = rgb >> 16 & 255
			local g = rgb >> 8 & 255
			local b = rgb & 255

			-- colors[iter] = math.floor(rgb)
			-- if rgb%2==0 then
			colors[iter] = r + (g << 8) + (b << 16) -- ((iter*4 << 16) | (iter*2 << 8) | (iter*iter))
			-- else
			-- colors[iter] = b + (g << 8) + (r << 16)
			-- end
			-- colors[iter] = math.floor(0.299 *r + 0.587 *g + 0.114 *b)  -- ((iter*4 << 16) | (iter*2 << 8) | (iter*iter))
			-- local gray = math.floor((0.299 *r + 0.587 *g + 0.114 *b) % 255 )
			-- local gray = math.floor(((r + g + b) / 3) % 255)
			-- print(r, g, b, gray)
			-- colors[iter] = (gray) * 0x010101
		end
		return colors[iter]
	end

	local function init()
		-- local t = os.clock()
		local row = 1
		while row <= height / 2 do
			local col = 1
			while col <= width do
				local c_re = (col - width / 2.0) * zoom / width + c
				local c_im = (row - height / 2.0) * zoom / width
				if not points[col] then points[col] = {} end
				local x = 0
				local y = 0
				local iteration = 0

				while (x * x + y * y < 4.0) and (iteration < max_iterations) do
					local x_new = x * x - y * y + c_re
					y = 2 * x * y + c_im
					x = x_new
					iteration = iteration + 1
				end

				if iteration < max_iterations then
					points[col][row] = iteration
				else
					points[col][row] = 0 -- "#000000"
				end
				col = col + 1
			end
			row = row + 1
		end
		for posy = 1, height / 2 do
			for posx = 1, width do
				local clr = get_color(points[posx][posy])
				bmp:set_pixel(posx - 1, posy - 1, clr)
				bmp:set_pixel(posx - 1, height - posy, clr)
			end
		end
		-- print('uptime:', (os.clock() - t) * 1000)
	end

	local function wnd_reinit(ci)
		if ci and colorize_index ~= ci then
			colorize_index = ci
			colors = {}
			for i = 1, panel_menu:count() do
				panel_menu:check_item(i - 1, i == colorize_index)
			end
		end
		init()
		panel:invalidate()
	end

	function wnd_quit() wnd:quit() end

	function wnd_reset()
		zoom = zoom_default
		wnd_reinit()
	end

	function wnd_grayscale()
		init()
		bmp:grayscale()
		panel:invalidate()
	end

	function wnd_zoomin()
		zoom = zoom / 1.1
		wnd_reinit()
	end

	function wnd_zoomout()
		zoom = zoom * 1.1
		wnd_reinit()
	end

	function wnd_save_bmp()
		local fn = gui.save_dlg("Сохранить как", "Windows bitmap (bmp)|*.bmp|Все файлы|*.*")
		if bmp:save_as_bmp(fn) then print("файл '" .. fn .. "' сохранён") end
	end

	-- меню окна
	wnd:main_menu{
		"Файл|POPUPBEGIN",
			"Сохранить как BMP...|wnd_save_bmp",
			"Выход|wnd_quit",
		"POPUPEND",
		"Вид|POPUPBEGIN",
			"Восстановить|wnd_reset",
			"Обесцветить|wnd_grayscale", 
			"Zoom +|wnd_zoomin",
			"Zoom -|wnd_zoomout",
		"POPUPEND"
	}

	-- контекстное меню панели
	local tmenu = {}
	for i = 1, #colorize_functions do table.insert(tmenu, string.format("схема %d|wnd_reinit(%d)", i, i)) end
	panel_menu = panel:context_menu(tmenu)
	for i = 1, panel_menu:count() do
		panel_menu:check_item(i - 1, i == colorize_index)
	end
	do
		-- local t = os.clock()
		init()
		-- print('init time:', (os.clock() - t) * 1000)
	end

	panel:on_key(function(key)
		-- print(key)
		if key == 109 then -- '+'
			wnd_zoomout()
		end
		if key == 107 then -- '-'
			wnd_zoomin()
		end
		if key == 82 then -- 'r'
			wnd_reset()
		end
		if key == 83 then -- 's'
			wnd_save_bmp()
		end
		if key == 78 then -- 'n'
			init()
			bmp:grayscale()
			panel:invalidate()
		end
		if key == 37 then -- '<-'
		end
		if key == 39 then -- '->'
		end
	end)

	panel:on_paint(function(tdc)
		tdc:stretch_bitmap(bmp)
	end)
	-- show and run
	wnd:show()
	wnd:loop()

	print('done')
end
