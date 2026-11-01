local text = editor:GetText()
local stack = {}
local braces = "()[]'\""

local function print_fail(pos)
	print('fail "(" at pos', pos, 'line:',editor:LineFromPosition(pos),'\n',(editor:GetLine(editor:LineFromPosition(pos))) )
end

text:gsub('(.)()', function(ch, pos)
	if braces:find(ch, 1, true) then
		-- print(ch, pos)
		if ch=='(' then
			stack[#stack+1]=')'
		end
		if ch=='[' then
			stack[#stack+1]=']'
		end
		if ch==')' then
			if stack[#stack]==')' then
				table.remove(stack)
			else
				print_fail(pos)
				return
			end
		end
		if ch==']' then
			if stack[#stack]==']' then
				table.remove(stack)
			else
				print_fail(pos)
				return
			end
		end
		
		if ch=='\'' then
			if stack[#stack]=='\'' then
				table.remove(stack)
			else
				stack[#stack+1]='\''
			end
		end
		if ch=='"' then
			if stack[#stack]=='"' then
				table.remove(stack)
			else
				stack[#stack+1]='"'
			end
		end
	end
end)

print('check braces',#stack == 0 and 'ok' or ('fail'..table.concat(stack,' ')) )
