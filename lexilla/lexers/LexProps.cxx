// Scintilla source code edit control
/** @file LexProps.cxx
 ** Lexer for properties files.
 **/
 // Copyright 1998-2001 by Neil Hodgson <neilh@scintilla.org>
 // The License.txt file describes the conditions under which this software may be distributed.

#include <cstdlib>
#include <cassert>

#include <string>
#include <string_view>
#include <map>

#include "ILexer.h"
#include "Scintilla.h"
#include "SciLexer.h"

#include "WordList.h"
#include "LexAccessor.h"
#include "Accessor.h"
#include "CharacterSet.h"
#include "LexerModule.h"
#include "OptionSet.h"
#include "DefaultLexer.h"

using namespace Scintilla;
using namespace Lexilla;

#ifdef RB_PKW
#include <algorithm>
#endif // RB_PKW

namespace {

	// Options used for LexerProps
	struct OptionsProps {
		bool allowInitialSpaces = true;
		bool fold = false;
		bool foldCompact = true;
	};

	const char* const emptyWordListDesc[] = {
		nullptr
	};

	struct OptionSetProps : public OptionSet<OptionsProps> {
		OptionSetProps() {
			DefineProperty("lexer.props.allow.initial.spaces", &OptionsProps::allowInitialSpaces,
				"For properties files, set to 0 to style all lines that start with whitespace in the default style. "
				"This is not suitable for SciTE .properties files which use indentation for flow control but "
				"can be used for RFC2822 text where indentation is used for continuation lines."
			);

			DefineProperty("fold", &OptionsProps::fold);
			DefineProperty("fold.compact", &OptionsProps::foldCompact);
		}
	};

	const LexicalClass lexicalClasses[] = {
		// Lexer props SCLEX_PROPERTIES SCE_PROPS_
		0, "SCE_PROPS_DEFAULT", "default", "Default",
		1, "SCE_PROPS_COMMENT", "comment", "Comment",
		2, "SCE_PROPS_SECTION", "keyword", "Section",
		3, "SCE_PROPS_ASSIGNMENT", "operator", "Assignment operator",
		4, "SCE_PROPS_DEFVAL", "literal string", "Default value (@)",
		5, "SCE_PROPS_KEY", "identifier", "Key",
	};

	class LexerProps : public DefaultLexer {
#ifdef RB_PKS
		WordList keywordsSet0;
		WordList keywordsSet1;
		WordList keywordsSet2;
		WordList keywordsSet3;
#endif // RB_PKS
		OptionsProps options;
		OptionSetProps osProps;
	public:
		LexerProps() :
			DefaultLexer("props", SCLEX_PROPERTIES, lexicalClasses, std::size(lexicalClasses)) {
			SetOptionSet(&osProps);
		}

		Sci_Position SCI_METHOD PropertySet(const char* key, const char* val) override;

#ifdef RB_PCF
		char ColouriseLine(const std::string& lineBuffer, Sci_PositionU startLine, Sci_PositionU endPos, LexAccessor& styler) const;
#else
		void ColouriseLine(const std::string& lineBuffer, Sci_PositionU startLine, Sci_PositionU endPos, LexAccessor& styler) const;
#endif // RB_PCF

#ifdef RB_PKS
		Sci_Position SCI_METHOD WordListSet(int n, const char* wl) override;
#endif // RB_PKS

		void SCI_METHOD Lex(Sci_PositionU startPos, Sci_Position length, int initStyle, IDocument* pAccess) override;
		void SCI_METHOD Fold(Sci_PositionU startPos, Sci_Position length, int initStyle, IDocument* pAccess) override;

		static ILexer5* LexerFactoryProps() {
			return new LexerProps();
		}
	};

	constexpr bool isAssignChar(char ch) noexcept {
		return (ch == '=') || (ch == ':');
	}

	Sci_Position SCI_METHOD LexerProps::PropertySet(const char* key, const char* val) {
		if (osProps.PropertySet(&options, key, val)) {
			return 0;
		}
		return -1;
	}

#ifdef RB_PKS
	Sci_Position SCI_METHOD LexerProps::WordListSet(int n, const char* wl) {
		WordList* wordListN = nullptr;
		switch (n) {
		case 0:
			wordListN = &keywordsSet0;
			break;
		case 1:
			wordListN = &keywordsSet1;
			break;
		case 2:
			wordListN = &keywordsSet2;
			break;
		case 3:
			wordListN = &keywordsSet3;
			break;
		default:
			break;
		}
		Sci_Position firstModification = -1;
		if (wordListN && wordListN->Set(wl)) {
			firstModification = 0;
		}
		return firstModification;
	}
#endif // RB_PKS

#ifdef RB_PCF
	char LexerProps::ColouriseLine(
#else
	void LexerProps::ColouriseLine(
#endif // RB_PCF
		const std::string& lineBuffer,
		Sci_PositionU startLine,
		Sci_PositionU endPos,
		LexAccessor& styler) const {

		const Sci_PositionU lengthLine = lineBuffer.length();
		Sci_PositionU i = 0;
		if (options.allowInitialSpaces) {
			while ((i < lengthLine) && isspacechar(lineBuffer[i]))	// Skip initial spaces
				i++;
		}
		else {
			if (isspacechar(lineBuffer[i])) // don't allow initial spaces
				i = lengthLine;
		}

		if (i < lengthLine) {
#ifdef RB_PCF
			if ((lineBuffer[i] == '#' && (isspacechar(lineBuffer[i + 1]) || lineBuffer[i + 1] == '#' || lineBuffer[i + 1] == '~'))
				|| lineBuffer[i] == '!'
				|| lineBuffer[i] == ';') {
#else
			if (lineBuffer[i] == '#' || lineBuffer[i] == '!' || lineBuffer[i] == ';') {
#endif // RB_PCF
				styler.ColourTo(endPos, SCE_PROPS_COMMENT);
#ifdef RB_PCF
				return SCE_PROPS_COMMENT; //!-add-[PropsColouriseFix]
#endif // RB_PCF
			}
			else if (lineBuffer[i] == '[') {
				styler.ColourTo(endPos, SCE_PROPS_SECTION);
#ifdef RB_PCF
				return SCE_PROPS_SECTION; //!-add-[PropsColouriseFix]
#endif // RB_PCF
			}
			else if (lineBuffer[i] == '@') {
				styler.ColourTo(startLine + i, SCE_PROPS_DEFVAL);
				if (isAssignChar(lineBuffer[i++]))
					styler.ColourTo(startLine + i, SCE_PROPS_ASSIGNMENT);
				styler.ColourTo(endPos, SCE_PROPS_DEFAULT);

#ifdef RB_PKW
			}
			//!-start-[PropsKeywords]
			else if (constexpr const std::string_view spec_keyword[] = { "import ", "if ", "match " };
				std::ranges::any_of(spec_keyword, [&](const auto& s) {
					if (lineBuffer.starts_with(s)) {
						styler.ColourTo(startLine + s.size() - 2, SCE_PROPS_KEYWORD);
						styler.ColourTo(endPos, SCE_PROPS_DEFAULT);
						return true;
					}
					return false;
					})
				)
			{ // nope
			//!-end-[PropsKeywords]
#endif // RB_PKW

			}
			else {
				// Search for the '=' character
#ifndef RB_BUILD
				while ((i < lengthLine) && !isAssignChar(lineBuffer[i]))
#else
				while ((i < lengthLine) &&
					(lineBuffer[i] != '=') &&
					!((lineBuffer[i] == ':') && (i + 1 < lengthLine) && (lineBuffer[i + 1] != '='))
					)
#endif // !RB_BUILD
					i++;
				if ((i < lengthLine) && isAssignChar(lineBuffer[i])) {
#ifdef RB_PKS
					//!-start-[PropsKeysSets]
					if (i > 0) {
						int chAttr = SCE_PROPS_KEY;
						// remove trailing spaces
						int indent = 0;
						while ((i < lengthLine) && isspacechar(lineBuffer[i]))
						{
							indent++;
							i++;
						}
						int len = 0, fin = 0;
						if (keywordsSet0.InListPartly(lineBuffer.c_str(), '~', len, fin)) {
							chAttr = SCE_PROPS_KEYSSET0;
						}
						else if (keywordsSet1.InListPartly(lineBuffer.c_str(), '~', len, fin)) {
							chAttr = SCE_PROPS_KEYSSET1;
						}
						else if (keywordsSet2.InListPartly(lineBuffer.c_str(), '~', len, fin)) {
							chAttr = SCE_PROPS_KEYSSET2;
						}
						else if (keywordsSet3.InListPartly(lineBuffer.c_str(), '~', len, fin)) {
							chAttr = SCE_PROPS_KEYSSET3;
						}
						styler.ColourTo(startLine + indent + len, chAttr);
						styler.ColourTo(startLine + i - 1 - fin, SCE_PROPS_KEY);
						styler.ColourTo(startLine + i - 1, chAttr);
					}
					//!-end-[PropsKeysSets]
#else
					styler.ColourTo(startLine + i - 1, SCE_PROPS_KEY);
#endif // RB_PKS
					styler.ColourTo(startLine + i, SCE_PROPS_ASSIGNMENT);

#ifdef RB_PKS
					constexpr std::string_view spec_names[] = { "star ", "scale ", "escape " };
					for (std::string_view sv(&lineBuffer[i + 1], lengthLine - i - 1); auto& name : spec_names)
					{
						if (auto _pos = sv.find(name); _pos != std::string_view::npos)
						{
							styler.ColourTo(startLine + i + _pos, SCE_PROPS_DEFAULT);
							styler.ColourTo(startLine + i + _pos + name.size(), SCE_PROPS_KEYWORD);
							break;
						}
					};
#endif // RB_PKS

					styler.ColourTo(endPos, SCE_PROPS_DEFAULT);
				}
				else {
					styler.ColourTo(endPos, SCE_PROPS_DEFAULT);
				}
			}
		}
		else {
			styler.ColourTo(endPos, SCE_PROPS_DEFAULT);
		}
#ifdef RB_PCF
		return SCE_PROPS_DEFAULT; //!-add-[PropsColouriseFix]
#endif // RB_PCF
	}

	void LexerProps::Lex(Sci_PositionU startPos, Sci_Position length, int /* initStyle */, IDocument* pAccess) {
		LexAccessor styler(pAccess);
		std::string lineBuffer;
		styler.StartAt(startPos);
		styler.StartSegment(startPos);

		const Sci_Position endPos = startPos + length;
		Sci_Position line = styler.GetLine(startPos);
		Sci_Position startOfLine = styler.LineStart(line);

#ifdef RB_PCF
		//!-start-[PropsColouriseFix]
		char style = SCE_PROPS_DEFAULT;
		bool continuation = false;
		if (startPos >= 3)
			continuation = styler.StyleAt(startPos - 2) != SCE_PROPS_COMMENT && ((styler[startPos - 2] == '\\')
				|| (styler[startPos - 3] == '\\' && styler[startPos - 2] == '\r'));
		//!-end-[PropsColouriseFix]
#endif // RB_PCF

		while (startOfLine < endPos) {
			const Sci_Position endLine = styler.LineStart(line + 1);
			styler.GetRange(startOfLine, endLine, lineBuffer);
#ifdef RB_PCF
			Sci_PositionU start = lineBuffer.find_first_of("#;!");
			bool bfindcomment = start != std::string::npos;
			while (bfindcomment && start)
				if (!isspacechar(lineBuffer[--start])) bfindcomment = false;
			if (bfindcomment) // comment detected
				// colorize line with comment and skip check continuation
				style = ColouriseLine(lineBuffer, startOfLine, endLine - 1, styler);
			else
			{
				if (continuation)
					styler.ColourTo(endLine - 1, SCE_PROPS_DEFAULT);
				else
					style = ColouriseLine(lineBuffer, startOfLine, endLine - 1, styler);

				// test: is next a continuation of line
				std::string_view sv = lineBuffer;
				while (!sv.empty() && isspacechar(sv.back())) sv.remove_suffix(1);
				continuation = (style != SCE_PROPS_COMMENT) && sv.ends_with('\\');
					
					//&& (len > 2) && (
					//(lineBuffer[len - 2] == '\\') || // '\\\r'  or '\\\n'
					//(lineBuffer[len - 3] == '\\' && lineBuffer[len - 2] == '\r')); // '\\\r\n'
			}
#else
			ColouriseLine(lineBuffer, startOfLine, endLine - 1, styler);
#endif
			line++;
			startOfLine = endLine;
		}

		styler.Flush();
	}

	// adaption by ksc, using the "} else {" trick of 1.53
	// 030721
	void SCI_METHOD LexerProps::Fold(Sci_PositionU startPos, Sci_Position length, int /* initStyle */, IDocument* pAccess) {
		if (!options.fold)
			return;

		LexAccessor styler(pAccess);

		const Sci_PositionU endPos = startPos + length;
		int visibleChars = 0;
		Sci_Position lineCurrent = styler.GetLine(startPos);

		char chNext = styler[startPos];
		bool headerPoint = false;
		int levelPrevious = (lineCurrent > 0) ? styler.LevelAt(lineCurrent - 1) : SC_FOLDLEVELBASE;

		for (Sci_PositionU i = startPos; i < endPos; i++) {
			const char ch = chNext;
			chNext = styler[i + 1];

			const int style = styler.StyleIndexAt(i);
			const bool atEOL = (ch == '\r' && chNext != '\n') || (ch == '\n');

			if (style == SCE_PROPS_SECTION) {
				headerPoint = true;
			}

			if (atEOL) {
				int lev = levelPrevious & SC_FOLDLEVELNUMBERMASK;
				if (headerPoint) {
					lev = SC_FOLDLEVELBASE | SC_FOLDLEVELHEADERFLAG;
					if (levelPrevious & SC_FOLDLEVELHEADERFLAG) {
						// previous section is empty
						styler.SetLevel(lineCurrent - 1, SC_FOLDLEVELBASE);
					}
				}
				else if (levelPrevious & SC_FOLDLEVELHEADERFLAG) {
					lev += 1;
				}

				if (visibleChars == 0 && options.foldCompact)
					lev |= SC_FOLDLEVELWHITEFLAG;
				if (lev != styler.LevelAt(lineCurrent)) {
					styler.SetLevel(lineCurrent, lev);
				}

				lineCurrent++;
				visibleChars = 0;
				headerPoint = false;
				levelPrevious = lev;
			}
			if (!isspacechar(ch))
				visibleChars++;
		}

		int level = levelPrevious & SC_FOLDLEVELNUMBERMASK;
		if (levelPrevious & SC_FOLDLEVELHEADERFLAG) {
			level += 1;
		}
		const int flagsNext = styler.LevelAt(lineCurrent);
		styler.SetLevel(lineCurrent, level | (flagsNext & ~SC_FOLDLEVELNUMBERMASK));
	}

}

extern const LexerModule lmProps(SCLEX_PROPERTIES, LexerProps::LexerFactoryProps, "props", emptyWordListDesc);
