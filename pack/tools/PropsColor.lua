--[[--------------------------------------------------
PropsColor.lua
Author: Charsi
Version: 0.1
------------------------------------------------------
По дв. клику с шифтом по выделению вида '#FFFFFF' запускает диалог выбора цвета
------------------------------------------------------
Подключение:
В файл SciTEStartup.lua добавьте строку:
  dofile (props["SciteDefaultHome"].."\\tools\\PropsColor.lua")
--]] --------------------------------------------------

AddEventHandler("OnDoubleClick", function(shift, ctrl, alt)
	if not shift then return false end
	local ss = editor.SelectionStart
	local se = editor.SelectionEnd
	local txt = editor:textrange(ss - 1, se)
	if not txt:match("^#%x%x%x%x%x%x$") then return false end
	editor:SetSel(ss - 1, se)
	scite.MenuCommand(IDM_TOOLS + props['CN_CHOICE_COLOR_FROM_SYSTEM_DIALOG'])
	return true
end, false, true)

