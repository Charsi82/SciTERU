--[[--------------------------------------------------
SortStrings.lua
Authors: Charsi
version 0.1
------------------------------------------------------
Sorting selected lines_tbl alphabetically and vice versa
Сортировка выделенных строк по алфавиту и наоборот

Connection:
Set in a file .properties:
command.name.37.*=Sorting of lines A… z / z… A
command.37.*=dofile $(SciteDefaultHome)\tools\SortStrings.lua
command.mode.37.*=subsystem:lua,savebefore:no
--]]--------------------------------------------------

local n = editor.Selections
local from = editor:LineFromPosition(editor.SelectionNStart[n - 1])
local to = editor:LineFromPosition(editor.SelectionNEnd[n - 1])
if from == to then return end

local patt = [[^[%s'"`«]*]] -- паттерн для сортировки без учета пробелов и кавычек в начале строки
local eol = GetEOL()

local lines_tbl = {}
for line_idx = from, to do
	local txt = editor:GetLine(line_idx)
	lines_tbl[#lines_tbl + 1] = {
		src = txt:find(eol.."$") and txt or (txt..eol),
		ltext = txt:gsub(patt, ''):lower()
	}
end

local cut_last_eol = not editor:GetLine(to):find(eol..'$')
local sort_direction = lines_tbl[1].ltext > lines_tbl[#lines_tbl].ltext
local comp_function = sort_direction and function(a, b) return a.ltext < b.ltext end or function(a, b) return a.ltext > b.ltext end
table.sort(lines_tbl, comp_function)

local text = ''
for _, t in ipairs(lines_tbl) do text = text .. t.src end
if cut_last_eol then text = text:gsub(eol..'$', '') end
local linestart = editor:PositionFromLine(from)
local lineend = editor.LineEndPosition[to]

editor:SetSel(linestart, lineend)
editor:ReplaceSel(text:gsub(eol..'$', ''))
editor:SetSel(linestart, lineend)
