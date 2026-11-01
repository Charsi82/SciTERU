-------------------------
-- Function and Bookmarks Tab for SideBar
-------------------------
local fcounter = 0
local list_mnu = nil

return function(tabs, panel_width, colorback, colorfore)

	local tab1 = gui.panel(panel_width)
	local win_height = tonumber(props['position.height']) or 600
	local list_func_height = win_height // 3
	if list_func_height <= 0 then list_func_height = 200 end

	-- function list
	-- local list_func = gui.list(true)
	-- tab1:add(list_func, "top", list_func_height, true)
	local list_func = tab1:add_list(true)
	list_func:set_align("top", list_func_height, true)
	list_func:add_column(L'Functions', 600)
	if colorback then list_func:set_list_colour(colorfore, colorback) end

	local tab11 = gui.panel(panel_width)
	tab1:client(tab11)

	local lbl = tab11:add_label(0x4) -- black sepatator
	lbl:set_align("top", 2)
	local lbl = tab11:add_label(0x0, L'Bookmarks')
	lbl:set_align("top", 16)
	-- tree bookmarks
	local tree_style = 0 + 0x0001 + 0x0002 + 0x0004 --  + 0x4000
	+ 0x0800
	-- local tree_bookmarks = gui.tree(tree_style)
	-- tab11:client(tree_bookmarks)
	local tree_bookmarks = tab11:add_tree(tree_style)
	-- tab11:add(tree_bookmarks, 'bottom', list_func_height)
	tree_bookmarks:set_iconlib()
	tree_bookmarks:set_align() -- set "client" align
	-- function test_tree(...) print('ok', tree_bookmarks:tree_get_item_text(tree_bookmarks:tree_get_item_selected()),'ok') end
	-- tree_bookmarks:context_menu({"test|test_tree"})

	----------------------------------------------------------

	local function ShowCompactedLine(line_num)
		local cnt = tonumber(props['filter.context']) or 3
		editor:ShowLines(line_num - cnt, line_num + cnt)
		local function GetFoldLine(ln)
			while editor.FoldExpanded[ln] do ln = ln - 1 end
			return ln
		end
		while not editor.LineVisible[line_num] do
			local x = GetFoldLine(line_num)
			editor:ToggleFold(x)
			line_num = x - 1
		end
	end

	----------------------------------------------------------
	-- list_func   Functions/Procedures
	----------------------------------------------------------
	local table_functions = {}
	-- 1 - function names
	-- 2 - line number
	-- 3 - function paramaters with parentheses
	local _sort = 'order'
	local _backjumppos -- store position if jumping

	local Lang2lpeg = {}
	do
		local P, V, Cg, Ct, Cc, S, R, C, Carg, Cf, Cb, Cp, Cmt = lpeg.P, lpeg.V, lpeg.Cg, lpeg.Ct, lpeg.Cc, lpeg.S, lpeg.R, lpeg.C, lpeg.Carg, lpeg.Cf, lpeg.Cb, lpeg.Cp, lpeg.Cmt

		-- @todo: переписать с использованием lpeg.Cf
		local function AnyCase(str)
			local res = P '' -- empty pattern to start with
			local ch, CH
			for i = 1, #str do
				ch = str:sub(i, i):lower()
				CH = ch:upper()
				res = res * S(CH .. ch)
			end
			assert(res:match(str))
			return res
		end

		local PosToLine = function(pos) return editor:LineFromPosition(pos - 1) end

		-- v------- common patterns -------v--
		-- basics
		local EOF = P(-1)
		local BOF = P(function(s, i) return (i == 1) and 1 end)
		local NL = P "\n" + P "\r\n" + P "\r" -- + P"\f" -- pattern matching newline, platform-specific. \f = page break marker
		local AZ = R('AZ', 'az') + "_"
		local N = R '09'
		local ANY = P(1)
		local ESCANY = P '\\' * ANY + ANY
		local SINGLESPACE = S '\n \t\r\f'
		local SPACE = SINGLESPACE ^ 1

		-- simple tokens
		local IDENTIFIER = AZ * (AZ + N) ^ 0 -- simple identifier, without separators

		local Str1 = P '"' * (ESCANY - (S '"' + NL)) ^ 0 * (P '"' + NL) -- NL == error'unfinished string')
		local Str2 = P "'" * (ESCANY - (S "'" + NL)) ^ 0 * (P "'" + NL) -- NL == error'unfinished string')
		local STRING = Str1 + Str2

		-- c-like-comments
		local line_comment = '//' * (ESCANY - NL) ^ 0 * NL
		local block_comment = '/*' * (ESCANY - P '*/') ^ 0 * (P('*/') + EOF)
		local COMMENT = (line_comment + block_comment) ^ 1

		local SC = SPACE + COMMENT
		local IGNORED = SPACE + COMMENT + STRING
		-- special captures
		local cp = Cp() -- pos capture, Carg(1) is the shift value, comes from start_code_pos
		local cl = cp / PosToLine -- line capture, uses editor:LineFromPosition
		local par = C(P "(" * (1 - P ")") ^ 0 * P ")") -- captures parameters in parentheses
		-- ^------- common patterns -------^--

		do -- v------- asm -------v--
			-- redefine common patterns
			local SPACE = S ' \t' ^ 1

			local IGNORED = (ESCANY - NL) ^ 0 * NL -- just skip line by line

			-- define local patterns
			local p = P "proc"
			local F = P "FRAME"
			-- create flags:
			F = Cg(F * Cc(true), 'F')
			-- create additional captures
			local I = C(IDENTIFIER) * cl
			-- definitions to capture:
			local par = C((ESCANY - NL) ^ 0)
			local def1 = I * SPACE * (p + F)
			local def2 = p * SPACE * I * P ',' ^ -1
			local def = (SPACE + P '') * Ct((def1 + def2) * (SPACE * par) ^ -1) * NL
			-- resulting pattern, which does the work
			local patt = (def + IGNORED + 1) ^ 0 * EOF

			Lang2lpeg.Assembler = lpeg.Ct(patt)
		end -- do --^------- ASM -------^--

		do -- v------- Lua -------v--
			-- redefine common patterns
			local IDENTIFIER = IDENTIFIER * (P '.' * IDENTIFIER) ^ 0 * (P ':' * IDENTIFIER) ^ -1

			-- Паттерн для длинных скобок: [[ ... ]] или [=[ ... ]=] и т. д.
			local function make_long_brackets()
				local level = P "=" ^ 0 -- захватываем уровень (количество '=')
				local open = P "[" * level * P "["
				local close = P "]" * level * P "]"
				return open * (1 - close) ^ 0 * close
			end

			local LUALONGSTR = make_long_brackets()

			local multi = P '--' * LUALONGSTR
			local single = P '--' * (1 - NL) ^ 0 * NL
			local COMMENT = multi + single 
			local SC = SPACE + COMMENT

			local IGNORED = SPACE + COMMENT + STRING + LUALONGSTR

			-- define local patterns
			local f = P "function"
			local l = P "local"

			-- create flags
			l = Cg(l * SC ^ 1 * Cc(true), 'l') ^ -1

            -- obj.method, server.api.validate и т.п.
            -- obj:method, string:upper и т.п.
            local FN_IDENTIFIER = IDENTIFIER * (P '.' * IDENTIFIER) ^ 0 *
                                      (P ':' * IDENTIFIER) ^ -1

			-- create additional captures
            local I = C(FN_IDENTIFIER) * cl
			-- definitions to capture:
			local funcdef1 = l * f * SC ^ 1 * I * SC ^ 0 * par -- usual function declaration
			local funcdef2 = l * I * SC ^ 0 * "=" * SC ^ 0 * f * SC ^ 0 * par -- declaration through assignment

             local unique_anon = function(pos)
					fcounter = fcounter + 1
					return "func_#" .. fcounter
				end

            local make_anon_body = P(function(subject, pos)
                local depth = 1 -- 1, потому что мы уже внутри вызова: call(function ...
                local i = pos
                local len = #subject

                while i <= len do
                    local c = subject:sub(i, i)

                    if c == '(' then
                        depth = depth + 1
                        i = i + 1
                    elseif c == ')' then
                        depth = depth - 1
                        if depth == 0 then
                            -- Закрылась скобка вызова — это НЕ функция
                            return -- отвергаем паттерн
                        end
                        i = i + 1
                    elseif c == 'e' and subject:sub(i, i + 2) == 'end' then
                        local after =
                            i + 3 <= len and subject:sub(i + 3, i + 3) or ''
                        if not after:match('[%w_]') then -- слово "end"
                            if depth == 1 then
                                -- Это `end` функции, и мы на уровне функции
                                return i + 3 -- позиция после `end`
                            else
                                -- `end` внутри вложенного выражения
                                i = i + 3
                            end
                        else
                            i = i + 1
                        end
                    else
                        i = i + 1
                    end
                end

                return -- не нашли `end`
            end)

            -- анонимная функция в вызове функции
            local funcdef_anon = f * cp / unique_anon * cl * SC ^ 0 * par * SC ^ 0  * make_anon_body

            local afn = tonumber(props['sidebar.anonimous.function']) or 0 ~= 0 -- включает парсинг анонимных функий
            local def = afn and Ct(funcdef1 + funcdef2 + funcdef_anon) or
                            Ct(funcdef1 + funcdef2)
			-- resulting pattern, which does the work
			local patt = (def + IGNORED ^ 1 + IDENTIFIER + 1) ^ 0 * (EOF) -- + error'invalid character')

			Lang2lpeg.Lua = lpeg.Ct(patt)
		end -- do --^------- Lua -------^--

		do -- v----- Rust ------v--
			-- redefine common patterns
			local IDENTIFIER = IDENTIFIER * (P '.' * IDENTIFIER) ^ 0
			-- local STRING = P"'" *( ANY - (P"'"+NL) )^0 *(P"'"+NL) --NL == error'unfinished string')
			local STRING = Str1
			-- ^ there's no problem with pascal strings with double single quotes in the middle, like this:
			--  'first''second'
			--  in the loop, STRING just matches the 'first'-part, and then the 'second'.

			-- local multi1  = P'(*' *(1-P'*)')^0 * (P'*)' + EOF)--unfinished long comment
			-- local multi2  = P'{' *(1-P'}')^0 * (P'}' + EOF)--unfinished long comment
			-- local single = P'//' * (1 - NL)^0 * NL
			-- local COMMENT = multi1 + multi2 + single
			-- local COMMENT = single

			-- local SC = SPACE + COMMENT
			local IGNORED = SPACE + COMMENT + STRING

			-- define local patterns
			local f = P "fn"
			-- local f = AnyCase"fn"
			-- local p = AnyCase"procedure"
			-- local c = AnyCase"constructor"
			-- local d = AnyCase"destructor"
			local restype = AZ ^ 1
			-- create flags:
			-- f = Cg(f*Cc(true),'f')
			restype = Cg(C(restype), '')
			-- p = Cg(p*Cc(true),'p')
			-- c = Cg(c*Cc(true),'c')
			-- d = Cg(d*Cc(true),'d')
			-- create additional captures
			local I = C(IDENTIFIER) * cl
			-- definitions to capture:
			-- local procdef = Ct((p+c+d)*SC^1*I*SC^0*par^-1)
			local funcdef = Ct(f * SC ^ 1 * I * SC ^ 0 * par ^ -1 * SC ^ 0 * P '->' * SC ^ 0 * restype * SC ^ 0 * P ';')
			-- resulting pattern, which does the work
			local patt = (funcdef + IGNORED ^ 1 + IDENTIFIER + 1) ^ 0 * EOF

			Lang2lpeg.Rust = lpeg.Ct(patt)
		end -- ^----- Rust ------^--

		do -- v----- Pascal ------v--
			-- redefine common patterns
			local IDENTIFIER = IDENTIFIER * (P '.' * IDENTIFIER) ^ 0
			local STRING = P "'" * (ANY - (P "'" + NL)) ^ 0 * (P "'" + NL) -- NL == error'unfinished string')
			-- ^ there's no problem with pascal strings with double single quotes in the middle, like this:
			--  'first''second'
			--  in the loop, STRING just matches the 'first'-part, and then the 'second'.

			local multi1 = P '(*' * (1 - P '*)') ^ 0 * (P '*)' + EOF) -- unfinished long comment
			local multi2 = P '{' * (1 - P '}') ^ 0 * (P '}' + EOF) -- unfinished long comment
			local single = P '//' * (1 - NL) ^ 0 * NL
			local COMMENT = multi1 + multi2 + single

			local SC = SPACE + COMMENT
			local IGNORED = SPACE + COMMENT + STRING

			-- define local patterns
			local f = AnyCase "function"
			local p = AnyCase "procedure"
			local c = AnyCase "constructor"
			local d = AnyCase "destructor"
			local restype = AZ ^ 1
			-- create flags:
			-- f = Cg(f*Cc(true),'f')
			restype = Cg(C(restype), '')
			p = Cg(p * Cc(true), 'p')
			c = Cg(c * Cc(true), 'c')
			d = Cg(d * Cc(true), 'd')
			-- create additional captures
			local I = C(IDENTIFIER) * cl
			-- definitions to capture:
			local procdef = Ct((p + c + d) * SC ^ 1 * I * SC ^ 0 * par ^ -1)
			local funcdef = Ct(f * SC ^ 1 * I * SC ^ 0 * par ^ -1 * SC ^ 0 * P ':' * SC ^ 0 * restype * SC ^ 0 * P ';')
			-- resulting pattern, which does the work
			local patt = (procdef + funcdef + IGNORED ^ 1 + IDENTIFIER + 1) ^ 0 * EOF

			Lang2lpeg.Pascal = lpeg.Ct(patt)
		end -- ^----- Pascal ------^--

		do -- v----- C++ ------v--
			-- define local patterns
			local keywords = P 'if' + P 'else' + P 'switch' + P 'case' + P 'while' + P 'for'
			local nokeyword = -(keywords)
			local type = P "static " ^ -1 * P "const " ^ -1 * P "enum " ^ -1 * P '*' ^ -1 * IDENTIFIER * P '*' ^ -1
			local funcbody = P "{" * (ESCANY - P "}") ^ 0 * P "}"
			-- redefine common patterns
			local IDENTIFIER = P '*' ^ -1 * P '~' ^ -1 * IDENTIFIER
			IDENTIFIER = IDENTIFIER * (P "::" * IDENTIFIER) ^ -1
			-- create flags:
			type = Cg(type, '')
			-- create additional captures
			local I = nokeyword * C(IDENTIFIER) * cl
			-- definitions to capture:
			local funcdef = nokeyword * Ct((type * SC ^ 1) ^ -1 * I * SC ^ 0 * par * SC ^ 0 * (#funcbody))
			local classconstr = nokeyword * Ct((type * SC ^ 1) ^ -1 * I * SC ^ 0 * par * SC ^ 0 * P ':' * SC ^ 0 * IDENTIFIER * SC ^ 0 * (P "(" * (1 - P ")") ^ 0 * P ")") * SC ^ 0 * (#funcbody)) -- this matches smthing like PrefDialog::PrefDialog(QWidget *parent, blabla) : QDialog(parent)
			-- resulting pattern, which does the work
			local patt = (classconstr + funcdef + IGNORED ^ 1 + IDENTIFIER + ANY) ^ 0 * EOF

			Lang2lpeg['C++'] = lpeg.Ct(patt)
		end -- ^----- C++ ------^--

		do -- v----- JS ------v--
			-- redefine common patterns
			local NL = NL + P "\f"
			local regexstr = P '/' * (ESCANY - (P '/' + NL)) ^ 0 * (P '/' * S('igm') ^ 0 + NL)
			local STRING = STRING + regexstr
			local IGNORED = SPACE + COMMENT + STRING
			-- define local patterns
			local f = P "function"
			local m = P "method"
			local funcbody = P "{" * (ESCANY - P "}") ^ 0 * P "}"
			-- create additional captures
			local I = C(IDENTIFIER) * cl
			-- definitions to capture:
			local funcdef = Ct((f + m) * SC ^ 1 * I * SC ^ 0 * par * SC ^ 0 * (#funcbody))
			local eventdef = Ct(P "on" * SC ^ 1 * P '"' * I * P '"' * SC ^ 0 * (#funcbody))
			-- resulting pattern, which does the work
			local patt = (funcdef + eventdef + IGNORED ^ 1 + IDENTIFIER + 1) ^ 0 * EOF

			Lang2lpeg.JScript = lpeg.Ct(patt)
		end -- ^----- JS ------^--

		do -- v----- VB ------v--
			-- redefine common patterns
			local SPACE = (S(" \t") + P "_" * S(" \t") ^ 0 * (P "\r\n")) ^ 1
			local SC = SPACE
			local NL = (P "\r\n") ^ 1 * SC ^ 0
			local STRING = P '"' * (ANY - (P '"' + P "\r\n")) ^ 0 * P '"'
			local COMMENT = (P "'" + P "REM ") * (ANY - P "\r\n") ^ 0
			local IGNORED = SPACE + COMMENT + STRING
			local I = C(IDENTIFIER) * cl
			-- define local patterns
			local f = AnyCase "function"
			local p = AnyCase "property"
			local let = AnyCase "let"
			local get = AnyCase "get"
			local set = AnyCase "set"
			local s = AnyCase "sub"
			-- local con=Cmt(AnyCase"const",(function(s,i) if _show_more then return i else return nil end end))
			-- local dim=Cmt(AnyCase"dim",(function(s,i) if _show_more then return i else return nil end end))

			-- local scr=P("<script>")
			-- local stt=P("<stringtable>")

			local restype = (P "As" + P "as") * SPACE * Cg(C(AZ ^ 1), '')
			let = Cg(let * Cc(true), 'pl')
			get = Cg(get * Cc(true), 'pg')
			set = Cg(set * Cc(true), 'ps')
			p = NL * p * SC ^ 1 * (let + get + set)
			s = NL * Cg(s * Cc(true), 'S')
			f = NL * Cg(f * Cc(true), 'F')
			-- dim = NL*Cg(dim*Cc(true),"D")
			-- con = NL*Cg(con*Cc(true),"C")

			local e = NL * AnyCase "end" * SC ^ 1 * (AnyCase "sub" + AnyCase "function" + AnyCase "property")
			local body = (IGNORED ^ 1 + IDENTIFIER + 1 - f - s - p - e) ^ 0 * e

			-- definitions to capture:
			f = f * SC ^ 1 * I * SC ^ 0 * par
			p = p * SC ^ 1 * I * SC ^ 0 * par
			s = s * SC ^ 1 * I * SC ^ 0 * par
			-- con = con*SC^1*I
			-- dim = dim*SC^1*I
			local def = Ct((f + s + p) * (SPACE * restype) ^ -1) * body -- + Ct(dim+con)
			-- resulting pattern, which does the work

			local patt = (def + IGNORED ^ 1 + IDENTIFIER + (1 - NL) ^ 1 + NL) ^ 0 * EOF

			Lang2lpeg.VisualBasic = lpeg.Ct(patt)
		end -- ^----- VB ------^--

		do -- v------- Python -------v--
			-- redefine common patterns
			local SPACE = S ' \t' ^ 1
			local IGNORED = (ESCANY - NL) ^ 0 * NL -- just skip line by line
			-- define local patterns
			local c = P "class"
			local d = P "def"
			-- create flags:
			c = Cg(c * Cc(true), 'class')
			-- create additional captures
			local I = C(IDENTIFIER) * cl
			-- definitions to capture:
			local def = (c + d) * SPACE * I
			def = (SPACE + P '') * Ct(def * SPACE ^ -1 * par) * SPACE ^ -1 * P ':'
			-- resulting pattern, which does the work
			local patt = (def + IGNORED + 1) ^ 0 * EOF

			Lang2lpeg.Python = lpeg.Ct(patt)
		end -- do --^------- Python -------^--

		do -- v----- Nemerle ------v--
			local IGNORED = SC
			local keywords = P 'if' + P 'else' + P 'unless' + P 'finally' + P 'while' + P 'for' + P 'foreach' + P 'try' + P 'catch' + P 'match' + P 'when' + P 'throw' + P 'do'
			local nokeyword = -(keywords)
			local mod = P 'public' + P 'private' + P 'static' + P 'virtual' + P 'def' + P 'new'
			local funcbody = P "{" * (ESCANY - P "}") ^ 0 * P "}"

			local I = nokeyword * C(IDENTIFIER) * cl

			local typ = IDENTIFIER * (P '.' * IDENTIFIER) ^ 0
			-- распознаем tuples в типе возвращаемом методом/функцией
			local tuple = typ * (SPACE ^ 0 * P '*' * SPACE ^ 0 * typ) ^ 1
			local tot = tuple + typ
			-- распознаем коллекции/словари в возвращаемом типе
			local ar = typ * SPACE ^ 0 * P '[' * SPACE ^ 0 * ((tot * SPACE ^ 0 * P ',' * SPACE ^ 0) ^ 0 * (tot * SPACE ^ 0)) ^ 0 * P ']'
			local arr = typ * SPACE ^ 0 * P '[' * SPACE ^ 0 * (((ar + tot) * SPACE ^ 0 * P ',' * SPACE ^ 0) ^ 0 * ((ar + tot) * SPACE ^ 0)) ^ 0 * P ']'
			local type = arr + tot
			-- распознаем контракт метода
			local req = (P 'requires' + P 'ensures') * SPACE * (AZ + SPACE + R '09' + S '.,?!=></[]-+()*&^%$#@') ^ 1

			-- методы/функции
			local method = nokeyword * Ct((mod * SPACE) ^ 0 * I * SPACE ^ 0 * par) * (SPACE ^ 0 * P ':' * SPACE ^ 0 * type) ^ 0 * SC ^ 0 * req ^ 0 * (#funcbody)
			-- декларации методов интерфейсов
			local ifmethod = nokeyword * Ct((P 'new' * SPACE) ^ 0 * I * SPACE ^ 0 * par) * SPACE ^ 0 * P ':' * SPACE ^ 0 * type * SPACE ^ 0 * P ';'

			local patt = (method + ifmethod + IGNORED ^ 1 + IDENTIFIER + ANY) ^ 0 * EOF

			Lang2lpeg['Nemerle'] = lpeg.Ct(patt)
		end -- ^----- Nemerle ------^--

		do -- v------- nnCron -------v--
			-- redefine common patterns
			local IDENTIFIER = (ANY - SPACE) ^ 1
			local SPACE = S ' \t' ^ 1
			local IGNORED = (ESCANY - NL) ^ 0 * NL -- just skip line by line
			-- define local patterns
			local d = P ":"
			-- create additional captures
			local I = C(IDENTIFIER) * cl
			-- definitions to capture:
			local def = d * SPACE * I
			def = Ct(def * (SPACE * par) ^ -1) * IGNORED
			-- resulting pattern, which does the work
			local patt = (def + IGNORED + 1) ^ 0 * EOF

			Lang2lpeg.nnCron = lpeg.Ct(patt)
		end -- do --^------- nnCron -------^--

		do -- v------- CSS -------v--
			-- helper
			local function clear_spaces(s) return s:gsub('%s+', ' ') end
			-- redefine common patterns
			local IDENTIFIER = (ANY - SPACE) ^ 1
			local NL = P "\r\n"
			local SPACE = S ' \t' ^ 1
			local IGNORED = (ANY - NL) ^ 0 * NL -- just skip line by line
			local par = C(P "{" * (1 - P "}") ^ 0 * P "}") / clear_spaces -- captures parameters in parentheses
			-- create additional captures
			local I = C(IDENTIFIER) * cl
			-- definitions to capture:
			local def = Ct(I * SPACE * par) -- *IGNORED
			-- resulting pattern, which does the work
			local patt = (def + IGNORED + 1) ^ 0 * EOF

			Lang2lpeg.CSS = lpeg.Ct(patt)
		end -- do --^------- CSS -------^--

		do -- v----- * ------v--
			-- redefine common patterns
			local NL = P "\r\n" + P "\n" + P "\f"
			local SC = S " \t\160" -- без понятия что за символ с кодом 160, но он встречается в SciTEGlobal.properties непосредственно после [Warnings] 10 раз.
			local COMMENT = P '#' * (ANY - NL) ^ 0 * NL
			-- define local patterns
			local somedef = S 'fFsS' * S 'uU' * S 'bBnN' * AZ ^ 0 -- пытаемся поймать что-нибудь, похожее на определение функции...
			local section = P '[' * (ANY - P ']') ^ 1 * P ']'
			-- create flags
			local somedef = Cg(somedef, '')
			-- create additional captures
			local I = C(IDENTIFIER) * cl
			section = C(section) * cl
			local tillNL = C((ANY - NL) ^ 0)
			-- definitions to capture:
			local def1 = Ct(somedef * SC ^ 1 * I * SC ^ 0 * (par + tillNL))
			local def2 = (NL + BOF) * Ct(section * SC ^ 0 * tillNL) * NL

			-- resulting pattern, which does the work
			local patt = (def2 + def1 + COMMENT + IDENTIFIER + 1) ^ 0 * EOF
			-- local patt = (def2 + def1 + IDENTIFIER + 1)^0 * EOF -- чуть медленнее

			Lang2lpeg['*'] = lpeg.Ct(patt)
		end -- ^----- * ------^--
		
		do -- v----- ini ------v--
			-- redefine common patterns
			local SC = S " \t\160"
			-- define local patterns
			local section = C(P '[' * (ANY - P ']') ^ 1 * P ']')* cl
			-- create flags
			-- create additional captures
			local tillNL = C((ANY - NL) ^ 0)
			-- definitions to capture:
			local def = (NL + BOF) * Ct(section * SC ^ 0 * tillNL)

			-- resulting pattern, which does the work
			local patt = (def + 1) ^ 0 * EOF

			Lang2lpeg['ini'] = lpeg.Ct(patt)
		end -- ^----- * ------^--

		do -- v------- autohotkey -------v--
			-- redefine
			local NL = P '\n' + P '\r\n'
			-- local NL = S'\r\n'
			local ESCANY = P '`' * ANY + ANY

			-- helper
			local I = (ESCANY - S '(){},=:;\r\n') ^ 1
			local LINE = (ESCANY - NL) ^ 0
			local block_comment = '/*' * (ESCANY - P '*/') ^ 0 * (P('*/') + EOF)
			local line_comment = P ';' * LINE * (NL + EOF)
			local COMMENT = line_comment + block_comment
			local BALANCED = P {"{" * ((1 - S "{}") + V(1)) ^ 0 * "}"} -- capture balanced {}
			-- definitions to capture:
			local label = C(I * P ':' * #(1 - S '=:')) * cl * LINE
			local keystroke = C(I * P '::') * cl * LINE
			local hotstring = C(P '::' * I * P '::' * LINE) * cl
			local directive = C(P '#' * I) * cl * LINE
			local func = C(I) * cl * par * (COMMENT + NL) ^ 0 * BALANCED
			local def = Ct(keystroke + label + hotstring + directive + func)
			-- resulting pattern, which does the work
			local patt = (SPACE ^ 0 * def + NL + COMMENT + LINE * NL) ^ 0 * LINE * (EOF) -- + error'invalid character')

			Lang2lpeg.autohotkey = lpeg.Ct(patt)
		end -- do --^------- autohotkey -------^--

		do -- v----- SQL ------v--
			-- redefine common patterns
			-- идентификатор может включать точку
			local IDENTIFIER = AZ * (AZ + N + P ".") ^ 0
			local STRING = (P '"' * (ANY - P '"') ^ 0 * P '"') + (P "'" * (ANY - P "'") ^ 0 * P "'")
			local COMMENT = ((P "--" * (ANY - NL) ^ 0 * NL) + block_comment) ^ 1
			local SC = SPACE

			local cr = AnyCase "create" * SC ^ 1
			local pr = AnyCase "proc" * AnyCase "edure" ^ 0
			local vi = AnyCase "view"
			local tb = AnyCase "table"
			local tr = AnyCase "trigger"
			local IGNORED = SPACE + COMMENT + STRING
			-- create flags
			tr = Cg(cr * tr * SC ^ 1 * Cc(true), 'tr')
			tb = Cg(cr * tb * SC ^ 1 * Cc(true), 'tb')
			vi = Cg(cr * vi * SC ^ 1 * Cc(true), 'vi')
			pr = Cg(cr * pr * SC ^ 1 * Cc(true), 'pr')

			local I = C(IDENTIFIER) * cl
			-- параметры процедур и вью - всё от имени до as
			local parpv = C((1 - AnyCase "as") ^ 0) * AnyCase "as"
			-- параметры таблиц содержат комментарии и параметры
			local partb = C((P "(" * (COMMENT + (1 - S "()") + par) ^ 1 * P ")"))
			-- -- definitions to capture:
			pr = pr * I * SC ^ 0 * parpv
			vi = vi * I * SC ^ 0 * parpv
			tb = tb * I * SC ^ 0 * partb
			tr = tr * I * SC ^ 1 * AnyCase "on" * SC ^ 1 * I -- "параметр" триггера - идентификатор после I
			local def = Ct((pr + vi + tb + tr))

			-- resulting pattern, which does the work
			local patt = (def + IGNORED ^ 1 + IDENTIFIER + 1) ^ 0 * EOF

			Lang2lpeg.SQL = lpeg.Ct(patt)
		end -- ^----- SQL ------^--

		do -- v----- BAT ------v--
			local I = C(IDENTIFIER) * cl
			local def = NL * P":" * Ct(I)
			local patt = (def + 1) ^ 0 * EOF
			Lang2lpeg.BAT = lpeg.Ct(patt)
		end -- ^----- BAT ------^--

		do -- v----- Make ------v--
			local target = (IDENTIFIER + S"$-.()*{}/\\%") * P" " ^ 0
			local I = C(target ^ 1) * cl
			local def = NL * Ct(I) * P":"
			local patt = (def + 1) ^ 0 * EOF
			Lang2lpeg.Make = lpeg.Ct(patt)
		end -- ^----- Make ------^--
		
		do -- v----- Unbound ------v--
			local SPACE = S" \t"
			local I = C(IDENTIFIER * SPACE ^ 1 * P'$' ^ -1 * IDENTIFIER * cl) * SPACE ^ 0 * par ^ 0
			local def = NL ^ 0 * P"(" * SPACE ^ 0 * "def" * SPACE ^ 1 * Ct(I)
			local patt = (def + 1) ^ 0 * EOF
			Lang2lpeg.Unbound = lpeg.Ct(patt)
		end -- ^----- Unbound ------^--
	end

	local Lang2CodeStart = {['Pascal'] = '^IMPLEMENTATION$'}

    local Lexer2Lang = {
        ['asm'] = 'Assembler',
        ['cpp'] = 'C++',
        ['js'] = 'JScript',
        ['vb'] = 'VisualBasic',
        ['vbscript'] = 'VisualBasic',
        ['css'] = 'CSS',
        ['pascal'] = 'Pascal',
        ['python'] = 'Python',
        ['rust'] = 'Rust',
        ['sql'] = 'SQL',
        ['lua'] = 'Lua',
        ['nncrontab'] = 'nnCron',
        ['makefile'] = 'Make',
        ['unbound'] = 'Unbound',
    }

	local Ext2Lang = {}
	do -- Fill_Ext2Lang
		local patterns = {
			[props['file.patterns.asm']] = 'Assembler',
			[props['file.patterns.cpp']] = 'C++',
			[props['file.patterns.wsh']] = 'JScript',
			[props['file.patterns.vb']] = 'VisualBasic',
			[props['file.patterns.wscript']] = 'VisualBasic',
			['*.css'] = 'CSS',
			['*.sql'] = 'SQL',
			['*.bat;*.cmd'] = 'BAT',
			[props['file.patterns.pascal']] = 'Pascal',
			[props['file.patterns.py']] = 'Python',
			[props['file.patterns.lua']] = 'Lua',
			[props['file.patterns.rust']] = 'Rust',
			[props['file.patterns.nemerle']] = 'Nemerle',
			[props['file.patterns.nncron']] = 'nnCron',
			['*.ahk'] = 'autohotkey',
			['*.properties;*.ini;*.ltx'] = 'ini',
		}
        for i, v in pairs(patterns) do
            for ext in (i .. ';'):gmatch("%*%.([^;]+);") do
                Ext2Lang[ext] = v
            end
        end
	end -- Fill_Ext2Lang

	local function Functions_GetNames()
		table_functions = {}
		if editor.Length == 0 then return end

		local ext = props["FileExt"]:lower() -- a bit unsafe...
		local lang = Ext2Lang[ext]
		local start_code = Lang2CodeStart[lang]
		local lpegPattern = Lang2lpeg[lang]
		if not lpegPattern then
			lang = Lexer2Lang[props['Language']]
			start_code = Lang2CodeStart[lang]
			lpegPattern = Lang2lpeg[lang]
			if not lpegPattern then
				start_code = Lang2CodeStart['*']
				lpegPattern = Lang2lpeg['*']
			end
		end
		local textAll = editor:GetText()
		local start_code_pos = start_code and editor:findtext(start_code, SCFIND_REGEXP) or 0

		table_functions = lpegPattern:match(textAll, start_code_pos + 1) -- 2nd arg is the symbol index to start with
	end

	local _show_params = props['sidebar.functions.params'] == '1'
	local _show_flags = props['sidebar.functions.flags'] == '1'

	local function Functions_ListFILL()
		if props['sidebar.show'] ~= '1' or props['sidebar.active.tab'] ~= '1' then return end
		fcounter = 0

		if _sort == 'order' then
            table.sort(table_functions, function(a, b)
                return a[2] < b[2]
            end)
		else
            table.sort(table_functions,
                       function(a, b)
                return a[1]:lower() < b[1]:lower()
            end)
		end
		-- remove duplicates
        for i = #table_functions, 2, -1 do
            if table_functions[i][2] == table_functions[i - 1][2] then
                table.remove(table_functions, i)
            end
        end
		list_func:clear()

		-- local function emptystr(...) return '' end
        local function GetParams(funcitem)
            return (funcitem[3] and ' ' .. funcitem[3]) or ''
        end
		local function GetFlags(funcitem)
			local res = ''
			local add = ''
			for flag, value in pairs(funcitem) do
				if type(flag) == 'string' then
					if type(value) == 'string' then
						add = flag .. value
					elseif type(value) == 'number' then
						add = flag .. ':' .. value
					else
						add = flag
					end
					res = res .. '[' .. add .. ']'
				end
			end
			if res ~= '' then res = res .. ' ' end
			return res or ''
		end
		-- if not _show_params then GetParams = emptystr end
		-- if not _show_flags then GetFlags = emptystr end

        local function fixname(funcitem)
            --return GetFlags(funcitem) .. funcitem[1] .. GetParams(funcitem)
			local ret = funcitem[1]
			if _show_flags then ret = GetFlags(funcitem) .. ret end
			if _show_params then ret = ret .. GetParams(funcitem) end
            return ret 
        end
		for _, a in ipairs(table_functions) do
			local funcname = fixname(a)
            if tonumber(props["editor.unicode.mode"]) == IDM_ENCODING_DEFAULT then
                funcname = funcname:to_utf8(editor:codepage())
            end
			list_func:add_item(funcname, a[2])
		end
		list_func:autosize(0)
	end

	local function UpdateListMenu()
		if list_mnu then
			list_mnu:check_item(1, _show_flags)
			list_mnu:check_item(2, _show_params)
			local sm = list_mnu:get_submenu(0)
			if sm then
				sm:check_item(0, _sort == 'order')
				sm:check_item(1, _sort == 'name')
			end
		end
	end

	function Functions_SortByOrder()
		_sort = 'order'
		Functions_ListFILL()
		UpdateListMenu()
	end

	function Functions_SortByName()
		_sort = 'name'
		Functions_ListFILL()
		UpdateListMenu()
	end

	function Functions_ToggleParams()
		_show_params = not _show_params
		props['sidebar.functions.params'] = _show_params and 1 or 0
		Functions_ListFILL()
		UpdateListMenu()
	end

	function Functions_ToggleFlags()
		_show_flags = not _show_flags
		props['sidebar.functions.flags'] = _show_flags and 1 or 0
		Functions_ListFILL()
		UpdateListMenu()
	end

	local function Functions_GotoLine()
		local sel_item = list_func:get_selected_item()
		if sel_item == -1 then return end
		local pos = list_func:get_item_data(sel_item)
		if pos then
			ShowCompactedLine(pos)
			editor:GotoLine(pos)
			gui.pass_focus()
		end
	end

	tab1:on_size(function() list_func:autosize(0) end)

	list_func:on_double_click(function() Functions_GotoLine() end)

	list_func:on_key(function(key)
		if key == 13 then -- Enter
			Functions_GotoLine()
		end
	end)

	----------------------------------------------------------
	-- tree_bookmarks   Bookmarks
	----------------------------------------------------------
	-- индекс иконки для узла дерева с именем файла
	local BM_FILE_IDX = props['ICO_SAVE']
	-- индекс иконки для узла дерева с заголовком закладки
	local BM_LINE_IDX = props['ICO_MACROPLAY']

	local function get_or_add_parent_item()
		local res = tree_bookmarks:tree_get_item(props['FileNameExt'])
		if not res then
			tree_bookmarks:tree_set_insert_mode('sort')
            res = tree_bookmarks:add_item(props['FileNameExt'], nil,
                                          BM_FILE_IDX, BM_FILE_IDX,
                                          props['FilePath'])
			tree_bookmarks:tree_set_insert_mode('last')
		end
		return res
	end

	local opened_files = {}
	local function Bookmarks_GotoLine()
		local sel_item = tree_bookmarks:tree_get_item_selected()
		local name = tree_bookmarks:tree_get_item_text(sel_item)
		local line = tonumber(name:match("^%[(%d+)%]"))
		if line then
			local parent = tree_bookmarks:tree_get_item_parent(sel_item)
			local path = tree_bookmarks:tree_get_item_data(parent)

			local function GoToLine(line)
				ShowCompactedLine(line - 1)
				event("OnUpdateUI"):register(function(e)
					e:removeThisCallback()
					gui.pass_focus()
				end)
				editor:GotoLine(line - 1)
			end

			if props['FilePath'] == path then
				GoToLine(line)
			else
				if opened_files[path] then
					-- print('open path')
					event("OnSwitchFile"):register(function(e)
						e:removeThisCallback()
						GoToLine(line)
					end)
				else
					-- print('open closed')
					event("OnOpen"):register(function(e)
						e:removeThisCallback()
						event("OnUpdateUI"):register(function(e)
							e:removeThisCallback()
							editor:GotoLine(line - 1)
							ShowCompactedLine(line - 1)
							gui.pass_focus()
						end)
					end)
				end
				scite.Open(path)
			end
		end
	end

    AddEventHandler("OnOpen", function(path)
        if path ~= '' then opened_files[path] = true end
    end)

    AddEventHandler("OnClose", function(path)
        if path ~= '' then opened_files[path] = nil end
    end)

	tree_bookmarks:on_key(function(key) -- print(key)
		if key == 97 then -- Enter
			gui.pass_focus()
		end
		if key == 13 then -- Enter
			Bookmarks_GotoLine()
		end
	end)

	tree_bookmarks:on_double_click(Bookmarks_GotoLine)

	tree_bookmarks:on_tip(function(item)
		local name = tree_bookmarks:tree_get_item_text(item)
		local line = tonumber(name:match("^%[(%d+)%]"))
		if not line then return tree_bookmarks:tree_get_item_data(item) end
	end)

	AddEventHandler("OnInit", function()
		for _, t in ipairs(RecentData) do
			local full_path = PathExpand(t.path)
			if shell.fileexists(full_path) and #t.bookmarks > 0 then
                local parent_item = tree_bookmarks:add_item(full_path:match(
                                                                '[^\\]+$'), nil,
                                                            BM_FILE_IDX,
                                                            BM_FILE_IDX,
                                                            full_path)
                for _, bm_line in ipairs(t.bookmarks) do
                    tree_bookmarks:add_item(bm_line.caption, parent_item,
                                            BM_LINE_IDX)
                end
			end
		end
	end)

	local function GetLineText(line_number)
		local ELLIPSIS_LEN = 30
		local line_text = editor:GetLine(line_number) or ""
		line_text = line_text:gsub('^%s+', ''):gsub('%s+', ' ')
		local linenumber = "[" .. (line_number + 1) .. "] "
		if line_text == '' then return linenumber .. ' - empty line' end
		line_text = linenumber .. line_text
		local from, to = utf8.offset(line_text, ELLIPSIS_LEN)
		if not from then return line_text:to_utf8(editor.CodePage) end
		return line_text:sub(1, to):to_utf8(editor.CodePage)..'..'
	end

	local line_count = 0
	local function LineCountFix()
		if line_count ~= editor.LineCount then
			line_count = editor.LineCount
			local parent_item
			local ml = 0
			while true do
				ml = editor:MarkerNext(ml, 2)
				if (ml == -1) then break end
				if not parent_item then
					parent_item = get_or_add_parent_item()
					tree_bookmarks:tree_remove_childs(parent_item)
				end
				tree_bookmarks:add_item(GetLineText(ml), parent_item, BM_LINE_IDX)
				ml = ml + 1
			end
		end
	end

	AddEventHandler("OnKey", function()
		if editor.Focus and tab1:bounds() and props['FileName'] ~= '' then
			event("OnUpdateUI"):register(function(e)
				e:removeThisCallback()
				LineCountFix()
			end)
		end
		return false
	end)
	
	local function BookmarksCount()
		local bm_count = 0
		local ml = 0
		while true do
			ml = editor:MarkerNext(ml, 2)
			if (ml == -1) then break end
			bm_count = bm_count + 1
			ml = ml + 1
		end
		return bm_count
	end
	
	-- update bookmark on save
	AddEventHandler("OnSave", function(file)
		local bm_count = BookmarksCount()
		if bm_count>0 then
			local parent_item = get_or_add_parent_item()
			tree_bookmarks:tree_remove_childs(parent_item)
			for i = 0, editor.LineCount-1 do
				if (editor:MarkerGet(i) // 2 % 2 == 1) then
					tree_bookmarks:add_item(GetLineText(i), parent_item, BM_LINE_IDX)
				end
			end
			tree_bookmarks:tree_expand(parent_item)
		end
	end)
	
	local function Bookmark_BeforeAdd(line)
		if not shell.fileexists(props['FilePath']) then return end
		-- print('tab1:local function Bookmark_BeforeAdd(line)')
		local parent_item = get_or_add_parent_item()
		tree_bookmarks:tree_remove_childs(parent_item)
        for i = 0, editor.LineCount-1 do
            if (i == line) or (editor:MarkerGet(i) // 2 % 2 == 1) then
                tree_bookmarks:add_item(GetLineText(i), parent_item, BM_LINE_IDX)
            end
        end
		tree_bookmarks:tree_expand(parent_item)
	end

	local function Bookmark_BeforeDelete(line)
		if not shell.fileexists(props['FilePath']) then return end
		-- print('tab1:local function Bookmark_BeforeDelete(line)')
		local parent_item = get_or_add_parent_item()
		if not line then
			tree_bookmarks:tree_remove_item(parent_item)
		else
			local bm_count = BookmarksCount()
			if bm_count < 2 then
				tree_bookmarks:tree_remove_item(parent_item)
			else
				local item_to_remove = tree_bookmarks:tree_get_item(GetLineText(line), parent_item)
                if item_to_remove then
                    tree_bookmarks:tree_remove_item(item_to_remove)
                end
			end
		end
	end

	AddEventHandler("OnSendEditor", function(id_msg, wp, lp)
		if id_msg == SCI_MARKERADD then -- wp = line_number, lp = marker_type
				if lp == 1 then Bookmark_BeforeAdd(wp) end
		elseif id_msg == SCI_MARKERDELETE then -- wp = line_number, lp = marker_type
				if lp == 1 then Bookmark_BeforeDelete(wp) end
		elseif id_msg == SCI_MARKERDELETEALL then -- wp = marker_type
			if wp == 1 then Bookmark_BeforeDelete() end
		end
	end)
	----------------------------------------------------------
	-- Go to function definition
	----------------------------------------------------------

	-- По имени функции находим строку с ее объявлением (инфа берется из table_functions)
	local function Func2Line(funcname)
		if not next(table_functions) then Functions_GetNames() end
        for i = 1, #table_functions do
            -- if funcname == table_functions[i][1] then
            if table_functions[i][1]:find('%W*'..funcname..'$')then
                return table_functions[i][2]
            end
        end
	end

	-- Переход на строку с объявлением функции
	local function JumpToFuncDefinition()
		local funcname = GetCurrentWord()
		local line = Func2Line(funcname)
		if line then
			_backjumppos = editor.CurrentPos
			editor:GotoLine(line)
			return true -- обрываем дальнейшую обработку OnDoubleClick (выделение слова и пр.)
		end
	end

	local function JumpBack()
		if _backjumppos then
			editor:GotoPos(_backjumppos)
			_backjumppos = nil
		end
	end

	AddEventHandler("OnDoubleClick", function(shift, ctrl, alt)
		-- AddEventHandler("OnClick", function(shift, ctrl, alt) end)
		if shift then return JumpToFuncDefinition() end
	end)

	AddEventHandler("OnKey", function(key, shift, ctrl, alt, char)
		if editor.Focus and ctrl then
			if key == 188 then -- '<'
				JumpBack()
			elseif key == 190 then -- '>'
				JumpToFuncDefinition()
			end
		end
	end)
	-------------------------

	local function OnSwitch()
		if tab1:bounds() then -- visible Funk/Bmk
			Functions_GetNames()
			Functions_ListFILL()
		end
	end
	
	AddEventHandler("OnSwitchFile", OnSwitch)
	AddEventHandler("OnOpen", OnSwitch)
	AddEventHandler("OnSave", OnSwitch)
	
	-- очищаем список после закрытия последнего файла
	AddEventHandler("OnClose", function(fn)
		if tonumber(props['BuffersCount']) == 1 then
			AddEventHandler("OnUpdateUI", OnSwitch, true)
		end
	end)
	
    event('sb_tab_selected'):register(function(e, tab_id)
        if tab_id == 1 then OnSwitch() end
    end)

    -------------------------
	list_mnu = list_func:context_menu{
		L'Sort'..'|POPUPBEGIN',
		L'SortByOrder'..'|Functions_SortByOrder',
		L'SortByName'..'|Functions_SortByName',
		'POPUPEND',
		L'ToggleFlags'..'|Functions_ToggleFlags',
		L'ToggleParams'..'|Functions_ToggleParams',
	}

	UpdateListMenu()
	-------------------------

	tabs:add_tab(L'IDS_SB_Functions', tab1, props['ICO_LIST_OF_FUNCTIONS_PROCEDURES']) -- caption, wnd, icon_index
	return tab1
end
