-------------------------
-- Demo Tab for SideBar
-------------------------

local style_base = {
	set = function(self, k, v) self.data[k] = v end,
	get = function(self, k)
		if k then return self.data[k] end
		local ret = {}
		if self.data['font'] then ret[#ret + 1] = 'font:' .. self.data['font'] end
		if self.data['size'] then ret[#ret + 1] = 'size:' .. self.data['size'] end
		if self.data['fore'] then ret[#ret + 1] = 'fore:' .. self.data['fore'] end
		if self.data['back'] then ret[#ret + 1] = 'back:' .. self.data['back'] end
		if self.data['italics'] ~= nil then ret[#ret + 1] = self.data['italics'] and 'italics' or 'notitalics' end
		if self.data['bold'] ~= nil then ret[#ret + 1] = self.data['bold'] and 'bold' or 'notbold' end
		if self.data['eolfilled'] ~= nil then ret[#ret + 1] = self.data['eolfilled'] and 'eolfilled' or 'noteolfilled' end
		if self.data['underlined'] ~= nil then ret[#ret + 1] = self.data['underlined'] and 'underlined' or 'notunderlined' end
		if self.data['changeable'] ~= nil then ret[#ret + 1] = self.data['changeable'] and 'changeable' or 'notchangeable' end
		if self.data['visible'] ~= nil then ret[#ret + 1] = self.data['visible'] and 'visible' or 'notvisible' end
		if self.data['case'] ~= nil then ret[#ret + 1] = 'case:' .. self.data['case'] end
		if self.data['hotspot'] then ret[#ret + 1] = 'hotspot' end
		return table.concat(ret, ',')
	end,
	parse = function(self, src)
		if not self.original then self.original = src end
		self.data = {}
		local value = src:match('font:([^,]+)')
		if value then self.data['font'] = value end
		value = src:match('size:([^,]+)')
		if value then self.data['size'] = value end
		value = src:match('fore:([^,]+)')
		if value then self.data['fore'] = value end
		value = src:match('back:([^,]+)')
		if value then self.data['back'] = value end
		value = src:match('italics')
		if value then self.data['italics'] = true end
		value = src:match('notitalics')
		if value then self.data['italics'] = false end
		value = src:match('bold')
		if value then self.data['bold'] = true end
		value = src:match('notbold')
		if value then self.data['bold'] = false end
		value = src:match('eolfilled')
		if value then self.data['eolfilled'] = true end
		value = src:match('noteolfilled')
		if value then self.data['eolfilled'] = false end
		value = src:match('underlined')
		if value then self.data['underlined'] = true end
		value = src:match('notunderlined')
		if value then self.data['underlined'] = false end
		value = src:match('visible')
		if value then self.data['visible'] = true end
		value = src:match('notvisible')
		if value then self.data['visible'] = false end
		value = src:match('changeable')
		if value then self.data['changeable'] = true end
		value = src:match('notchangeable')
		if value then self.data['changeable'] = false end
		value = src:match('hotspot')
		if value then self.data['hotspot'] = true end
		value = src:match('case:([mulc])')
		if value then self.data['case'] = value end
	end,
	reset = function(self, k)
		if not k then
			if self.original then self:parse(self.original) end
			return
		end
		if self.data[k] then
			self.data[k] = nil
		end
	end
}

local function style_func()
	return setmetatable({data = {}}, {__index = style_base})
end

local function get_lexer_names()
	local function file_lines(filename)
		local text = ''
		local file<close> = io.open(filename)
		if file then text = file:read("a") end
		return text:split("\r?\n")
	end

	local lexer_names = {}
	for _, line in ipairs(file_lines("SciTEGlobal.properties")) do
		local fn = line:match("^import (languages.+)")
		if fn then
			local fname = fn .. ".properties"
			local flines = file_lines(fname)
			for _, line in ipairs(flines) do
				local fext, lexname = line:match("^lexer%.%*%.(.+)=(.+)")
				if lexname then
					lexer_names[fext] = lexname
				end
				local fpatt, lexname = line:match("^lexer%.%$%((file%.patterns%..+)%)=(.+)")
				if lexname then
					-- print('patt:', fpatt)
					local fexts = props[fpatt]:split(';')
					for _, item in ipairs(fexts) do
						lexer_names[item:gsub('%*%.', '')] = lexname
					end
				end
			end
		end
	end
	return lexer_names
end

return function(tabs, panel_width, colorback, colorfore)
	if (tonumber(props['sidebar.demo']) or 0) ~= 1 then return end
	local tab4 = gui.panel(panel_width)
	local label_text
	local label_icon
	local callbacks = {}
	local on_scroll_handler = {}
	-------------------
	do
		local label_props = tab4:add_label(gui.SS.LEFT)
		label_props:position(20, 98)
		
		local cbbox = tab4:add_combobox(gui.CBS.DROPDOWNLIST + gui.CBS.AUTOHSCROLL)
		local ComboBoxLexers_ID = cbbox:get_ctrl_id()
		cbbox:position(65, 67)
		cbbox:size(120, 20)
		local lexers_names = get_lexer_names()
		local lexers = {}
		props['menu.language']:gsub("([^|]*)|([^|]*)|([^|]*)|",
			function(caption,ext,hotkey) lexers[#lexers+1]= lexers_names[ext] or ('none:'..ext) end)
		for i = 1, #lexers do cbbox:cb_append(lexers[i]) end
		local curr_lexer_idx = #lexers-2 --31
		local curr_style_idx = 3
		local curr_style = style_func()
		
		local foreR, foreG, foreB = 0,0,0
		local function UpdateFore()
			local color = string.format("#%02X%02X%02X", foreR, foreG, foreB)
			curr_style:set("fore", color)
		end
		local backR, backG, backB = 255,255,255
		local function UpdateBack()
			local color = string.format("#%02X%02X%02X", backR, backG, backB)
			curr_style:set("back", color)
		end
		
		local function get_target_style()
			return string.format("style.%s.%d", lexers[curr_lexer_idx + 1], curr_style_idx)
		end
		
		local function UpdateProps()
			local target_style = get_target_style()
			props[target_style] = curr_style:get()
			label_props:set_text(target_style..' = '..props[target_style])
			if props['Language']==lexers[curr_lexer_idx + 1] then
				scite.MenuCommand(IDM_LANGUAGE + curr_lexer_idx) --apply style
			end
		end
		
		local chbox4 = tab4:add_checkbox("жирный", true)
		chbox4:position(20, 120)
		callbacks[chbox4:get_ctrl_id()] = function()
		-- 0 - пусто 1 выставлено 2 дефолт
			local state = false
			local check_state = chbox4:check()
			-- print('chbox bold',check_state)
			if check_state==0 then state=false end
			if check_state==1 then state=true end
			curr_style:set("bold", state)
			UpdateProps()
		end
		
		local chbox5 = tab4:add_checkbox("курсив", true)
		local _x,_y = chbox4:position()
		local _w,_h = chbox4:size()
		chbox5:position(_x + _w, _y)
		callbacks[chbox5:get_ctrl_id()] = function()
			local state = false
			local check_state = chbox5:check()
			if check_state==0 then state=false end
			if check_state==1 then state=true end
			curr_style:set("italics", state)
			UpdateProps()
		end
		
		local chbox6 = tab4:add_checkbox("eolfilled", true)
		local _x,_y = chbox5:position()
		local _w,_h = chbox5:size()
		chbox6:position(_x + _w, _y)
		callbacks[chbox6:get_ctrl_id()] = function()
			local state = false
			local check_state = chbox6:check()
			if check_state==0 then state=false end
			if check_state==1 then state=true end
			curr_style:set("eolfilled", state)
			UpdateProps()
		end
		
		local editbox = tab4:add_editbox("0", gui.ECS.CENTER + gui.ECS.NOHIDESEL)
		editbox:position(230, 68)
		editbox:size(40, 20)
		

		local trbar_FR,trbar_FG,trbar_FB
		local trbar_BR,trbar_BG,trbar_BB
		local function ReadStyle()
			local target_style = get_target_style()
			local style = props[target_style]
			curr_style:parse(style)
			label_props:set_text(target_style..' = '..style)
			
			local bold = curr_style:get("bold")
			if bold==true then chbox4:check(1)
			elseif bold==false then chbox4:check(0)
			else chbox4:check(2) end
			
			local bold = curr_style:get("italics")
			if bold==true then chbox5:check(1)
			elseif bold==false then chbox5:check(0)
			else chbox5:check(2) end
			
			local bold = curr_style:get("eolfilled")
			if bold==true then chbox6:check(1)
			elseif bold==false then chbox6:check(0)
			else chbox6:check(2) end
			
			foreR, foreG, foreB = 0, 0, 0
			local color = curr_style:get("fore")
			if color then
				local _r,_g,_b = color:match("#(%x%x)(%x%x)(%x%x)")
				if _b then
					foreR, foreG, foreB = tonumber(_r, 16) or 0, tonumber(_g, 16) or 0, tonumber(_b, 16) or 0
				end
			end
			trbar_FR:set_pos(foreR)
			trbar_FG:set_pos(foreG)
			trbar_FB:set_pos(foreB)
			
			backR, backG, backB = 255, 255, 255
			local color = curr_style:get("back")
			if color then
				local _r,_g,_b = color:match("#(%x%x)(%x%x)(%x%x)")
				if _b then
					backR, backG, backB = tonumber(_r, 16) or 255, tonumber(_g, 16) or 255, tonumber(_b, 16) or 255
				end
			end
			trbar_BR:set_pos(backR)
			trbar_BG:set_pos(backG)
			trbar_BB:set_pos(backB)
		end
		local updown = tab4:add_updown(editbox, gui.UDS.ALIGNRIGHT + gui.UDS.AUTOBUDDY) -- buddy, style
		updown:set_range(0, 100)
		updown:set_current(curr_style_idx)
		updown:on_updown(function(pos, delta) 
			curr_style_idx = pos
			ReadStyle()
		end)
		
		callbacks[ComboBoxLexers_ID] = function(state)
			if state == 1 then
				curr_lexer_idx = cbbox:cb_getcursel()
				ReadStyle()
			end
		end
		
		local label_style = tab4:add_label(0, "Стиль:")
		label_style:position(195, 70)
		
		local label_style = tab4:add_label(0, "Лексер:")
		label_style:position(20, 70)
		
		tab4:add_label(0, "R:"):position(20, 150)
		tab4:add_label(0, "G:"):position(20, 170)
		tab4:add_label(0, "B:"):position(20, 190)
		tab4:add_label(0, "R:"):position(20, 250)
		tab4:add_label(0, "G:"):position(20, 270)
		tab4:add_label(0, "B:"):position(20, 290)
		
		-- fore color trackbars
		local trackbar_style = gui.TBS.ENABLESELRANGE + gui.TBS.REVERSED
		trbar_FR = tab4:add_trackbar(trackbar_style) -- style
		trbar_FR:position(30, 150)
		trbar_FR:size(240, 16)
		trbar_FR:range(0, 255)
		trbar_FR:set_pos(foreR)
		on_scroll_handler[trbar_FR:get_ctrl_id()] = function(pos) foreR = pos UpdateFore() UpdateProps() end
		
		trbar_FG = tab4:add_trackbar(trackbar_style) -- style
		trbar_FG:position(30, 170)
		trbar_FG:size(240, 16)
		trbar_FG:range(0, 255)
		trbar_FG:set_pos(foreG)
		on_scroll_handler[trbar_FG:get_ctrl_id()] = function(pos) foreG = pos UpdateFore() UpdateProps() end
		
		trbar_FB = tab4:add_trackbar(trackbar_style) -- style
		trbar_FB:position(30, 190)
		trbar_FB:size(240, 16)
		trbar_FB:range(0, 255)
		trbar_FB:set_pos(foreB)
		on_scroll_handler[trbar_FB:get_ctrl_id()] = function(pos) foreB = pos UpdateFore() UpdateProps() end
		
		-- back color trackbars
		trbar_BR = tab4:add_trackbar(trackbar_style) -- style
		trbar_BR:position(30, 250)
		trbar_BR:size(240, 16)
		trbar_BR:range(0, 255)
		trbar_BR:set_pos(backR)
		on_scroll_handler[trbar_BR:get_ctrl_id()] = function(pos) backR = pos UpdateBack() UpdateProps() end
		
		trbar_BG = tab4:add_trackbar(trackbar_style) -- style
		trbar_BG:position(30, 270)
		trbar_BG:size(240, 16)
		trbar_BG:range(0, 255)
		trbar_BG:set_pos(backG)
		on_scroll_handler[trbar_BG:get_ctrl_id()] = function(pos) backG = pos UpdateBack() UpdateProps() end
		
		trbar_BB = tab4:add_trackbar(trackbar_style) -- style
		trbar_BB:position(30, 290)
		trbar_BB:size(240, 16)
		trbar_BB:range(0, 255)
		trbar_BB:set_pos(backB)
		on_scroll_handler[trbar_BB:get_ctrl_id()] = function(pos) backB = pos UpdateBack() UpdateProps() end
		
		cbbox:cb_setcursel(curr_lexer_idx)
		ReadStyle()
		
		local btn_save = tab4:add_button("print")
		btn_save:position(20, 215)
		btn_save:size(50, 20)
		callbacks[btn_save:get_ctrl_id()] = function()
			local target_style = get_target_style()
			local style = props[target_style]
			print(target_style.."="..style)
		end
		local btn_reset = tab4:add_button("reset")
		btn_reset:position(80, 215)
		btn_reset:size(50, 20)
		callbacks[btn_reset:get_ctrl_id()] = function()
			curr_style:reset()
			UpdateProps()
			ReadStyle()
		end
	end
	-------------------
	local tree_style = gui.TVS.HASBUTTONS + gui.TVS.HASLINES + gui.TVS.LINESATROOT + gui.TVS.EDITLABELS
	local tree = tab4:add_tree(tree_style)
	do
		if colorback then tree:tree_set_colour(colorfore, colorback) end
		-- tab4:add(tree, "none")
		tree:position(550, 5)
		tree:size(170, 378)
		-- local itm1 = tree:add_item("item1", nil, 1) -- ("caption" [, parent_item = root][, icon_idx=-1][, sel_icon_idx=-1][, data=nil])
		--[[tree:add_item("item2", itm1, 1)
tree:add_item("item3")
local itm4 = tree:add_item("item4")
local itm5 = tree:add_item("item5", itm4,-1)
local itm6 = tree:add_item("item6", itm5,0)
local itm7 = tree:add_item("item7", itm6,0)]]
		-- local imgcnt = tree:set_iconlib([[toolbar\cool.dll]]) --path [, small_size = true] return count of loaded icons
		-- local imgcnt = tree:set_iconlib([[%windir%\system32\shell32.dll]], false ) 
		-- local imgcnt = tree:set_iconlib([[%SystemRoot%\system32\shell32.dll]])
		--[[tree:add_item("qwerty", nil, 1)
tree:add_item("qwerty2", nil, 1)
tree:add_item("qwerty3", nil, 1)]]
		tree:on_tip(function(item) return 'tip for '..tree:tree_get_item_text(item) end)
		local imgcnt = tree:set_iconlib([[toolbar\cool.dll]]) -- path [, small_size = true] return count of loaded icons
		-- local imgcnt = tree:set_iconlib([[%windir%\system32\shell32.dll]] )
		local lib1_itm = tree:add_item("cool icons", nil, 16)
		for icon_idx = 0, imgcnt - 1 do tree:add_item("item_" .. icon_idx, lib1_itm, icon_idx, icon_idx, icon_idx) end
		tree:tree_set_insert_mode('first')
		local lib2_itm = tree:add_item("sorted", lib1_itm, 16)
		tree:tree_set_insert_mode('sort')
		for icon_idx = 0, 10 do tree:add_item("item_" .. icon_idx, lib2_itm, icon_idx, icon_idx, icon_idx) end
		tree:tree_set_insert_mode(lib2_itm)
		local lib3_itm = tree:add_item("reversed", lib1_itm, 16)
		tree:tree_set_insert_mode('first')
		for icon_idx = 0, 10 do tree:add_item("item_" .. icon_idx, lib3_itm, icon_idx, icon_idx, icon_idx) end
		-- tree:set_selected_item(itm5)
		-- print("test:",tree:tree_item_get_text(itm5))
		tree:on_select(function(sel_item) label_text:set_text('select tree:' .. tree:tree_get_item_text(sel_item)) end)

		tree:on_double_click(function(sel_item)
			local data = tree:tree_get_item_data(sel_item)
			label_text:set_text('db click tree:' .. tostring(data))
			label_icon:set_icon([[toolbar\cool.dll]], data)
		end)
		--tab4:set_tiptext(tree:get_ctrl_id(), 'tips tree')
		-- tree:tree_set_editable(true)
		function tree_test_menu() label_text:set_text('menu for tree ' .. (tree:get_ctrl_id() or '[none]') .. ' clicked') end -- ok

		tree:context_menu{"test|tree_test_menu"} -- ok
	end
	-------------------
	-- listbox
	-- local listbox1 = nil
	local listbox = tab4:add_listbox(false) -- isSorted
	local ListBoxID = listbox:get_ctrl_id()
	do
		listbox:position(730, 5)
		listbox:size(75, 145)
		for i = 1, 15 do listbox:append("line" .. i, i * i) end
		callbacks[ListBoxID] = function(state)
			-- 1 - clicked 2 - db clicked 4 - focused 5 - unfocused
			if state == 1 then
				label_text:set_text("list clicked:" .. listbox:get_line_data(listbox:select()))
			end
			if state == 2 then
				-- print("db clicked list:",listbox:get_line_text(listbox:select()))
				label_text:set_text("list db clicked:" .. listbox:get_line_text(listbox:select()))
			end
		end
		-- listbox:insert(idx, "caption"[,data]) -- ok
		-- listbox:select(10) -- ok
		listbox:remove(2) -- ok
		-- print("lb1:",listbox:count())
		-- listbox:clear() --ok
		-- print("lb2:",listbox:count()) -- ok
		-- print("select=",listbox:select()) --ok
		-- print("line_0_text=",listbox:get_line_text(4))
		-- print("line_0_data=",listbox:get_line_data(4))
		function list_test_menu() label_text:set_text('menu for list clicked') end
		listbox:context_menu{"test|list_test_menu"}
	end
	-------------------
	local trbar1
	local btn = tab4:add_button("btn1")
	local Button1_ID = btn:get_ctrl_id()
	btn:position(290, 260)
	btn:size(40, 30)
	callbacks[Button1_ID] = function()
		label_text:set_text('btn_1_clicked')
		trbar1:selection(30, 60)
	end

	local btn2 = tab4:add_button("btn2")
	local Button2_ID = btn2:get_ctrl_id()
	-- tab4:add(btn2, "none")
	btn2:position(290 + 10 + btn:size(), 260)
	btn2:size(40, 30)
	tab4:set_tiptext(Button2_ID, "кнопка с текстом")
	callbacks[Button2_ID] = function()
		label_text:set_text('btn_2_clicked')
		trbar1:sel_clear()
	end

	local btn9 = tab4:add_button("btn9")
	local Button9_ID = btn9:get_ctrl_id()
	-- tab4:add(btn9, "none")
	btn9:position(btn2:position() + 10 + btn2:size(), 260)
	btn9:size(40, 30)
	btn9:set_icon([[toolbar\cool.dll]], 59)
	tab4:set_tiptext(Button9_ID, "кнопка с иконкой", '', true, true)

	local chbox = tab4:add_checkbox("checkbox ", false) -- caption, id, treestate
	local Checkbox1_ID = chbox:get_ctrl_id()

	chbox:position(btn9:position() + 10 + btn9:size(), 258)
	callbacks[Checkbox1_ID] = function() label_text:set_text('checkbox state:' .. (chbox:check())) end
	chbox:check(1)

	local chbox3 = tab4:add_checkbox("threestate", true) -- caption, id, treestate
	local Checkbox3_ID = chbox3:get_ctrl_id()
	chbox3:position(chbox:position(), 278)
	callbacks[Checkbox3_ID] = function() label_text:set_text('check3box:' .. chbox3:check()) end
	tab4:set_tiptext(Checkbox3_ID, "checkbox 3-state")

	callbacks[Button9_ID] = function()
		local sel_item = tree:tree_get_item_selected()
		if sel_item then tree:tree_remove_item(sel_item) end
	end
	
	------ radio buttons ------
	
	local rbtn = tab4:add_radiobutton("radio_11") -- caption, stop
	local RadioBtn1_ID = rbtn:get_ctrl_id()
	rbtn:position(550, 390)
	rbtn:check(1)
	callbacks[RadioBtn1_ID] = function() label_text:set_text('radio_11_clicked') end

	local rbtn2 = tab4:add_radiobutton("radio_12", true) -- caption, stop
	local RadioBtn2_ID = rbtn2:get_ctrl_id()
	rbtn2:position(550 + 5 + rbtn:size(), 390)
	callbacks[RadioBtn2_ID] = function() label_text:set_text('radio_12_clicked') end
	
	local rbtn = tab4:add_radiobutton("radio_21") -- caption, stop
	local RadioBtn3_ID = rbtn:get_ctrl_id()
	rbtn:position(550, 410)
	callbacks[RadioBtn3_ID] = function() label_text:set_text('radio_21_clicked') end

	local rbtn2 = tab4:add_radiobutton("radio_22", true) -- caption, stop
	local RadioBtn4_ID = rbtn2:get_ctrl_id()
	rbtn2:check(1)
	rbtn2:position(550 + 5 + rbtn:size(), 410)
	callbacks[RadioBtn4_ID] = function() label_text:set_text('radio_22_clicked') end

-- LABEL --
--[[
-- text alignment
left   0
center 1
right  2

-- markers
#define SS_BLACKRECT        0x00000004
#define SS_GRAYRECT         0x00000005
#define SS_WHITERECT        0x00000006

-- icon, bitmap
#define SS_ICON             0x00000003L
#define SS_BITMAP           0x0000000EL

-- borders
#define SS_BLACKFRAME       0x00000007
#define SS_GRAYFRAME        0x00000008
#define SS_WHITEFRAME       0x00000009
#define SS_ETCHEDFRAME      0x00000012

-- text with border
#define SS_SUNKEN           0x00001000 
]]

	------- label icon -------
	label_icon = tab4:add_label(gui.SS.ICON)
	label_icon:position(290, 155)
	label_icon:set_icon([[toolbar\cool.dll]], 25)
	--------------------------
	label_text = tab4:add_label(gui.TA.UPDATECP + gui.SS.SUNKEN, "StaticText")
	label_text:position(290 + 5 + label_icon:size(), 155)
	
	------- TrackBar -------
	--[[ trackbar style option
#define TBS_AUTOTICKS           0x0001
#define TBS_VERT                0x0002
#define TBS_HORZ                0x0000
#define TBS_TOP                 0x0004
#define TBS_BOTTOM              0x0000
#define TBS_LEFT                0x0004
#define TBS_RIGHT               0x0000
#define TBS_BOTH                0x0008
#define TBS_NOTICKS             0x0010
#define TBS_ENABLESELRANGE      0x0020
#define TBS_FIXEDLENGTH         0x0040
#define TBS_NOTHUMB             0x0080
#define TBS_TOOLTIPS            0x0100
#define TBS_REVERSED            0x0200
#define TBS_DOWNISLEFT          0x0400
]]
	trbar1 = tab4:add_trackbar(gui.TBS.ENABLESELRANGE + gui.TBS.REVERSED) -- style
	trbar1:position(290, 230)
	trbar1:size(250, 20)
	-- trbar1:size(20, 250) -- vert
	-- trbar1:range(20,80)
	--[[
-- style TBS_ENABLESELRANGE required
local selmin, selmax = trbar1:selection() -- get selmin, selmax
trbar1:selection(20,80) -- set selection
trbar1:sel_clear() -- clear selection
]]
	local prog
	on_scroll_handler[trbar1:get_ctrl_id()] = function(pos)
		label_text:set_text("scroll to: " .. pos)
		prog:set_progress_pos(pos)
	end

	--[[
#define CBS_SIMPLE            0x0001L
#define CBS_DROPDOWN          0x0002L
#define CBS_DROPDOWNLIST      0x0003L
#define CBS_OWNERDRAWFIXED    0x0010L
#define CBS_OWNERDRAWVARIABLE 0x0020L
#define CBS_AUTOHSCROLL       0x0040L
#define CBS_OEMCONVERT        0x0080L
#define CBS_SORT              0x0100L
#define CBS_HASSTRINGS        0x0200L
#define CBS_NOINTEGRALHEIGHT  0x0400L
#define CBS_DISABLENOSCROLL   0x0800L
#define CBS_UPPERCASE         0x2000L
#define CBS_LOWERCASE         0x4000L
]]
	-----------------------------------
	local cbbox = tab4:add_combobox(gui.CBS.SIMPLE + gui.CBS.AUTOHSCROLL)
	cbbox:position(290, 5)
	cbbox:size(250, 85)
	for i = 1, 10 do cbbox:cb_append("text1_" .. i) end
	cbbox:cb_setcursel(1)
	-----------------------------------
	local cbbox = tab4:add_combobox(gui.CBS.DROPDOWN + gui.CBS.AUTOHSCROLL)
	cbbox:position(290, 90)
	cbbox:size(250, 20)
	for i = 1, 10 do cbbox:cb_append("text2_" .. i) end
	cbbox:cb_setcursel(2)
	------------------------------------
	local cbbox = tab4:add_combobox(gui.CBS.DROPDOWNLIST + gui.CBS.AUTOHSCROLL)
	local ComboBox_ID = cbbox:get_ctrl_id()
	cbbox:position(290, 120)
	cbbox:size(250, 20)
	for i = 1, 10 do cbbox:cb_append("text3_" .. i) end

	-- cbbox:cb_items_h(15) -- ok
	cbbox:cb_setcursel(1) -- ok
	-- print(cbbox:cb_getcursel(), cbbox:get_text())
	cbbox:cb_setcursel(-1) -- clear selection
	-- cbbox:cb_clear()
	cbbox:cb_setcursel(3)
	callbacks[ComboBox_ID] = function()
		if state == 1 then
			-- 			print(cbbox:get_text(), state)
			label_text:set_text("cbox_text:" .. cbbox:get_text())
		end
	end

	local btn3 = tab4:add_button("Tree 'Explorer'")
	local Button3_ID = btn3:get_ctrl_id()
	btn3:position(290, 200)
	btn3:size(80, 20)
	tab4:set_tiptext(Button3_ID, "Задает тему для дерева")

	local tree_explorer = false
	callbacks[Button3_ID] = function()
		tree_explorer = not tree_explorer
		tree:set_theme(tree_explorer)
		btn3:set_text(tree_explorer and "Tree 'Normal'" or "Tree 'Explorer'")
	end

	local btn4 = tab4:add_button("Tree Edit ON")
	local Button4_ID = btn4:get_ctrl_id()
	btn4:position(btn3:position() + 5 + btn3:size(), 200)
	btn4:size(80, 20)
	tab4:set_tiptext(Button4_ID, "Вкл\\откл. редактирование дерева")

	local tree_editable = false
	callbacks[Button4_ID] = function()
		tree_editable = not tree_editable
		tree:tree_set_editable(tree_editable)
		btn4:set_text(tree_editable and "Tree Edit OFF" or "Tree Edit ON")
	end

	--[[
#define ES_LEFT             0x0000L
#define ES_CENTER           0x0001L
#define ES_RIGHT            0x0002L
#define ES_MULTILINE        0x0004L
#define ES_UPPERCASE        0x0008L
#define ES_LOWERCASE        0x0010L
#define ES_PASSWORD         0x0020L
#define ES_AUTOVSCROLL      0x0040L
#define ES_AUTOHSCROLL      0x0080L
#define ES_NOHIDESEL        0x0100L
#define ES_OEMCONVERT       0x0400L
#define ES_READONLY         0x0800L
#define ES_WANTRETURN       0x1000L
#define ES_NUMBER           0x2000L
]]
	local editbox = tab4:add_editbox("7", gui.ECS.CENTER + gui.ECS.NOHIDESEL) -- caption, style
	editbox:position(480, 155)
	editbox:size(60, 20)

	-------------- progress bar ---------------
	prog = tab4:add_progress() -- args: vertical=false, hasborder=false, smooth=false, smoothrevers=false
	prog:position(290, 182)
	prog:size(250, 10)
	prog:set_progress_pos(40)
	-- prog:progress_set_barcolor( "#FF0000" ) -- don't work
	-- prog:progress_set_bkcolor( "#00FF00" )-- don't work

	-- btn for test 'go' method
	local btn5 = tab4:add_button("Progress GO")
	local Button5_ID = btn5:get_ctrl_id()
	btn5:position(btn4:position() + 5 + btn4:size(), 200)
	btn5:size(70, 20)
	callbacks[Button5_ID] = function() prog:progress_go() end

	------------- меню панели ----------------
	local tab4_menu = tab4:context_menu{
	"Скрыть панель|" .. (IDM_TOOLS + tonumber(props['CN_SIDEBAR'])), -- run IDM_TOOLS+140
	'',
	"enabled|print('enabled')",
	"disabled|print('enabled')",
	"checked|print('checked')",
	"with icon|print('checked')",
	'',
	"submenu|POPUPBEGIN",
	"radio item1|check_menu_radio(0)",
	"radio item2|check_menu_radio(1)",
	"@test.value|POPUPEND",
	}
	tab4_menu:enable_item(3, false)
	tab4_menu:check_item(4, true)
	tab4_menu:set_icon(5, props['ICO_FULLSCREEN']) -- from cool.dll
	
	local sm = tab4_menu:get_submenu(7)
	function check_menu_radio(pos)
		props['test.value'] = pos
		sm:set_radio(pos)
		label_text:set_text('submenu radio '..pos..' clicked')
	end

	----- iconed_list -------
	local iconed_list = tab4:add_list(false, false, false) -- singlesel, multiline, large_icons
	iconed_list:set_iconlib()
	iconed_list:position(290, 300)
	iconed_list:size(250, 85)
	for i = 1, 10 do iconed_list:add_item("iconed_list_item" .. i, nil, i * 2) end

	--------- updown ---------
	--[[
#define UDS_WRAP                0x0001
#define UDS_ALIGNRIGHT          0x0004
#define UDS_ALIGNLEFT           0x0008
#define UDS_AUTOBUDDY           0x0010
#define UDS_ARROWKEYS           0x0020
#define UDS_HORZ                0x0040
#define UDS_NOTHOUSANDS         0x0080
#define UDS_HOTTRACK            0x0100
]]

	local updown = tab4:add_updown(editbox, 0) -- buddy, style
	updown:set_range(-10, 10)
	updown:set_current(7)
	updown:on_updown( function(pos, delta) label_text:set_text("updown value:" .. pos) end )
	-------- groupbox ---------
	local grbox = tab4:add_groupbox('Дата и время')
	grbox:position(20, 10)
	grbox:size(150, 50)

	-------- label with timer --------

	label_timer = tab4:add_label(gui.TA.UPDATECP + gui.SS.SUNKEN, os.date("%x %H:%M:%S"))
	-- grbox:center_h(label_timer)
	label_timer:position(26, 31)
	-- print(label_timer:size())
	tab4:on_timer(function() if label_timer then label_timer:set_text(os.date("%x %H:%M:%S")) end end)

	-------- positioner ---------

	local btn3 = tab4:add_button("-><-")
	local Button6_ID = btn3:get_ctrl_id()
	btn3:position(20, 395)
	btn3:size(45, 25)

	local move_modes = {"off", "on"}
	local move_mode = 0
	local tr_state = 0
	callbacks[Button6_ID] = function()
		move_mode = (move_mode + 1) % (#move_modes)
		label_text:set_text('mode:' .. move_modes[move_mode + 1])
	end

	-- ctrl to need move
	moved_ctrl = listbox

	label_text:set_text("mode[" .. move_modes[move_mode + 1] .. "]")
	local step = 1
	AddEventHandler("OnKey", function(key, shift, ctrl, alt, char)
		if tab4:bounds() then
			if not moved_ctrl then
				print('no ctrl to move')
				return true
			end
			-- if key == 32 then move_mode = (move_mode+1)%(#move_modes) print('mode:',move_modes[move_mode]) end
			if move_mode == 0 then return false end
			-- print('tab4 onkey', key)
			if move_mode == 1 and key > 36 and key < 41 then
				local _, _, _, w, h = moved_ctrl:bounds()
				local x, y = moved_ctrl:position()
				if ctrl then -- position
					if key == 38 then y = y - step end
					if key == 40 then y = y + step end
					if y < 0 then y = 0 end
					if key == 37 then x = x - step end
					if key == 39 then x = x + step end
					if x < 0 then x = 0 end
				elseif alt then -- size
					if key == 38 then h = h - step end
					if key == 40 then h = h + step end
					if h < 5 then h = 5 end
					if key == 37 then w = w - step end
					if key == 39 then w = w + step end
				elseif shift then -- step
					if key == 38 then step = step - 5 end
					if key == 40 then step = step + 5 end
					if key == 37 then step = step - 1 end
					if key == 39 then step = step + 1 end
					if step < 1 then step = 1 end
					if step > 100 then step = 100 end
				end
				moved_ctrl:position(x, y)
				moved_ctrl:size(w, h)
				label_text:set_text(string.format("[ %d : %d ] [ %d : %d ][step = %d]", x, y, w, h, step))
			end
			return true -- true - break event
		end
	end)

	tab4:on_command(function(id, state)
		local cb_func = callbacks[id]
		if cb_func then
			cb_func(state)
			return true
		end
		return false
	end)
	---------------------------------  
	local btn99 = tab4:add_button("Test tips")
	local Button99_ID = btn99:get_ctrl_id()
	btn99:position(20, 425)
	btn99:size(100, 25)
	-- tab4:set_tiptext(Button99_ID , 'tips', "caption", false, true, 2)
	local function gen_color()
		local r, g, b = math.random(256) - 1, math.random(256) - 1, math.random(256) - 1
		return string.format("#%02X%02X%02X", r, g, b), string.format("#%02X%02X%02X", (128 + r) % 256 + 1, (128 + g) % 256 + 1, (128 + b) % 256 + 1)
	end
	local tt = tab4:add_tooltip(Button99_ID, true):set_text('text tips 1111')
	callbacks[Button99_ID] = function()
		local ct, cb = gen_color()
		local txt = ("text tips '%s' '%s'"):format(ct, cb)
		tt:set_color(gen_color()) -- text color, back color
		local icon = math.random(7) - 1
		tt:set_text(txt):set_caption('caption' .. icon, icon)
		-- print('set tips: ', txt)
	end

	local btn999 = tab4:add_button("Restart")
	local Button999_ID = btn999:get_ctrl_id()
	btn999:position(20, 455)
	btn999:size(100, 25)
	callbacks[Button999_ID] = function()
		scite.MenuCommand(IDM_SAVE)
		scite.ReloadStartupScript()
	end

	------------- link ------------
	local link = tab4:add_link("Go to <a href=\"https://3dnews.ru/\">www.3dnews.ru</a>")
	link:position(175, 10)
	link:size(150, 20)
	local link = tab4:add_link("Go to <a href=\"file://D:\\\">disk D:\\</a>")
	link:position(175, 30)
	link:size(150, 20)
	
	--------- play sound ----------
	local btn7 = tab4:add_button("PlaySound")
	local Button7_ID = btn7:get_ctrl_id()
	btn7:position(205, 395)
	btn7:size(75, 25)
	callbacks[Button7_ID] = function()
		local fn = shell.play_sound
		if type(fn)=='function' then
			fn("c:\\windows\\media\\ring03.wav")
		else
			print('функция shell.play_sound не найдена')
		end
	end
	
	---------------------------------
	tab4:on_paint(function(a)
--[[
#define PS_SOLID            0
#define PS_DASH             1       /* -------  */
#define PS_DOT              2       /* .......  */
#define PS_DASHDOT          3       /* _._._._  */
#define PS_DASHDOTDOT       4       /* _.._.._  */
#define PS_NULL             5
#define PS_INSIDEFRAME      6
#define PS_USERSTYLE        7
#define PS_ALTERNATE        8
#define PS_STYLE_MASK       0x0000000F
]]
		a:solid_brush("#6AFF55")
		a:set_pen("#FF0022", 1, 2) -- color, opt_width[0], opt_style[PS_SOLID]
		a:rectangle(20, 490, 120, 515)

		-- draw lines
		-- a:xor_pen(true)
		a:set_pen("#008000", 0)
		a:move_to(125, 492)
		a:line_to(240, 492)
		-- a:xor_pen(false)

		a:set_pen("#008000", 0, 1) -- DASH
		a:draw_line(125, 497, 240, 497) -- same as  a:move_to(125,497) a:line_to(240,497)

		a:set_pen("#008000", 0, 2) -- DOT
		a:draw_line(125, 502, 240, 502)

		a:set_pen("#008000", 0, 3) -- PS_DASHDOT
		a:draw_line(125, 507, 240, 507)

		a:set_pen("#008000", 0, 4) -- PS_DASHDOTDOT
		a:draw_line(125, 512, 240, 512)

		--[[
        #define WHITE_BRUSH         0
#define LTGRAY_BRUSH        1
#define GRAY_BRUSH          2
#define DKGRAY_BRUSH        3
#define BLACK_BRUSH         4
#define NULL_BRUSH          5
#define HOLLOW_BRUSH        NULL_BRUSH
#define WHITE_PEN           6
#define BLACK_PEN           7
#define NULL_PEN            8
#define OEM_FIXED_FONT      10
#define ANSI_FIXED_FONT     11
#define ANSI_VAR_FONT       12
#define SYSTEM_FONT         13
#define DEVICE_DEFAULT_FONT 14
#define DEFAULT_PALETTE     15
#define SYSTEM_FIXED_FONT   16
]]
		local function points(pos_y)
		-- x0, y0, x1, y1, ...
		return 120, pos_y+410, 185, pos_y+480, 230, pos_y+430, 280, pos_y+450
		end
		a:select_stock(7)
		a:polyline(points(0))

		a:reset_pen()
		a:polybezier(points(0))

		--[[
#define TA_LEFT                      0
#define TA_RIGHT                     2
#define TA_CENTER                    6

#define TA_TOP                       0
#define TA_BOTTOM                    8
#define TA_BASELINE                  24
]]
		-- a:text_align(0)
		a:color_back("#FFFFFF")
		a:color_text("#0055FF")
		a:draw_text('SciTE', 50, 494)

		a:solid_brush("#7365EF")
		a:select_stock(7) -- black pen
		a:rectangle(20, 525, 120, 550)
		
		a:solid_brush("#EFEC65")
		a:ellipse(130, 525, 230, 550)
		
		a:solid_brush("#CF6BE9")
		a:round_rect(130, 555, 230, 590, 30, 20)
		
		a:solid_brush("#6AFF55")
		a:chord(
		130, 555, 230, 590,
		130, 580,
		230, 580
		)
		
		a:polygone(points(200))
		
--[[
#define HS_HORIZONTAL       0       /* ----- */
#define HS_VERTICAL         1       /* ||||| */
#define HS_FDIAGONAL        2       /* \\\\\ */
#define HS_BDIAGONAL        3       /* ///// */
#define HS_CROSS            4       /* +++++ */
#define HS_DIAGCROSS        5       /* xxxxx */
]]
		a:hatch_brush("#E90A0A", 5)
		a:rectangle(20, 555, 120, 590)
		--[[        math.randomseed(os.time())
        local tw, th = tab4:size()
        local cnt = tw*th/100
        if cnt > 1000 then cnt = 1000 end
        local math_random = math.random
		for i=1,cnt do
			local x = math_random(tw)
			local y = math_random(th)
			a:set_pixel(x,y)
		end]]

	end)

	tab4:on_scroll(function(id, pos)
		local h = on_scroll_handler[id]
		if h then h(pos) end
	end)
	---------------------------------
	tabs:add_tab("Test", tab4, props['ICO_SELECTTOBRACE'])
	return tab4
end
