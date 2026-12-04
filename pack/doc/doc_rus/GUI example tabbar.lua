-- "пример панели вкладок"
require "gui"

local item_size = 50
local bg_color = "#67C77A"

local red_color = "#FF0000"
local green_color = "#00FF00"
local blue_color = "#0000FF"

local caption = "Панель вкладок" 
local wnd = gui.window(caption, gui.style_window.OVERLAPPEDWINDOW)
wnd:position(250, 250)
wnd:size(230 + item_size*4, 500 + item_size*4)
-- располагаем по центру рабочего стола
gui.desktop():center(wnd)

------------------------------
local top_panel = wnd:add_panel("top", 80, true)
local tabs = top_panel:add_tabbar("top")

local panel = top_panel:add_panel()
panel:set_background(red_color)
tabs:add_tab(("Red"):rep(1), panel)

local panel = top_panel:add_panel()
panel:set_background(green_color)
tabs:add_tab("Green", panel)

local panel = top_panel:add_panel()
panel:set_background(blue_color)
tabs:add_tab("Blue", panel)

tabs:select_tab(0)
------------------------------

local top_panel = wnd:add_panel("top", 80, true)
local tabs = top_panel:add_tabbar("left")

local panel = top_panel:add_panel()
panel:set_background(red_color)
tabs:add_tab("Panel1", panel)

local panel = top_panel:add_panel()
panel:set_background(green_color)
tabs:add_tab("Panel2", panel)

local panel = top_panel:add_panel()
panel:set_background(blue_color)
tabs:add_tab("Panel3", panel)
tabs:tab_style(gui.style_tabs.BUTTONS, true)
tabs:tab_style(gui.style_tabs.MULTILINE, true)

tabs:select_tab(0)
------------------------------
local top_panel = wnd:add_panel("top", 80, true)
local tabs = top_panel:add_tabbar("right")

local panel = top_panel:add_panel()
panel:set_background(red_color)
tabs:add_tab("Panel1", panel)
local panel = top_panel:add_panel()
panel:set_background(green_color)
tabs:add_tab("Panel2", panel)
local panel = top_panel:add_panel()
panel:set_background(blue_color)
tabs:add_tab("Panel3", panel)

tabs:tab_style(gui.style_tabs.MULTILINE, true)
tabs:tab_style(gui.style_tabs.BOTTOM, true)
tabs:select_tab(0)
------------------------------
local top_panel = wnd:add_panel("top", 80, true)
local tabs = top_panel:add_tabbar("left")

local panel = top_panel:add_panel()
panel:set_background(red_color)
tabs:add_tab("Panel1", panel)
local panel = top_panel:add_panel()
panel:set_background(green_color)
tabs:add_tab("Panel2", panel)
local panel = top_panel:add_panel()
panel:set_background(blue_color)
tabs:add_tab("Panel3", panel)

tabs:tab_style(gui.style_tabs.MULTILINE, true)
tabs:select_tab(0)
------------------------------
local top_panel = wnd:add_panel("top", 80, true)
local tabs = top_panel:add_tabbar("left")

local panel = top_panel:add_panel()
panel:set_background(red_color)
tabs:add_tab("Panel1", panel)
local panel = top_panel:add_panel()
panel:set_background(green_color)
tabs:add_tab("Panel2", panel)
local panel = top_panel:add_panel()
panel:set_background(blue_color)
tabs:add_tab("Panel3", panel)

tabs:tab_style(gui.style_tabs.FIXEDWIDTH, true)
tabs:tab_style(gui.style_tabs.MULTILINE, true)
tabs:tab_style(gui.style_tabs.BUTTONS, true)
tabs:select_tab(0)
------------------------------
local top_panel = wnd:add_panel("top", 80, true)
local tabs = top_panel:add_tabbar("bottom")

local panel = top_panel:add_panel()
panel:set_background(red_color)
tabs:add_tab("Panel1", panel)
local panel = top_panel:add_panel()
panel:set_background(green_color)
tabs:add_tab("Panel2", panel)
local panel = top_panel:add_panel()
panel:set_background(blue_color)
tabs:add_tab("Panel3", panel)

tabs:tab_style(gui.style_tabs.BOTTOM, true)
tabs:select_tab(0)
------------------------------
local top_panel = wnd:add_panel("top", 80, true)
local tabs = top_panel:add_tabbar("bottom")

local panel = top_panel:add_panel()
panel:set_background(red_color)
tabs:add_tab("Panel1", panel)
local panel = top_panel:add_panel()
panel:set_background(green_color)
tabs:add_tab("Panel2", panel)
local panel = top_panel:add_panel()
panel:set_background(blue_color)
tabs:add_tab("Panel3", panel)

tabs:tab_style(gui.style_tabs.FIXEDWIDTH, true)
tabs:tab_style(gui.style_tabs.BOTTOM, true)
tabs:select_tab(0)
------------------------------
local top_panel = wnd:add_panel()
local tabs = top_panel:add_tabbar("bottom")

local panel = top_panel:add_panel()
panel:set_background(red_color)
tabs:add_tab("Panel1", panel)
local panel = top_panel:add_panel()
panel:set_background(green_color)
tabs:add_tab("Panel2", panel)
local panel = top_panel:add_panel()
panel:set_background(blue_color)
tabs:add_tab("Panel3", panel)

tabs:tab_style(gui.style_tabs.BOTTOM, true)
tabs:tab_style(gui.style_tabs.FIXEDWIDTH, true)
tabs:tab_style(gui.style_tabs.BUTTONS, true)
tabs:tab_style(gui.style_tabs.FORCELABELLEFT, true)
-- tabs:tab_style(gui.style_tabs.HOTTRACK, false)
tabs:select_tab(0)

-- tabs:tab_style(gui.style_tabs.FIXEDWIDTH, true)
-- tabs:tab_style(gui.style_tabs.BUTTONS, true)
-- tabs:tab_style(gui.style_tabs.BOTTOM, true)
-- tabs:tab_style(gui.style_tabs.HOTTRACK, true)
-- tabs:tab_style(gui.style_tabs.RIGHT, true)
-- tabs:tab_style(gui.style_tabs.RIGHTJUSTIFY, true)
-- tabs:tab_style(gui.style_tabs.VERTICAL, true)
-- tabs:tab_style(gui.style_tabs.MULTILINE, true)
-- tabs:tab_style(gui.style_tabs.RAGGEDRIGHT, true)
-- tabs:tab_style(gui.style_tabs.OWNERDRAWFIXED, true)

wnd:show()
wnd:loop()
print('done')
