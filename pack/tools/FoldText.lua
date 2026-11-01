--[[--------------------------------------------------
FoldText.lua
mozers™
version 1.1.1
------------------------------------------------------
It is primitive variant of Steve Donovan's script <http://lua-users.org/wiki/SciteTextFolding>
extman.lua is not required.
------------------------------------------------------
Упрощенный вариант скрипта Стива Донована <http://lua-users.org/wiki/SciteTextFolding>
для организации фолдинга в файлах, лексеры которых его не обеспечивают.
Данный скрипт добавляет свертку в текстовые файлы.
В качестве признака начала очередного блока используется символ, заданный параметром fold.text.outline.
Количество таких символов, расположенных в начале блока текста, обозначает уровень вложенности данного блока.
Например:
*PART 1
  any text
  any text

  **PARTITION 1.1
    any text
    any text

  **PARTITION 1.2
    any text
    any text

    ***SubPartition 1.2.1
       any text
       any text

    ***SubPartition 1.2.2
       any text
       any text

*PART 2
  any text
  any text

Если в параметре fold.text.outline вместо символа задать 1, то началом блока свертки будут считаться пронумерованные заголовки.
Например:
1 PART
  any text
  any text

  1.1 PARTITION
    any text
    any text

  1.2 PARTITION
    any text
    any text

    1.2.1 SubPartition
       any text
       any text

    1.2.2 SubPartition
       any text
       any text

2 PART
  any text
  any text

------------------------------------------------------
Подключение:
В файл SciTEStartup.lua добавьте строку:
  dofile (props["SciteDefaultHome"].."\\tools\\FoldText.lua")

Задайте в файле .properties символ начала блока свертывания
  fold.text.outline=# (символ * используется по умолчанию)
или
  fold.text.outline=1 (для использования нумерованных заголовков)
и расширения обрабатываемых файлов:
  fold.text.ext=txt,doc
------------------------------------------------------
Connection:
In file SciTEStartup.lua add a line:
  dofile (props["SciteDefaultHome"].."\\tools\\FoldText.lua")

Optional set in a file .properties:
  fold.text.outline=# (change the character used. * as default)
or
  fold.text.outline=1 (use numbered sections, like 1.2.1)
and
  fold.text.ext=txt,doc
--]]----------------------------------------------------

local NUM_POS_UNKNOWN = 0
local NUM_POS_START = 1
local NUM_POS_END = 2

local num_pos = NUM_POS_UNKNOWN
local fold_text_outline = props["fold.text.outline"]:sub(1, 1)
if fold_text_outline == "" then fold_text_outline = "*" end

local function set_level(line_num, level, fold)
	-- print(line_num, level, fold)
	local foldlevel = level + SC_FOLDLEVELBASE
	if fold then
		foldlevel = foldlevel + SC_FOLDLEVELHEADERFLAG
		editor.FoldExpanded[line_num] = true
	end
	editor.FoldLevel[line_num] = foldlevel
end

local function get_level(line_num)
	local line = editor:GetLine(line_num)
	if line then
		if fold_text_outline ~= "1" then
			-- chars (e.g. "*** Chapter Two")
			local outline = string.match (line, "^%s*(%"..fold_text_outline.."+)")
			if outline then return #outline end
		else
			-- number (e.g. "Chapter 2.3.1" or "3.1 Header")
			if num_pos == NUM_POS_START or num_pos == NUM_POS_UNKNOWN then
				local outline = string.match(line, "^%s*([%d%.]+)")
				if outline then
					local _, level = string.gsub(outline, "%d+", "")
					if level > 0 then
						num_pos = NUM_POS_START
						return level
					end
				end
			end
			if num_pos == NUM_POS_END or num_pos == NUM_POS_UNKNOWN then
				local outline = string.match(line, "%s([%d%.]+)%s*$")
				if outline then
					local _, level = string.gsub(outline, "%d+", "")
					if level > 0 then
						num_pos = NUM_POS_END
						return level
					end
				end
			end
		end
	end
end

local function fold()
	num_pos = NUM_POS_UNKNOWN
	local current_level = 0
	for i = 0, editor.LineCount - 1 do
		local new_level = get_level(i)
		if new_level == nil then
			set_level(i, current_level, false)
		else
			set_level(i, new_level - 1, true)
			current_level = new_level
		end
	end
end

local function try_fold()
	if string.find(props['fold.text.ext'], string.lower(props['FileExt']), 1, true) ~= nil then
		fold()
	end
end

AddEventHandler("OnOpen", try_fold)
AddEventHandler("OnSave", try_fold)
AddEventHandler("TryFold", try_fold)