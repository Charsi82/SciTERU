-- Замена отступов в виде табуляторов на пробелы и наоборот
-- соответствие количества пробелов заменяющих знак табуляции берется из ваших установок в .properties
-- mozers™ icq#256106175
-- Upd: Charsi 17/10/2026 - адаптация для множественного выделения

editor:BeginUndoAction()

local indent_char = nil
local function process_line(line_num)
	local len = editor.LineIndentation[line_num]
	if len ~= 0 then
		local line = editor:GetLine(line_num)
		if indent_char == nil then indent_char = string.sub(line, 1, 1) end
		local shift_end = 0
		if indent_char == "\t" then
			indent = string.rep(" ", len)
		else
			shift_end = len % editor.Indent
			indent = string.rep("\t", (len - shift_end) / editor.Indent)
		end
		editor.TargetStart = editor:PositionFromLine(line_num)
		editor.TargetEnd = editor.LineIndentPosition[line_num] - shift_end
		editor:ReplaceTarget(indent)
	end
end

if editor:GetSelText() == '' then
	for line_num = 0, editor.LineCount - 1 do process_line(line_num) end
else
	local lines = {}
	for i = 1, editor.Selections do
		local from = editor:LineFromPosition(editor.SelectionNStart[i - 1])
		local to = editor:LineFromPosition(editor.SelectionNEnd[i - 1])
		for line = from, to do if not lines[line] then lines[line] = true end end
	end
	for line_num in pairs(lines) do process_line(line_num) end
end
editor.Indent = props["indent.size"]
editor:EndUndoAction()
