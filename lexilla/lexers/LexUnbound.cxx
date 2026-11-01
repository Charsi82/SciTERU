// Scintilla source code edit control
/** @file LexUnbound.cxx
 ** Lexer for Unbound2 language.
 **/
 // Copyright 2026 by Charsi <charsi2011@gmail.com>
 // The License.txt file describes the conditions under which this software may be distributed.

#include <cassert>
#include <string>
#include <map>
#include <algorithm>

#include "ILexer.h"
#include "Scintilla.h"
#include "SciLexer.h"

#include "WordList.h"
#include "LexAccessor.h"
#include "Accessor.h"
#include "StyleContext.h"
#include "CharacterSet.h"
#include "LexerModule.h"
#include "OptionSet.h"
#include "DefaultLexer.h"

using namespace Scintilla;
using namespace Lexilla;

namespace {
	// Use an unnamed namespace to protect the functions and classes from name conflicts

	constexpr bool IsAWordChar(int ch) noexcept {
		return (ch < 0x80) && isalnum(ch);
	}

	bool IsCommentLine(Sci_Position line, LexAccessor& styler) {
		Sci_Position pos = styler.LineStart(line);
		Sci_Position eol_pos = styler.LineStart(line + 1) - 1;
		for (Sci_Position i = pos; i < eol_pos; i++) {
			char ch = styler[i];
			int style = styler.StyleAt(i);
			if (ch == '#' && style == SCE_UB_COMMENTLINE)
				return true;
			else if (!IsASpaceOrTab(ch))
				return false;
		}
		return false;
	}

	// Options used for LexerUnbound
	struct OptionsUnbound {
		bool fold = false;
		bool foldCompact = true;
		bool foldComment = true;
	};

	const char* const unboundWordListDesc[] = {
		"top level methods",
		"props",
		"data types",
		"false true null literals",
		nullptr
	};

	struct OptionSetUnbound : public OptionSet<OptionsUnbound> {
		OptionSetUnbound() {
			DefineProperty("fold", &OptionsUnbound::fold);
			DefineProperty("fold.compact", &OptionsUnbound::foldCompact);
			DefineProperty("fold.comment", &OptionsUnbound::foldComment);
			DefineWordListSets(unboundWordListDesc);
		}
	};

	LexicalClass lexicalClasses[] = {
		// Lexer UNBOUND SCLEX_UB SCE_UB_:
		0, "SCE_UB_DEFAULT", "default", "White space",
		1, "SCE_UB_COMMENTLINE", "comment line", "Comment: #",
		2, "SCE_UB_NUMBER", "literal numeric", "Number",
		3, "SCE_UB_STRING", "literal string", "Double or single quoted string",
		4, "SCE_UB_OPERATOR", "operator", "Operator",
		5, "SCE_UB_IDENTIFIER", "identifier", "Identifiers",
		6, "SCE_UB_CONTROLLERS", "identifier", "$Controllers",
		7, "SCE_UB_KW_TYPE", "keyword", "Global types",
		8, "SCE_UB_KW_PRIMARY", "keyword", "Primary keywords",
		9, "SCE_UB_KW_SECONDARY", "keyword", "Secondary keywords",
		10, "SCE_UB_KW_TERTIARY", "keyword", "Tertiary keywords",
	};

	class LexerUnbound : public DefaultLexer {
		WordList keywordsPrimary;
		WordList keywordsSecondary;
		WordList keywordsTertiary;
		WordList keywordsTypes;
		OptionsUnbound options;
		OptionSetUnbound osUnbound;
	public:
		LexerUnbound(const char* languageName_, int language_) :
			DefaultLexer(languageName_, language_, lexicalClasses, std::size(lexicalClasses)) {}
		// Deleted so LexerUnbound objects can not be copied.
		LexerUnbound(const LexerUnbound&) = delete;
		LexerUnbound(LexerUnbound&&) = delete;
		void operator=(const LexerUnbound&) = delete;
		void operator=(LexerUnbound&&) = delete;
		~LexerUnbound() override = default;

		void SCI_METHOD Release() override {
			delete this;
		}
		int SCI_METHOD Version() const override {
			return lvRelease5;
		}
		const char* SCI_METHOD PropertyNames() override {
			return osUnbound.PropertyNames();
		}
		int SCI_METHOD PropertyType(const char* name) override {
			return osUnbound.PropertyType(name);
		}
		const char* SCI_METHOD DescribeProperty(const char* name) override {
			return osUnbound.DescribeProperty(name);
		}
		Sci_Position SCI_METHOD PropertySet(const char* key, const char* val) override;
		const char* SCI_METHOD PropertyGet(const char* key) override {
			return osUnbound.PropertyGet(key);
		}
		const char* SCI_METHOD DescribeWordListSets() override {
			return osUnbound.DescribeWordListSets();
		}
		Sci_Position SCI_METHOD WordListSet(int n, const char* wl) override;

		void SCI_METHOD Lex(Sci_PositionU startPos, Sci_Position length, int initStyle, IDocument* pAccess) override;
		void SCI_METHOD Fold(Sci_PositionU startPos, Sci_Position length, int initStyle, IDocument* pAccess) override;

		void* SCI_METHOD PrivateCall(int, void*) override {
			return nullptr;
		}

		//void BacktrackToStart(const LexAccessor &styler, int stateMask, Sci_PositionU &startPos, Sci_Position &lengthDoc, int &initStyle);
		//Sci_PositionU LookbackNonWhite(LexAccessor &styler, Sci_PositionU startPos, int &chPrevNonWhite, int &stylePrevNonWhite);

		static ILexer5* LexerFactoryUnbound() {
			return new LexerUnbound("unbound", SCLEX_UNBOUND);
		}
	};

	Sci_Position SCI_METHOD LexerUnbound::PropertySet(const char* key, const char* val) {
		if (osUnbound.PropertySet(&options, key, val)) {
			return 0;
		}
		return -1;
	}

	Sci_Position SCI_METHOD LexerUnbound::WordListSet(int n, const char* wl) {
		WordList* wordListN = nullptr;
		switch (n) {
		case 0:
			wordListN = &keywordsPrimary;
			break;
		case 1:
			wordListN = &keywordsSecondary;
			break;
		case 2:
			wordListN = &keywordsTertiary;
			break;
		case 3:
			wordListN = &keywordsTypes;
			break;
		default:
			break;
		}
		Sci_Position firstModification = -1;
		if (wordListN && wordListN->Set(wl, false)) {
			firstModification = 0;
		}
		return firstModification;
	}

	void LexerUnbound::Lex(Sci_PositionU startPos, Sci_Position length, int initStyle, IDocument* pAccess) {
		LexAccessor styler(pAccess);

		const CharacterSet setWordStart(CharacterSet::setAlpha, "_$", 0x80, true);
		const CharacterSet setWord(CharacterSet::setAlphaNum, "_", 0x80, true);
		const CharacterSet setNumber(CharacterSet::setDigits);
		const CharacterSet setHexNumber(CharacterSet::setDigits, "abcdefABCDEF");
		const CharacterSet setOperator(CharacterSet::setNone, ":=[]{}(),");

		// To terminate SCE_PAS_MULTILINESTRING, need to know number of quotes at start so retreat to starting line. 
		if ((initStyle == SCE_UB_STRING) && (startPos > 0)) {
			const Sci_Position endPos = startPos + length;
			// Look for line start not in SCE_PAS_MULTILINESTRING
			Sci_Position line = std::max<Sci_Position>(styler.GetLine(startPos) - 1, 0);
			while ((line > 0) && (styler.StyleIndexAt(styler.LineStart(line)) == SCE_UB_STRING)) {
				line--;
			}
			startPos = styler.LineStart(line);
			length = endPos - startPos;
			initStyle = (startPos == 0) ? SCE_UB_DEFAULT : styler.StyleIndexAt(startPos - 1);
		}

		enum LinestateMode :int
		{
			no_string, // no continuation
			sq_string, // single quoted string
			dq_string, // double quoted string
		};
		int curLineState = no_string;

		StyleContext sc(startPos, length, initStyle, styler);
		if (sc.currentLine > 0) {
			curLineState = styler.GetLineState(sc.currentLine - 1);
		}

		for (; sc.More(); sc.Forward()) {

			// Determine if the current state should terminate.
			switch (sc.state) {
			case SCE_UB_OPERATOR:
				sc.SetState(SCE_UB_DEFAULT);
				break;

			case SCE_UB_COMMENTLINE:
				if (sc.atLineStart)
				{
					if (curLineState == no_string)
						sc.SetState(SCE_UB_DEFAULT);
					else
						sc.SetState(SCE_UB_STRING);
				}
				break;

			case SCE_UB_STRING:
				if (sc.ch == '#')
					sc.SetState(SCE_UB_COMMENTLINE);
				else if (curLineState == sq_string && sc.ch == '\'')
				{
					sc.ForwardSetState(SCE_UB_DEFAULT);
					curLineState = no_string;
				}
				else if (curLineState == dq_string && sc.ch == '"')
				{
					sc.ForwardSetState(SCE_UB_DEFAULT);
					curLineState = no_string;
				}
				break;

			case SCE_UB_ELEMETNAME:
				if (!setWord.Contains(sc.ch))
					sc.SetState(SCE_UB_DEFAULT);
				break;

			case SCE_UB_HEXNUMBER:
				if (!setHexNumber.Contains(sc.ch))
				{
					sc.ChangeState(SCE_UB_NUMBER);
					sc.SetState(SCE_UB_DEFAULT);
				}
				break;

			case SCE_UB_NUMBER:
				if (!setNumber.Contains(sc.ch) && (sc.ch != '.'))
					sc.SetState(SCE_UB_DEFAULT);
				break;

			case SCE_UB_IDENTIFIER:
				if (!setWord.Contains(sc.ch)) {
					char s[64]{};
					sc.GetCurrent(s, sizeof(s));
					if (keywordsTypes.InList(s)) {
						sc.ChangeState(SCE_UB_TYPE);
					}
					else if (keywordsPrimary.InList(s)) {
						sc.ChangeState(SCE_UB_KW_PRIMARY);
					}
					else if (keywordsSecondary.InList(s)) {
						sc.ChangeState(SCE_UB_KW_SECONDARY);
					}
					else if (keywordsTertiary.InList(s)) {
						sc.ChangeState(SCE_UB_KW_TERTIARY);
					}
					sc.SetState(SCE_UB_DEFAULT);
				}
				break;

			default:	  // Only SCE_UB_DEFAULT missing from cases
				break;
			}
			// Determine if a new state should be entered.
			if (sc.state == SCE_UB_DEFAULT) {
				if (setOperator.Contains(sc.ch))
					sc.SetState(SCE_UB_OPERATOR);
				else if (sc.ch == '#') {
					sc.SetState(SCE_UB_COMMENTLINE);
				}
				else if (sc.ch == '\'' || sc.ch == '"') {
					sc.SetState(SCE_UB_STRING);
					curLineState = (sc.ch == '\'') ? sq_string : dq_string;
				}
				else if (sc.Match('0', 'x') && setHexNumber.Contains(sc.GetRelativeChar(2)))
				{
					sc.SetState(SCE_UB_HEXNUMBER);
					sc.Forward(2);
				}
				else if (setNumber.Contains(sc.ch) ||
					(sc.ch == '-' && setNumber.Contains(sc.chNext)))
				{
					sc.SetState(SCE_UB_NUMBER);
				}
				else if (setWordStart.Contains(sc.ch))
				{
					if (constexpr const std::string_view _keywords[] = 
						{
							"element ", "css ", "class ", "controller ", "macro ",
							"constant ", "animation ", "layout ", " struct ", "extends "
						};
						std::ranges::any_of(_keywords, [&styler, &sc](const auto& el)
							{ return styler.GetRange(sc.currentPos - el.size(), sc.currentPos) == el; }
						))
					{
						sc.SetState(SCE_UB_ELEMETNAME);
					}
					else
					{
						sc.SetState(SCE_UB_IDENTIFIER);
					}
				}
			}

			if (sc.atLineEnd) {
				// Update the line state, so it can be seen by next line
				styler.SetLineState(sc.currentLine, curLineState);
			}
		}

		sc.Complete();
	}

	void SCI_METHOD LexerUnbound::Fold(Sci_PositionU startPos, Sci_Position length, int, Scintilla::IDocument* pAccess)
	{
		if (!options.fold) return;

		LexAccessor styler(pAccess);

		Sci_PositionU endPos = startPos + length;
		int visibleChars = 0;
		Sci_Position lineCurrent = styler.GetLine(startPos);

		// Backtrack to previous line in case need to fix its fold status
		if (startPos > 0) {
			if (lineCurrent > 0) {
				lineCurrent--;
				startPos = styler.LineStart(lineCurrent);
			}
		}

		int levelPrev = SC_FOLDLEVELBASE;
		if (lineCurrent > 0)
			levelPrev = FoldLevelStart(styler.LevelAt(lineCurrent - 1));
		int levelCurrent = levelPrev;
		char chNext = styler[startPos];
		char chPrev = styler.SafeGetCharAt(startPos - 1);
		int styleNext = styler.StyleAt(startPos);
		for (Sci_PositionU i = startPos; i < endPos; i++) {
			char ch = chNext;
			chNext = styler.SafeGetCharAt(i + 1);
			int style = styleNext;
			styleNext = styler.StyleAt(i + 1);
			//int stylePrevCh = (i) ? styler.StyleAt(i - 1) : SCE_UB_DEFAULT;
			bool atEOL = (ch == '\r' && chNext != '\n') || (ch == '\n');
			//bool atLineStart = ((chPrev == '\r') || (chPrev == '\n')) || i == 0;

			if (style == SCE_UB_OPERATOR) {
				if (AnyOf(ch, '(', '[', '{')) {
					levelCurrent++;
				}
				else if (AnyOf(ch, ')', ']', '}')) {
					levelCurrent--;
				}
			}

			if (atEOL) {
			
				// Comment folding
				if (options.foldComment && IsCommentLine(lineCurrent, styler)) {
					if (!IsCommentLine(lineCurrent - 1, styler)
						&& IsCommentLine(lineCurrent + 1, styler))
						levelCurrent++;
					else if (IsCommentLine(lineCurrent - 1, styler)
						&& !IsCommentLine(lineCurrent + 1, styler))
						levelCurrent--;
				}

				int lev = levelPrev;
				lev |= levelCurrent << FoldLevelShift;
				lev |= FoldLevelFlags(levelPrev, levelCurrent, visibleChars == 0 && options.foldCompact, visibleChars > 0);
				styler.SetLevelIfDifferent(lineCurrent, lev);
				lineCurrent++;
				levelPrev = levelCurrent;
				visibleChars = 0;
			}
			if (!isspacechar(ch))
				visibleChars++;
			chPrev = ch;
		}
		// Fill in the real level of the next line, keeping the current flags as they will be filled in later
		const int flagsNext = styler.LevelAt(lineCurrent) & ~SC_FOLDLEVELNUMBERMASK;
		styler.SetLevel(lineCurrent, levelPrev | flagsNext);
	}

}  // unnamed namespace end

extern const LexerModule lmUnbound(SCLEX_UNBOUND, LexerUnbound::LexerFactoryUnbound, "unbound", unboundWordListDesc);
