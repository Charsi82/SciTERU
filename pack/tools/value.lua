--[[--------------------------------------------------
value.lua
Author: Mingun
version 1.1.0
------------------------------------------------------
  Показывает действующие значения
   - параметров, заданных в файлах .properties
   - переменных и таблиц, заданных в глобальной таблице _G

  Для подключения добавьте в свой файл .properties следующие строки:
    command.name.18.*.properties;*.lua=Value of variable
    command.18.*.properties;*.lua=dofile $(SciteDefaultHome)\tools\value.lua
    command.mode.18.*.properties;*.lua=subsystem:lua,savebefore:no
    command.shortcut.18.*.properties;*.lua=Alt+V
--]] --------------------------------------------------
-- Выводит содержимое таблицы в виде дерева
local processed = {}
local function print_table(tbl, tbl_name)
	if tbl_name == nil then tbl_name = '.' end
	for sfields, value in pairs(tbl) do
		local fields = sfields
		if type(fields) == 'string' then fields = "'" .. fields .. "'" end
		if type(value) == 'table' then
			print("+", tbl_name .. "[" .. fields .. "] =", value)
			if not processed[value] then
				processed[value] = true
				print_table(value, tbl_name .. "[" .. fields .. "]")
			end
		else
			print("-", tbl_name .. "[" .. fields .. "] =", value)
		end
	end
end

local function get_global(value, tbl)
	if not tbl then tbl = _G end
	local prefix, tail = value:match("([^%.]+)%.?(.*)")
	local subvalue = tbl[prefix]
	if type(subvalue)=='table' and tail~='' then return get_global(tail, subvalue) end
	return subvalue
end

local value = props['CurrentSelection']
if value == '' then value = props['CurrentWord'] end
local res = get_global(value) or props[value:trim()]
local res_type = type(res)
if res_type == 'number' or res_type == 'boolean' or res_type == 'function' then
	print(res)
elseif res_type == 'string' then
	if res=='' then
		print(value:from_utf8(output.CodePage))
	else
		print(value)
		print(res)
	end
elseif res_type == "userdata" then
	print(res)
	print('mt =', serializeTable(getmetatable(res)))
elseif res_type == "table" then
	print(value, '=', serializeTable(res))
end
