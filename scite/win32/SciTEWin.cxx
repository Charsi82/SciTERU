// SciTE - Scintilla based Text Editor
/** @file SciTEWin.cxx
 ** Main code for the Windows version of the editor.
 **/
// Copyright 1998-2003 by Neil Hodgson <neilh@scintilla.org>
// The License.txt file describes the conditions under which this software may be distributed.

#include <cstdlib>
#include <cassert>

#include <new>
#include <compare>
#include <tuple>
#include <string>
#include <string_view>
#include <vector>
#include <array>
#include <deque>
#include <map>
#include <set>
#include <optional>
#include <algorithm>
#include <ranges>
#include <iterator>
#include <memory>
#include <chrono>
#include <sstream>
#include <iomanip>
#include <atomic>
#include <mutex>

#define NOMINMAX 1
#include <windows.h>
#include <commctrl.h>
#include <richedit.h>
#include <windowsx.h>
#include <shlobj.h>
#include <Htmlhelp.h>

#include "SciTEWin.h"

#include "DLLFunction.h"
#include "WinBasics.h"

#ifndef NO_EXTENSIONS
#include "MultiplexExtension.h"

#ifndef NO_FILER
#include "DirectorExtension.h"
#endif

#ifndef NO_LUA
#include "LuaExtension.h"
#endif

#endif

#ifdef RB_BUILD
const GUI::gui_char appName[] = GUI_TEXT("SciTE");
#else
#ifdef STATIC_BUILD
const GUI::gui_char appName[] = GUI_TEXT("Sc1");
#else
const GUI::gui_char appName[] = GUI_TEXT("SciTE");
#endif
#endif // RB_BUILD

#ifdef RB_TABTOP
extern int toptab_h;
extern COLORREF toptab_clr;
#endif // RB_TABTOP

namespace {

#if !defined(STATIC_BUILD)
const GUI::gui_char scintillaName[] = GUI_TEXT("Scintilla.DLL");
#endif

#ifdef RB_DOY
#define XMAS_JOKE_DAY 354
#endif // RB_DOY

GUI::gui_string GetErrorMessage(DWORD nRet) {
	LPWSTR lpMsgBuf = nullptr;
	if (::FormatMessage(
				FORMAT_MESSAGE_ALLOCATE_BUFFER |
				FORMAT_MESSAGE_FROM_SYSTEM |
				FORMAT_MESSAGE_IGNORE_INSERTS,
				nullptr,
				nRet,
				MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),   // Default language
				reinterpret_cast<LPWSTR>(&lpMsgBuf),
				0,
				nullptr
			) != 0) {
		GUI::gui_string s= lpMsgBuf;
		::LocalFree(lpMsgBuf);
		return s;
	}
	return {};
}

constexpr int shiftModifiers = 16;

}

#ifdef RB_GAP
//!-add-[GetApplicationProps]
PropSetFile* SciTEBase::GetProps()
{
	SciTEBase* pBase = SciTEWin::app;
	if (pBase) return &(pBase->props);
	return nullptr;
}
#endif // RB_GAP

long SciTEKeys::ParseKeyCode(std::string_view mnemonic) {
	std::string sKey(mnemonic);

	SA::KeyMod modsInKey = SA::KeyMod::Norm;
	if (RemoveStringOnce(sKey, "Ctrl+"))
		modsInKey = SA::KeyMod::Ctrl;
	if (RemoveStringOnce(sKey, "Shift+"))
		modsInKey = modsInKey | SA::KeyMod::Shift;
	if (RemoveStringOnce(sKey, "Alt+"))
		modsInKey = modsInKey | SA::KeyMod::Alt;

	int keyval = -1;

	if (sKey.length() == 1) {
#ifdef RB_ENKEY
		//!-start-[English_KeyCode]
		keyval = VkKeyScan(sKey.at(0));
		if (keyval == -1)
		{
			if (sKey.at(0) >= 'A' && sKey.at(0) <= 'Z')
				keyval = sKey.at(0);
		}
		else
			keyval &= 0xFF;
		//!-end-[English_KeyCode]
#else
		keyval = VkKeyScan(sKey.at(0)) & 0xFF;
#endif // RB_ENKEY
	} else if (sKey.length() > 1) {
		if ((sKey.at(0) == 'F') && (IsADigit(sKey.at(1)))) {
			sKey.erase(0, 1);
			const int fkeyNum = IntegerFromString(sKey, 0);
			constexpr int functionKeys = 12;
			if (fkeyNum >= 1 && fkeyNum <= functionKeys)
				keyval = fkeyNum - 1 + VK_F1;
		} else if ((sKey.at(0) == 'V') && (IsADigit(sKey.at(1)))) {
			sKey.erase(0, 1);
			const int vkey = IntegerFromString(sKey, 0);
			if (vkey > 0 && vkey <= 0x7FFF)
				keyval = vkey;
		} else if (sKey.starts_with("Keypad")) {
			sKey.erase(0, strlen("Keypad"));
			if (!sKey.empty() && IsADigit(sKey[0])) {
				const int keyNum = IntegerFromString(sKey, -1);
				constexpr int kpDigits = 10;
				if (keyNum >= 0 && keyNum < kpDigits)
					keyval = keyNum + VK_NUMPAD0;
			} else if (sKey == "Plus") {
				keyval = VK_ADD;
			} else if (sKey == "Minus") {
				keyval = VK_SUBTRACT;
			} else if (sKey == "Decimal") {
				keyval = VK_DECIMAL;
			} else if (sKey == "Divide") {
				keyval = VK_DIVIDE;
			} else if (sKey == "Multiply") {
				keyval = VK_MULTIPLY;
			}

#ifdef RB_USCNUM
		}
		else if (sKey.starts_with("Num")) {
			sKey.erase(0, strlen("Num"));
			if (sKey[0] == ' ') sKey.erase(0, 1);
			if ((sKey.length() > 0) && IsADigit(sKey.at(0))) {
				const int keyNum = atoi(sKey.c_str());
				if (keyNum >= 0 && keyNum <= 9)
					keyval = keyNum + VK_NUMPAD0;
			}
			else if (sKey == "+") {
				keyval = VK_ADD;
			}
			else if (sKey == "-") {
				keyval = VK_SUBTRACT;
			}
			else if (sKey == ".") {
				keyval = VK_DECIMAL;
			}
			else if (sKey == "/") {
				keyval = VK_DIVIDE;
			}
			else if (sKey == "*") {
				keyval = VK_MULTIPLY;
			}
#endif // RB_USCNUM

		} else if (sKey == "Left") {
			keyval = VK_LEFT;
		} else if (sKey == "Right") {
			keyval = VK_RIGHT;
		} else if (sKey == "Up") {
			keyval = VK_UP;
		} else if (sKey == "Down") {
			keyval = VK_DOWN;
		} else if (sKey == "Insert") {
			keyval = VK_INSERT;
		} else if (sKey == "End") {
			keyval = VK_END;
		} else if (sKey == "Home") {
			keyval = VK_HOME;
		} else if (sKey == "Enter") {
			keyval = VK_RETURN;
		} else if (sKey == "Space") {
			keyval = VK_SPACE;
		} else if (sKey == "Tab") {
			keyval = VK_TAB;
		} else if (sKey == "Escape") {
			keyval = VK_ESCAPE;
		} else if (sKey == "Delete") {
			keyval = VK_DELETE;
		} else if (sKey == "PageUp") {
			keyval = VK_PRIOR;
		} else if (sKey == "PageDown") {
			keyval = VK_NEXT;
		} else if (sKey == "Win") {
			keyval = VK_LWIN;
		} else if (sKey == "Menu") {
			keyval = VK_APPS;
		} else if (sKey == "Backward") {
			keyval = VK_BROWSER_BACK;
		} else if (sKey == "Forward") {
			keyval = VK_BROWSER_FORWARD;
		}
	}

	return (keyval > 0) ? (keyval | (static_cast<int>(modsInKey)<<shiftModifiers)) : 0;
}

bool SciTEKeys::MatchKeyCode(long parsedKeyCode, int keyval, int modifiers) noexcept {
	return parsedKeyCode && !(0xFFFF0000 & (keyval | modifiers)) && (parsedKeyCode == (keyval | (modifiers<<shiftModifiers)));
}

HINSTANCE SciTEWin::hInstance {};
const WCHAR *SciTEWin::className = L"SciTEWindow";
const WCHAR *SciTEWin::classNameInternal = L"SciTEWindowContent";
SciTEWin *SciTEWin::app = nullptr;

namespace {

using SystemParametersInfoForDpiSig = BOOL (WINAPI *)(
	UINT  uiAction,
	UINT  uiParam,
	PVOID pvParam,
	UINT  fWinIni,
	UINT  dpi
);

SystemParametersInfoForDpiSig fnSystemParametersInfoForDpi;

// Using VerifyVersionInfo on Windows 10 will pretend its Windows 8
// but that is good enough for switching UI elements to flatter.
// The VersionHelpers.h functions can't be used as they aren't supported by GCC.

bool UIShouldBeFlat() noexcept {
	OSVERSIONINFOEX osvi = OSVERSIONINFOEX();
	osvi.dwOSVersionInfoSize = sizeof(OSVERSIONINFOEX);
	osvi.dwMajorVersion = 6;
	osvi.dwMinorVersion = 2;

	constexpr BYTE op = VER_GREATER_EQUAL;
	DWORDLONG dwlConditionMask = 0;
	VER_SET_CONDITION(dwlConditionMask, VER_MAJORVERSION, op);
	VER_SET_CONDITION(dwlConditionMask, VER_MINORVERSION, op);

	return VerifyVersionInfo(
		       &osvi,
		       VER_MAJORVERSION | VER_MINORVERSION |
		       VER_SERVICEPACKMAJOR | VER_SERVICEPACKMINOR,
		       dwlConditionMask);
}

constexpr int iconSizeSmall = 16;

HICON IconLoad(LPCWSTR name) noexcept {
	return reinterpret_cast<HICON>(::LoadImageW(::GetModuleHandle(nullptr), name, IMAGE_ICON,
		iconSizeSmall, iconSizeSmall, LR_DEFAULTSIZE));
}

}

SciTEWin::SciTEWin(Extension *ext) : SciTEBase(ext) {
	app = this;

	contents.SetSciTE(this);
	contents.SetLocalizer(&localiser);
	backgroundStrip.SetLocalizer(&localiser);
	searchStrip.SetLocalizer(&localiser);
	searchStrip.SetSearcher(this);
	findStrip.SetLocalizer(&localiser);
	findStrip.SetSearcher(this);
	replaceStrip.SetLocalizer(&localiser);
	replaceStrip.SetSearcher(this);
	filterStrip.SetLocalizer(&localiser);
	filterStrip.SetSearcher(this);

	flatterUI = UIShouldBeFlat();

	appearance = WindowsAppearance();

	cmdShow = 0;
	heightBar = 7;
	fontTabs = {};
	wFocus = {};

	winPlace = WINDOWPLACEMENT();
	winPlace.length = 0;
	rcWorkArea = RECT();

	openWhat[0] = '\0';
	tooltipText[0] = '\0';
	tbLarge = false;
	modalParameters = false;
	staticBuild = false;
	menuSource = 0;

	iconBusy = IconLoad(MAKEINTRESOURCEW(IDI_BUSY));

	hWriteSubProcess = {};
	subProcessGroupId = 0;

	pathAbbreviations = GetAbbrevPropertiesFileName();

	// System type properties are stored in the platform properties.
	propsPlatform.Set("PLAT_WIN", "1");
	propsPlatform.Set("PLAT_WINNT", "1");

	ReadEnvironment();

	SetScaleFactor(GetScaleFactor());

	ReadGlobalPropFile();

	if (props.GetInt("create.hidden.console")) {
		// Prevent a flashing console window whenever Lua calls os.execute or
		// io.popen by creating a hidden console to share.
		::AllocConsole();
		::ShowWindow(::GetConsoleWindow(), SW_HIDE);
	}

	tbLarge = props.GetInt("toolbar.large");
	/// Need to copy properties to variables before setting up window
	SetPropertiesInitial();
	ReadAbbrevPropFile();

	hDevMode = {};
	hDevNames = {};
	::ZeroMemory(&pagesetupMargin, sizeof(pagesetupMargin));

	hHH = {};
	hMM = {};
	uniqueInstance.Init(this);

	hAccTable = ::LoadAcceleratorsW(hInstance, L"ACCELS"); // md
#ifdef RB_UT
	hToolbarBitmap = {}; //!-add-[user.toolbar]
	oldToolbarBitmapID = {}; //!-add-[user.toolbar]
#endif // RB_UT

	cmdWorker.pSciTE = this;
}

SciTEWin::~SciTEWin() {
	for (Buffer &buffer : buffers.buffers) {
		// At this point, there should be no documents but sometimes there are
		// which may be due to asynchronous I/O.
		// To break in debugger to see any documents that still exist:
		//assert(!buffer.doc);
		buffer.doc.reset();
	}

	if (hDevMode)
		::GlobalFree(hDevMode);
	if (hDevNames)
		::GlobalFree(hDevNames);
	if (hHH)
		::FreeLibrary(hHH);
	if (hMM)
		::FreeLibrary(hMM);
	if (fontTabs)
		::DeleteObject(fontTabs);
	if (hAccTable)
		::DestroyAcceleratorTable(hAccTable);

	if (pTaskBar) {
		try {
			pTaskBar->Release();
		} catch (...) {
			// Won't happen but don't want to mark shutdown this as throwing
		}
		pTaskBar = nullptr;
	}
	if (iconBusy) {
		::DestroyIcon(iconBusy);
	}
	iconBusy = {};
}

uintptr_t SciTEWin::GetInstance() noexcept {
	return reinterpret_cast<uintptr_t>(hInstance);
}

void SciTEWin::Register(HINSTANCE hInstance_) noexcept {
	const WCHAR resourceName[] = L"SciTE";

	hInstance = hInstance_;

	WNDCLASS wndclass {};

	// Register the frame window
#ifdef RB_NODBCLK 	//!-change-[new_on_dbl_clk]
	wndclass.style = CS_DBLCLKS;
#else
	wndclass.style = 0;
#endif // RB_NODBCLK

	wndclass.lpfnWndProc = SciTEWin::TWndProc;
	wndclass.cbClsExtra = 0;
	wndclass.cbWndExtra = sizeof(SciTEWin *);
	wndclass.hInstance = hInstance;

#ifdef RB_DOY
	time_t seconds = time(NULL);
	tm* timeinfo = localtime(&seconds);
	if (timeinfo->tm_yday > XMAS_JOKE_DAY)
		wndclass.hIcon = ::LoadIcon(hInstance, L"SciTExmas");
	else
#endif // RB_DOY

	wndclass.hIcon = ::LoadIcon(hInstance, resourceName);
	wndclass.hCursor = {};
	wndclass.hbrBackground = {};
	wndclass.lpszMenuName = resourceName;
	wndclass.lpszClassName = className;
	if (!::RegisterClassW(&wndclass))
		exit(FALSE);

	// Register the window that holds the two Scintilla edit windows and the separator
	wndclass.lpfnWndProc = BaseWin::StWndProc;
	wndclass.lpszMenuName = nullptr;
	wndclass.lpszClassName = classNameInternal;
	if (!::RegisterClassW(&wndclass))
		exit(FALSE);
}

namespace {

int CodePageFromName(const std::string &encodingName) noexcept {
	struct Encoding {
		const char *name;
		int codePage;
	};
	const auto knownEncodings = std::to_array<Encoding>({
		{ "ascii", CP_UTF8 },
		{ "utf-8", CP_UTF8 },
		{ "latin1", 1252 },
		{ "latin2", 28592 },
		{ "big5", 950 },
		{ "gbk", 936 },
		{ "shift_jis", 932 },
		{ "euc-kr", 949 },
		{ "cyrillic", 1251 },
		{ "iso-8859-5", 28595 },
		{ "iso8859-11", 874 },
		{ "1250", 1250 },
		{ "windows-1251", 1251 },
	});
	for (const Encoding &enc : knownEncodings) {
		if (encodingName == enc.name) {
			return enc.codePage;
		}
	}
	return CP_UTF8;
}

std::string StringEncode(std::wstring_view wsv, int codePage) {
	if (wsv.empty()) {
		return {};
	}
	const int sLength = static_cast<int>(wsv.length());
	const int cchMulti = ::WideCharToMultiByte(codePage, 0, wsv.data(), sLength, nullptr, 0, nullptr, nullptr);
	std::string sMulti(cchMulti, 0);
	::WideCharToMultiByte(codePage, 0, wsv.data(), sLength, sMulti.data(), cchMulti, nullptr, nullptr);
	return sMulti;
}

std::wstring StringDecode(std::string_view sv, int codePage) {
	if (sv.empty()) {
		return {};
	}
	const int sLength = static_cast<int>(sv.length());
	const int cchWide = ::MultiByteToWideChar(codePage, 0, sv.data(), sLength, nullptr, 0);
	std::wstring sWide(cchWide, 0);
	::MultiByteToWideChar(codePage, 0, sv.data(), sLength, sWide.data(), cchWide);
	return sWide;
}

#ifndef RB_ENCODING //!-remove-[FixEncoding]
// Convert to UTF-8
std::string ConvertEncoding(std::string_view original, int codePage) {
	if (codePage == CP_UTF8) {
		return std::string(original);
	}
	GUI::gui_string sWide = StringDecode(original, codePage);
	return GUI::UTF8FromString(sWide);
}
#endif // !RB_ENCODING
}

#ifdef RB_ENCODING
int GetCodePageFromName(const std::string& encodingName) noexcept
{
	return CodePageFromName(encodingName);
}
#endif // RB_ENCODING

void SciTEWin::ReadLocalization() {
	SciTEBase::ReadLocalization();
	std::string encoding = localiser.GetString("translation.encoding");
	LowerCaseAZ(encoding);
	if (!encoding.empty()) {
		const int codePageNamed = CodePageFromName(encoding);
		const char *key = nullptr;
		const char *val = nullptr;
		// Get encoding
		bool more = localiser.GetFirst(key, val);
		while (more) {
#ifdef RB_ENCODING
			const std::string converted = GUI::ConvertToUTF8(val, codePageNamed);//!-change-[FixEncoding]
#else
			const std::string converted = ConvertEncoding(val, codePageNamed);
#endif // RB_ENCODING
			if (!converted.empty()) {
				localiser.Set(key, converted);
			}
			more = localiser.GetNext(key, val);
		}
	}
}

void SciTEWin::GetWindowPosition(int *left, int *top, int *width, int *height, int *maximize) {
	winPlace.length = sizeof(winPlace);
	::GetWindowPlacement(MainHWND(), &winPlace);

	*left = winPlace.rcNormalPosition.left;
	*top = winPlace.rcNormalPosition.top;
	*width =  winPlace.rcNormalPosition.right - winPlace.rcNormalPosition.left;
	*height = winPlace.rcNormalPosition.bottom - winPlace.rcNormalPosition.top;
	*maximize = (winPlace.showCmd == SW_MAXIMIZE) ? 1 : 0;
}

int SciTEWin::GetScaleFactor() noexcept {
	// Only called at startup, so just use the default for a DC
	GdiDC dcMeasure;
	constexpr int percent = 100;
	return ::GetDeviceCaps(dcMeasure.get(), LOGPIXELSY) * percent / USER_DEFAULT_SCREEN_DPI;
}

bool SciTEWin::SetScaleFactor(int scale) {
	const std::string sScale = StdStringFromInteger(scale);
	const std::string sCurrentScale = propsPlatform.GetString("ScaleFactor");
	if (sScale == sCurrentScale) {
		return false;
	}
	propsPlatform.Set("ScaleFactor", sScale);
	return true;
}

// Allow UTF-8 file names and command lines to be used in calls to io.open and io.popen in Lua scripts.
// The scite_lua_win.h header redirects fopen and _popen to these functions.

#ifndef RB_ENCODING
//!-remove-[EncodingToLua]
extern "C" {

	FILE *scite_lua_fopen(const char *filename, const char *mode) {
		GUI::gui_string sFilename = GUI::StringFromUTF8(filename);
		GUI::gui_string sMode = GUI::StringFromUTF8(mode);
		FILE *f = _wfopen(sFilename.c_str(), sMode.c_str());
		if (!f)
			// Fallback on narrow string in case already in CP_ACP
			f = fopen(filename, mode);
		return f;
	}

	FILE *scite_lua_popen(const char *filename, const char *mode) {
		GUI::gui_string sFilename = GUI::StringFromUTF8(filename);
		GUI::gui_string sMode = GUI::StringFromUTF8(mode);
		FILE *f = _wpopen(sFilename.c_str(), sMode.c_str());
		if (!f)
			// Fallback on narrow string in case already in CP_ACP
			f = _popen(filename, mode);
		return f;
	}

}
#endif // !RB_ENCODING

// Read properties resource into propsEmbed
// The embedded properties file is to allow distributions to be sure
// that they have a sensible default configuration even if the properties
// files are missing. Also allows a one file distribution of Sc1.EXE.
void SciTEWin::ReadEmbeddedProperties() {

	propsEmbed.Clear();

	HRSRC handProps = ::FindResourceW(hInstance, L"Embedded", L"Properties");
	if (handProps) {
		const DWORD size = ::SizeofResource(hInstance, handProps);
		HGLOBAL hmem = ::LoadResource(hInstance, handProps);
		if (hmem) {
			const void *pv = ::LockResource(hmem);
			if (pv) {
				propsEmbed.ReadFromMemory(std::string_view(static_cast<const char *>(pv), size),
					FilePath(), filter, nullptr, 0);
			}
		}
		::FreeResource(handProps);
	}
}

SystemAppearance SciTEWin::WindowsAppearance() noexcept {
	SystemAppearance currentAppearance{};

	std::optional<DWORD> useLight = RegistryGetDWORD(HKEY_CURRENT_USER,
		L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
		L"AppsUseLightTheme");
	if (useLight) {
		currentAppearance.dark = *useLight == 0;
	}

	HIGHCONTRAST info{};
	info.cbSize = sizeof(HIGHCONTRAST);
	const BOOL status = SystemParametersInfoW(SPI_GETHIGHCONTRAST, 0, &info, 0);
	if (status) {
		currentAppearance.highContrast = (info.dwFlags & HCF_HIGHCONTRASTON) != 0;
		if (currentAppearance.highContrast) {
			// With high contrast, AppsUseLightTheme not correct so examine system background colour
			const DWORD dwWindowColour = ::GetSysColor(COLOR_WINDOW);
			constexpr DWORD darkLast = 0x3F;
			currentAppearance.dark = dwWindowColour <= darkLast;
		}
	}

	return currentAppearance;
}

SystemAppearance SciTEWin::CurrentAppearance() const noexcept {
	return WindowsAppearance();
}

void SciTEWin::ReadPropertiesInitial() {
	SciTEBase::ReadPropertiesInitial();
	if (tabMultiLine) {	// Windows specific!
		const long wl = GetWindowStyle(HwndOf(wTabBar));
		::SetWindowLong(HwndOf(wTabBar), GWL_STYLE, wl | TCS_MULTILINE);
	}

#ifdef RB_USERSC
	// user shortcuts
	HMENU mainMenu = GetMenu(MainHWND());
	for (const auto& p : shortCutItemList)
	{
		int cmdID = GetMenuCommandAsInt(p.menuCommand);
		GUI::gui_char buff[256]{};
		MENUITEMINFO mii{};
		mii.cbSize = sizeof(MENUITEMINFO);
		mii.fMask = MIIM_DATA | MIIM_ID | MIIM_STRING;
		mii.dwTypeData = buff;
		mii.cch = 255;
		if (GetMenuItemInfo(mainMenu, cmdID, FALSE, &mii)) {
			std::string tmp = GUI::UTF8FromString(buff);
			size_t pos = tmp.find('\t');
			if (pos == std::string::npos)
				tmp.append("\t").append(p.menuKey);
			else if (tmp.find(p.menuKey, pos + 1) == std::string::npos)
				tmp.insert(pos + 1, p.menuKey + ", ");
			lstrcpy(buff, GUI::StringFromUTF8(tmp).data());
			SetMenuItemInfo(mainMenu, cmdID, FALSE, &mii);
		}
	}
#endif // RB_USERSC
}

void SciTEWin::ReadProperties() {
	SciTEBase::ReadProperties();
	if (flatterUI) {
		if (foldColour.empty() && foldHiliteColour.empty()) {
			constexpr SA::Colour lightMargin = ColourRGB(0xF7, 0xF7, 0xF7);
			CallChildren(SA::Message::SetFoldMarginColour, 1, lightMargin);
			CallChildren(SA::Message::SetFoldMarginHiColour, 1, lightMargin);
		}
	}
#ifdef RB_TABTOP
	toptab_h = std::clamp(props.GetInt("tabbar.top.height", 2), -4, 4);
	toptab_clr = ColourOfProperty(props, "tabbar.top.colour", ColourRGB(0xFA, 0xAA, 0x3C));
#endif // RB_TABTOP
}

namespace {

GUI::gui_string executableDirectory;

bool SetScitePath() noexcept {
	try {
		GUI::gui_char path[MAX_PATH + 1]{};
		if (::GetModuleFileNameW({}, path, MAX_PATH) == 0)
			return false;

		FilePath pathSciTE(path);
		// Convert potential 8.3 name segments to long name
		pathSciTE.FixName();
		// Remove the SciTE.exe
		executableDirectory = pathSciTE.Directory().AsText();
		return true;
	} catch (...) {
		return false;
	}
}

FilePath GetSciTEPath(const FilePath &home) {
	if (home.IsSet()) {
		return home;
	}
	return executableDirectory;
}

}

FilePath SciTEWin::GetDefaultDirectory() {
	const GUI::gui_char *home = _wgetenv(GUI_TEXT("SciTE_HOME"));
	return GetSciTEPath(home);
}

FilePath SciTEWin::GetSciteDefaultHome() {
	const GUI::gui_char *home = _wgetenv(GUI_TEXT("SciTE_HOME"));
	return GetSciTEPath(home);
}

FilePath SciTEWin::GetSciteUserHome() {
	// First looking for environment variable $SciTE_USERHOME
	// to set SciteUserHome. If not present we look for $SciTE_HOME
	// then defaulting to $USERPROFILE
	GUI::gui_char *home = _wgetenv(GUI_TEXT("SciTE_USERHOME"));

#ifdef RB_SUH
	//!-start-[scite.userhome]
	if (!home) {
		if (GUI::gui_string userhome = GUI::StringFromUTF8(props.GetExpandedString("scite.userhome")); !userhome.empty()) {
			return GetSciTEPath(userhome);
		}
	}
	//!-end-[scite.userhome]
#endif // RB_SUH

	if (!home) {
		home = _wgetenv(GUI_TEXT("SciTE_HOME"));
		if (!home) {
			home = _wgetenv(GUI_TEXT("USERPROFILE"));
		}
	}
	return GetSciTEPath(home);
}

// Help command lines contain topic!path
void SciTEWin::ExecuteOtherHelp(const char *cmd) {
	GUI::gui_string s = GUI::StringFromUTF8(cmd);
	const size_t pos = s.find_first_of('!');
	if (pos != GUI::gui_string::npos) {
		GUI::gui_string topic = s.substr(0, pos);
		GUI::gui_string path = s.substr(pos+1);
		::WinHelpW(MainHWND(),
			   path.c_str(),
			   HELP_KEY,
			   reinterpret_cast<ULONG_PTR>(topic.c_str()));
	}
}

// Help command lines contain topic!path
void SciTEWin::ExecuteHelp(const char *cmd) {
	using HelpFn = HWND(WINAPI *)(HWND, const wchar_t *, UINT, DWORD_PTR);
	if (!hHH)
		hHH = ::LoadLibraryW(L"HHCTRL.OCX");

	if (hHH) {
		GUI::gui_string s = GUI::StringFromUTF8(cmd);
		const size_t pos = s.find_first_of('!');
		if (pos != GUI::gui_string::npos) {
			GUI::gui_string topic = s.substr(0, pos);
			GUI::gui_string path = s.substr(pos + 1);
			HelpFn fnHHW = DLLFunction<HelpFn>(hHH, "HtmlHelpW");
			if (fnHHW) {
				HH_AKLINK ak{};
				ak.cbStruct = sizeof(ak);
				ak.pszKeywords = topic.c_str();
				ak.fIndexOnFail = TRUE;
				fnHHW({},
				      path.c_str(),
				      HH_KEYWORD_LOOKUP,
				      reinterpret_cast<DWORD_PTR>(&ak)
				     );
			}
		}
	}
}

void SciTEWin::CopyAsRTF() {
	const SA::Span cr = GetSelection();
	std::ostringstream oss;
	SaveToStreamRTF(oss, cr.start, cr.end);
	const std::string rtf = oss.str();
	const size_t len = rtf.length() + 1;	// +1 for NUL
	HGLOBAL hand = ::GlobalAlloc(GMEM_MOVEABLE | GMEM_ZEROINIT, len);
	if (hand) {
		::OpenClipboard(MainHWND());
		::EmptyClipboard();
		char *ptr = static_cast<char *>(::GlobalLock(hand));
		if (ptr) {
			memcpy(ptr, rtf.c_str(), len);
			::GlobalUnlock(hand);
		}
		::SetClipboardData(::RegisterClipboardFormat(CF_RTF), hand);
		::CloseClipboard();
	}
}

void SciTEWin::CopyPath() {
	if (filePath.IsUntitled())
		return;

	const GUI::gui_string clipText(filePath.AsText());
	const size_t blobSize = sizeof(GUI::gui_char)*(clipText.length()+1);
	if (::OpenClipboard(MainHWND())) {
		HGLOBAL hand = ::GlobalAlloc(GMEM_MOVEABLE | GMEM_ZEROINIT, blobSize);
		if (hand) {
			::EmptyClipboard();
			GUI::gui_char *ptr = static_cast<GUI::gui_char *>(::GlobalLock(hand));
			if (ptr) {
				memcpy(ptr, clipText.c_str(), blobSize);
				::GlobalUnlock(hand);
			}
			::SetClipboardData(CF_UNICODETEXT, hand);
		}
		::CloseClipboard();
	}
}

void SciTEWin::FullScreenToggle() {
	HWND wTaskBar = FindWindowW(L"Shell_TrayWnd", L"");
	HWND wStartButton = FindWindowW(WC_BUTTONW, nullptr);
	fullScreen = !fullScreen;
	if (fullScreen) {
		::SystemParametersInfo(SPI_GETWORKAREA, 0, &rcWorkArea, 0);
		::SystemParametersInfo(SPI_SETWORKAREA, 0, nullptr, SPIF_SENDCHANGE);
		if (wStartButton)
			::ShowWindow(wStartButton, SW_HIDE);
		::ShowWindow(wTaskBar, SW_HIDE);

		winPlace.length = sizeof(winPlace);
		::GetWindowPlacement(MainHWND(), &winPlace);
		int topStuff = ::GetSystemMetrics(SM_CYSIZEFRAME) + ::GetSystemMetrics(SM_CYCAPTION);
		if (props.GetInt("full.screen.hides.menu"))
			topStuff += ::GetSystemMetrics(SM_CYMENU);
		::SetWindowPos(MainHWND(), HWND_TOP,
			       -::GetSystemMetrics(SM_CXSIZEFRAME),
			       -topStuff,
			       ::GetSystemMetrics(SM_CXSCREEN) + (2 * ::GetSystemMetrics(SM_CXSIZEFRAME)),
			       ::GetSystemMetrics(SM_CYSCREEN) + topStuff + ::GetSystemMetrics(SM_CYSIZEFRAME),
			       0);
	} else {
		::ShowWindow(wTaskBar, SW_SHOW);
		if (wStartButton)
			::ShowWindow(wStartButton, SW_SHOW);
		if (winPlace.length) {
			::SystemParametersInfo(SPI_SETWORKAREA, 0, &rcWorkArea, 0);
			if (winPlace.showCmd == SW_SHOWMAXIMIZED) {
				::ShowWindow(MainHWND(), SW_RESTORE);
				::ShowWindow(MainHWND(), SW_SHOWMAXIMIZED);
			} else {
				::SetWindowPlacement(MainHWND(), &winPlace);
			}
		}
	}
	::SetForegroundWindow(MainHWND());
	CheckMenus();
}

HWND SciTEWin::MainHWND() noexcept {
	return HwndOf(wSciTE);
}

void SciTEWin::Command(WPARAM wParam, LPARAM lParam) {
	const int cmdID = ControlIDOfWParam(wParam);
	constexpr WPARAM acceleratorMask = 0x10000;
	if (wParam & acceleratorMask) {
		// From accelerator -> goes to focused pane.
		menuSource = 0;
	}
	if (lParam == FromPtr(wToolBar.GetID())) {
		// From toolbar -> goes to focused pane.
		menuSource = 0;
	}
	if (!menuSource) {
		if (!wEditor.HasFocus() && !wOutput.HasFocus()) {
			HWND wWithFocus = ::GetFocus();
			const GUI::gui_string classNameFocus = ClassNameOfWindow(wWithFocus);
			if (classNameFocus == WC_EDITW) {
				switch (cmdID) {
				case IDM_UNDO:
					::SendMessage(wWithFocus, EM_UNDO, 0, 0);
					return;
				case IDM_CUT:
					::SendMessage(wWithFocus, WM_CUT, 0, 0);
					return;
				case IDM_COPY:
					::SendMessage(wWithFocus, WM_COPY, 0, 0);
					return;
				default:
					break;
				}
			}
		}
	}

	switch (cmdID) {

	case IDM_ACTIVATE:
		Activate(lParam);
		break;

	case IDM_ONTOP:
		topMost = !topMost;
		::SetWindowPos(MainHWND(), (topMost ? HWND_TOPMOST : HWND_NOTOPMOST), 0, 0, 0, 0, SWP_NOMOVE + SWP_NOSIZE);
		CheckAMenuItem(IDM_ONTOP, topMost);
		break;

	case IDM_OPENFILESHERE:
		uniqueInstance.ToggleOpenFilesHere();
		break;

	case IDM_FULLSCREEN:
		FullScreenToggle();
		break;

	case IDC_TABCLOSE:
		CloseTab(static_cast<int>(lParam));
		break;

	case IDC_SHIFTTAB:
		ShiftTab(LOWORD(lParam), HIWORD(lParam));
		break;

#ifdef RB_TAB_DB_CLICK
		//!-start-[close_on_dbl_clk]
	case IDC_TABDBLCLK:
		if (props.GetInt("tabbar.tab.close.on.doubleclick") == 1) {
			CloseTab(static_cast<int>(lParam));
		}
		break;
		//!-end-[close_on_dbl_clk]
#endif // RB_TAB_DB_CLICK

	default:
		SciTEBase::MenuCommand(cmdID, menuSource);
	}
}

#ifndef RB_ENCODING
//!-remove-[FixEncoding]
namespace {
#endif // !RB_ENCODING
// from ScintillaWin.cxx
UINT CodePageFromCharSet(SA::CharacterSet characterSet, UINT documentCodePage) noexcept {
	CHARSETINFO ci {};
	const BOOL bci = ::TranslateCharsetInfo(reinterpret_cast<DWORD *>(static_cast<uintptr_t>(characterSet)),
						&ci, TCI_SRCCHARSET);

	UINT cp = bci ? ci.ciACP : documentCodePage;

	CPINFO cpi {};
	if (!::IsValidCodePage(cp) && !::GetCPInfo(cp, &cpi))
		cp = CP_ACP;

	return cp;
}

// Times to wait in milliseconds
constexpr DWORD sleepTimeQuick = 10;
constexpr DWORD sleepTime = 100;
constexpr DWORD sleepTimeCancel = 1000;
constexpr DWORD sleepTimeBusy = 2500;

#ifndef RB_ENCODING
}
#endif // !RB_ENCODING

void SciTEWin::OutputAppendEncodedStringSynchronised(const GUI::gui_string &s, int codePageDocument) {
	const std::string sMulti = StringEncode(s, codePageDocument);
	OutputAppendStringSynchronised(sMulti);
}

CommandWorker::CommandWorker() noexcept : pSciTE(nullptr) {
	Initialise(true);
}

void CommandWorker::Initialise(bool resetToStart) noexcept {
	if (resetToStart)
		icmd = 0;
	originalEnd = 0;
	exitStatus = 0;
	flags = 0;
	seenOutput = false;
	outputScroll = 1;
}

void CommandWorker::Execute() noexcept {
	try {
		pSciTE->ProcessExecute();
	} catch (...) {
		try {
			pSciTE->OutputAppendEncodedStringSynchronised(L"Exception in thread.\r\n", 0);
		} catch (...) {
			// Ignore exception here which could be memory exhaustion from encoding
		}
	}
}

void SciTEWin::ResetExecution() {
	cmdWorker.Initialise(true);
	jobQueue.SetExecuting(false);
	if (needReadProperties)
		ReadProperties();
	CheckReload();
	CheckMenus();
	jobQueue.ClearJobs();
	if (pTaskBar && props.GetInt("icon.busy")) {
		pTaskBar->SetOverlayIcon(MainHWND(), {}, L"");
	}
}

void SciTEWin::ExecuteNext() {
	cmdWorker.icmd++;
	if (cmdWorker.icmd < jobQueue.commandCurrent && cmdWorker.icmd < JobQueue::commandMax && cmdWorker.exitStatus == 0) {
		Execute();
	} else {
		ResetExecution();
	}
}

void SciTEWin::ExecuteGrep(const Job &jobToRun) {
	// jobToRun.command is "(w|~)(c|~)(d|~)(b|~)\0files\0excluded\0text"
	std::string_view grepCmd = jobToRun.command;
	GrepFlags gf = GrepFlags::none;
	if (grepCmd.front() == 'w')
		gf = gf | GrepFlags::wholeWord;
	grepCmd.remove_prefix(1);
	if (grepCmd.front() == 'c')
		gf = gf | GrepFlags::matchCase;
	grepCmd.remove_prefix(1);
	if (grepCmd.front() == 'd')
		gf = gf | GrepFlags::dot;
	grepCmd.remove_prefix(1);
	if (grepCmd.front() == 'b')
		gf = gf | GrepFlags::binary;
	grepCmd.remove_prefix(1);
	assert(grepCmd.front() == '\0');
	grepCmd.remove_prefix(1);

	const size_t endFiles = grepCmd.find('\0');
	if (endFiles == std::string_view::npos) {
		// Failure - must have NUL to separate files and excluded
		return;
	}
	const std::string_view files = grepCmd.substr(0, endFiles);
	grepCmd.remove_prefix(endFiles + 1);

	const size_t endExcluded = grepCmd.find('\0');
	if (endExcluded == std::string_view::npos) {
		// Failure - must have NUL to separate excluded and text
		return;
	}
	const std::string_view excluded = grepCmd.substr(0, endExcluded);
	grepCmd.remove_prefix(endExcluded + 1);

	const std::string_view text = grepCmd;

	if (cmdWorker.outputScroll == 1)
		gf = gf | GrepFlags::scroll;
	SA::Position positionEnd = wOutput.Send(SCI_GETCURRENTPOS);
	InternalGrep(gf, jobToRun.directory, GUI::StringFromUTF8(files), GUI::StringFromUTF8(excluded),
		text, positionEnd);
	if (FlagIsSet(gf, GrepFlags::scroll) && returnOutputToCommand)
		wOutput.Send(SCI_GOTOPOS, positionEnd);
}

/**
 * Run a command with redirected input and output streams
 * so the output can be put in a window.
 * It is based upon several usenet posts and a knowledge base article.
 * This is running in a separate thread to the user interface so should always
 * use ScintillaWindow::Send rather than a one of the direct function calls.
 */
DWORD SciTEWin::ExecuteOne(const Job &jobToRun) {
	DWORD exitcode = 0;

	if (jobToRun.jobType == JobSubsystem::shell) {
		ShellExec(jobToRun.command, jobToRun.directory.AsUTF8());
		return exitcode;
	}

	if (jobToRun.jobType == JobSubsystem::help) {
		ExecuteHelp(jobToRun.command.c_str());
		return exitcode;
	}

	if (jobToRun.jobType == JobSubsystem::otherHelp) {
		ExecuteOtherHelp(jobToRun.command.c_str());
		return exitcode;
	}

	if (jobToRun.jobType == JobSubsystem::grep) {
		if (!jobToRun.command.empty()) {
			ExecuteGrep(jobToRun);
		}
		return exitcode;
	}

	UINT codePageOutput = static_cast<UINT>(wOutput.Send(SCI_GETCODEPAGE));
	if (codePageOutput != SA::CpUtf8) {
		codePageOutput = CodePageFromCharSet(characterSet, codePageOutput);
	}

	SECURITY_ATTRIBUTES sa = {sizeof(SECURITY_ATTRIBUTES), nullptr, TRUE};
	OutputAppendStringSynchronised(">");
	OutputAppendEncodedStringSynchronised(GUI::StringFromUTF8(jobToRun.command), codePageOutput);
	OutputAppendStringSynchronised("\n");

	HANDLE hPipeWrite {};
	HANDLE hPipeRead {};
	// Create pipe for output redirection
	// read handle, write handle, security attributes,  number of bytes reserved for pipe
	constexpr DWORD pipeBufferSize = 64 * 1024;
	::CreatePipe(&hPipeRead, &hPipeWrite, &sa, pipeBufferSize);

	// Create pipe for input redirection. In this code, you do not
	// redirect the output of the child process, but you need a handle
	// to set the hStdInput field in the STARTUP_INFO struct. For safety,
	// you should not set the handles to an invalid handle.

	hWriteSubProcess = {};
	subProcessGroupId = 0;
	HANDLE hRead2 {};
	// read handle, write handle, security attributes,  number of bytes reserved for pipe
	::CreatePipe(&hRead2, &hWriteSubProcess, &sa, pipeBufferSize);

	::SetHandleInformation(hPipeRead, HANDLE_FLAG_INHERIT, 0);
	::SetHandleInformation(hWriteSubProcess, HANDLE_FLAG_INHERIT, 0);

	// Make child process use hPipeWrite as standard out, and make
	// sure it does not show on screen.
	STARTUPINFOW si = {};
	si.cb = sizeof(STARTUPINFO);
	si.dwFlags = STARTF_USESHOWWINDOW | STARTF_USESTDHANDLES;
	if (jobToRun.jobType == JobSubsystem::cli)
		si.wShowWindow = SW_HIDE;
	else
		si.wShowWindow = SW_SHOW;
	si.hStdInput = hRead2;
	si.hStdOutput = hPipeWrite;
	si.hStdError = hPipeWrite;

	FilePath startDirectory = jobToRun.directory.AbsolutePath();

	PROCESS_INFORMATION pi = {};

	// Make a mutable copy as the CreateProcess parameter is mutable
	GUI::gui_string sCommand = GUI::StringFromUTF8(jobToRun.command);

	const DWORD creationFlags = CREATE_NEW_PROCESS_GROUP |
		((jobToRun.flags & jobLowPriority) ? BELOW_NORMAL_PRIORITY_CLASS : 0);

	BOOL running = ::CreateProcessW(
			       nullptr,
			       sCommand.data(),
			       nullptr, nullptr,
			       TRUE, creationFlags,
			       nullptr,
			       startDirectory.IsSet() ?
			       startDirectory.AsInternal() : nullptr,
			       &si, &pi);

	const DWORD errCode = ::GetLastError();
	// if jobCLI "System can't find" - try calling with command processor
	if ((!running) && (jobToRun.jobType == JobSubsystem::cli) && (
				(errCode == ERROR_FILE_NOT_FOUND) || (errCode == ERROR_BAD_EXE_FORMAT))) {

		std::string runComLine = "cmd.exe /c ";
		runComLine = runComLine.append(jobToRun.command);

		GUI::gui_string sRunComLine = GUI::StringFromUTF8(runComLine);

		running = ::CreateProcessW(
				  nullptr,
				  sRunComLine.data(),
				  nullptr, nullptr,
				  TRUE, creationFlags,
				  nullptr,
				  startDirectory.IsSet() ?
				  startDirectory.AsInternal() : nullptr,
				  &si, &pi);
	}

	if (running) {
		subProcessGroupId = pi.dwProcessId;

		bool cancelled = false;

		std::string repSelBuf;

		size_t totalBytesToWrite = 0;
		if (jobToRun.flags & jobHasInput) {
			totalBytesToWrite = jobToRun.input.length();
		}

		if (totalBytesToWrite > 0 && !(jobToRun.flags & jobQuiet)) {
			std::string input = jobToRun.input;
			Substitute(input, "\n", "\n>> ");

			OutputAppendStringSynchronised(">> ");
			OutputAppendStringSynchronised(input);
			OutputAppendStringSynchronised("\n");
		}
#ifdef RB_IERR
		//!-start-[InputErr]
		if (totalBytesToWrite <= 0)
		{
			if (jobToRun.flags & jobHasInput) {
				totalBytesToWrite = 1;
				if (!(jobToRun.flags & jobQuiet)) {
					OutputAppendStringSynchronised("\x4");
				}
			}
		}
		//!-end-[InputErr]
#endif // RB_IERR

		size_t writingPosition = 0;

		// Try sampling quickly until sure command is slow then slow down
		constexpr int maxPeeksQuick = 10;
		int countPeeks = 0;
		bool processDead = false;
		while (running) {
			if (writingPosition >= totalBytesToWrite) {
				if (countPeeks > maxPeeksQuick)
					::Sleep(sleepTime);
				else if (countPeeks > 2)
					::Sleep(sleepTimeQuick);
				countPeeks++;
			}

			// If we don't already know the process is dead,
			// check now (before polling the output pipe)
			if (!processDead && (WAIT_OBJECT_0 == ::WaitForSingleObject(pi.hProcess, 0))) {
				processDead = true;
			}

			constexpr size_t bytesAvailableSmall = 1000;
			DWORD bytesRead = 0;
			DWORD bytesAvail = 0;
			std::vector<char> buffer(pipeBufferSize);

			if (!::PeekNamedPipe(hPipeRead, buffer.data(), pipeBufferSize,
				&bytesRead, &bytesAvail, nullptr)) {
				bytesAvail = 0;
			}

			if ((bytesAvail < bytesAvailableSmall) && (hWriteSubProcess != INVALID_HANDLE_VALUE) && (writingPosition < totalBytesToWrite)) {
				// There is input to transmit to the process.  Do it in small blocks, interleaved
				// with reads, so that our hRead buffer will not be overrun with results.

				size_t bytesToWrite = 0;
				const size_t eolPos = jobToRun.input.find('\n', writingPosition);
				if (eolPos == std::string::npos) {
					bytesToWrite = totalBytesToWrite - writingPosition;
				} else {
					bytesToWrite = eolPos + 1 - writingPosition;
				}
				constexpr size_t maxBytesWrite = 250;
				bytesToWrite = std::min(bytesToWrite, maxBytesWrite);

				DWORD bytesWrote = 0;

				const int bTest = ::WriteFile(hWriteSubProcess,
							      jobToRun.input.c_str() + writingPosition,
							      static_cast<DWORD>(bytesToWrite), &bytesWrote, nullptr);

				if (bTest) {
					constexpr size_t oneK = 1024;
					if ((writingPosition + bytesToWrite) / oneK > writingPosition / oneK) {
						// sleep occasionally, even when writing
						::Sleep(sleepTime);
					}

					writingPosition += bytesWrote;

					if (writingPosition >= totalBytesToWrite) {
						::CloseHandle(hWriteSubProcess);
						hWriteSubProcess = INVALID_HANDLE_VALUE;
					}

				} else {
					// Is this the right thing to do when writing to the pipe fails?
					::CloseHandle(hWriteSubProcess);
					hWriteSubProcess = INVALID_HANDLE_VALUE;
					OutputAppendStringSynchronised("\n>Input pipe closed due to write failure.\n");
				}

			} else if (bytesAvail > 0) {
				const int bTest = ::ReadFile(hPipeRead, buffer.data(), pipeBufferSize,
							     &bytesRead, nullptr);

				if (bTest && bytesRead) {

					if (jobToRun.flags & jobRepSelMask) {
						repSelBuf.append(buffer.data(), bytesRead);
					}

					if (!(jobToRun.flags & jobQuiet)) {
						if (!cmdWorker.seenOutput) {
							ShowOutputOnMainThread();
							cmdWorker.seenOutput = true;
						}
#ifdef RB_OEM2ANSI
						//!-start-[oem2ansi]
						// Convert OEM output to ANSI
						if (props.GetInt("output.code.page.oem2ansi")) {
							if (props.GetInt("character.set") == 204) {
								::OemToCharBuffA(buffer.data(), buffer.data(), bytesRead);
							}
						}
						if (Has_UTF8_Char(std::string_view(buffer.data(), bytesRead)))
						{
							std::string src(buffer.data(), bytesRead);
							std::string s = GUI::ConvertFromUTF8(src, props.GetInt("convert.code.page", 1251));
							OutputAppendStringSynchronised(s);
						} else
						//!-end-[oem2ansi]
#endif // RB_OEM2ANSI

						// Display the data
						OutputAppendStringSynchronised(std::string_view(buffer.data(), bytesRead));
					}

					::UpdateWindow(MainHWND());
				} else {
					running = false;
				}
			} else {
				// bytesAvail == 0, and if the process
				// was already dead by the time we did
				// PeekNamedPipe, there should not be
				// any more data coming
				if (processDead) {
					running = false;
				}
			}

			if (jobQueue.SetCancelFlag(false)) {
				if (WAIT_OBJECT_0 != ::WaitForSingleObject(pi.hProcess, sleepTimeCancel)) {
					// We should use it only if the GUI process is stuck and
					// don't answer to a normal termination command.
					// This function is dangerous: dependent DLLs don't know the process
					// is terminated, and memory isn't released.
					OutputAppendStringSynchronised("\n>Process failed to respond; forcing abrupt termination...\n");
					::TerminateProcess(pi.hProcess, 1);
				}
				running = false;
				cancelled = true;
			}
		}

		if (WAIT_OBJECT_0 != ::WaitForSingleObject(pi.hProcess, sleepTimeCancel)) {
			OutputAppendStringSynchronised("\n>Process failed to respond; forcing abrupt termination...");
			::TerminateProcess(pi.hProcess, 2);
		}
		::GetExitCodeProcess(pi.hProcess, &exitcode);
		std::ostringstream stExitMessage;
		stExitMessage << ">Exit code: " << exitcode;
		if (jobQueue.TimeCommands()) {
			stExitMessage << "    Time: ";
			stExitMessage << std::fixed;
			stExitMessage << std::setprecision(4);
			stExitMessage << cmdWorker.commandTime.Duration();
		}
		stExitMessage << "\n";
		OutputAppendStringSynchronised(stExitMessage.str());

		::CloseHandle(pi.hProcess);
		::CloseHandle(pi.hThread);

		if (!cancelled) {
			bool doRepSel = false;
			if (jobToRun.flags & jobRepSelYes)
				doRepSel = true;
			else if (jobToRun.flags & jobRepSelAuto)
				doRepSel = (0 == exitcode);

			if (doRepSel) {
				const SA::Position cpMin = wEditor.Send(SCI_GETSELECTIONSTART);
				wEditor.Send(SCI_REPLACESEL, 0, SptrFromString(repSelBuf.c_str()));
				wEditor.Send(SCI_SETSEL, cpMin, cpMin+repSelBuf.length());
			}
		}

		WarnUser(warnExecuteOK);

	} else {
		const DWORD nRet = ::GetLastError();
		OutputAppendStringSynchronised(">");
		OutputAppendEncodedStringSynchronised(GetErrorMessage(nRet), codePageOutput);
		WarnUser(warnExecuteKO);
	}
	::CloseHandle(hPipeRead);
	::CloseHandle(hPipeWrite);
	::CloseHandle(hRead2);
	::CloseHandle(hWriteSubProcess);
	hWriteSubProcess = {};
	subProcessGroupId = 0;
	return exitcode;
}

/**
 * Run a command in the job queue, stopping if one fails.
 * This is running in a separate thread to the user interface so must be
 * careful when reading and writing shared state.
 */
void SciTEWin::ProcessExecute() {
	if (scrollOutput)
		wOutput.Send(SCI_GOTOPOS, wOutput.Send(SCI_GETTEXTLENGTH));

	cmdWorker.exitStatus = ExecuteOne(jobQueue.jobQueue[cmdWorker.icmd]);
	if (jobQueue.isBuilding) {
		// The build command is first command in a sequence so it is only built if
		// that command succeeds not if a second returns after document is modified.
		jobQueue.isBuilding = false;
		if (cmdWorker.exitStatus == 0)
			jobQueue.isBuilt = true;
	}

	// Move selection back to beginning of this run so that F4 will go
	// to first error of this run.
	// scroll and return only if output.scroll equals
	// one in the properties file
	if ((cmdWorker.outputScroll == 1) && returnOutputToCommand)
		wOutput.Send(SCI_GOTOPOS, cmdWorker.originalEnd);
	returnOutputToCommand = true;
	PostOnMainThread(WORK_EXECUTE, &cmdWorker);
}

void SciTEWin::ShellExec(std::string_view cmd, std::string_view dir) {
	// guess if cmd is an executable, if this succeeds it can
	// contain spaces without enclosing it with "
	std::string cmdLower(cmd);
	LowerCaseAZ(cmdLower);
	const char *mycmdLowered = cmdLower.c_str();

	const char *s = strstr(mycmdLowered, ".exe");
	if (!s)
		s = strstr(mycmdLowered, ".cmd");
	if (!s)
		s = strstr(mycmdLowered, ".bat");
	if (!s)
		s = strstr(mycmdLowered, ".com");
	std::string cmdcopy(cmd);
	char *mycmdcopy = cmdcopy.data();
	const char *mycmd;
	char *mycmdEnd = nullptr;
	if (s && ((*(s + 4) == '\0') || (*(s + 4) == ' '))) {
		ptrdiff_t len_mycmd = s - mycmdLowered + 4;
		mycmd = mycmdcopy;
		mycmdEnd = mycmdcopy + len_mycmd;
	} else {
		if (*mycmdcopy != '"') {
			// get next space to separate cmd and parameters
			mycmd = mycmdcopy;
			mycmdEnd = strchr(mycmdcopy, ' ');
		} else {
			// the cmd is surrounded by ", so it can contain spaces, but we must
			// strip the " for ShellExec
			mycmd = mycmdcopy + 1;
			char *sm = strchr(mycmdcopy + 1, '"');
			if (sm) {
				*sm = '\0';
				mycmdEnd = sm + 1;
			}
		}
	}

	std::string myparams;
	if (mycmdEnd && (*mycmdEnd != '\0')) {
		*mycmdEnd = '\0';
		// test for remaining params after cmd, they may be surrounded by " but
		// we give them as-is to ShellExec
		++mycmdEnd;
		while (*mycmdEnd == ' ')
			++mycmdEnd;

		if (*mycmdEnd != '\0')
			myparams = mycmdEnd;
	}

	const GUI::gui_string sMycmd = GUI::StringFromUTF8(mycmd);
	const GUI::gui_string sMyparams = GUI::StringFromUTF8(myparams);
	const GUI::gui_string sDir = GUI::StringFromUTF8(dir);

	SHELLEXECUTEINFO exec {};
	exec.cbSize = sizeof(exec);
	exec.fMask = SEE_MASK_FLAG_NO_UI; // own msg box on return
	exec.hwnd = MainHWND();
	exec.lpVerb = L"open";  // better for executables to use "open" instead of NULL
	exec.lpFile = sMycmd.c_str();   // file to open
	exec.lpParameters = sMyparams.c_str(); // parameters
	exec.lpDirectory = sDir.c_str(); // launch directory
	exec.nShow = SW_SHOWNORMAL; //default show cmd

	if (::ShellExecuteEx(&exec)) {
		// it worked!
		return;
	}
	const DWORD rc = GetLastError();

	std::string errormsg("Error while launching:\n\"");
	errormsg += mycmdcopy;
	if (!myparams.empty()) {
		errormsg += "\" with Params:\n\"";
		errormsg += myparams;
	}
	errormsg += "\"\n";
	GUI::gui_string sErrorMsg = GUI::StringFromUTF8(errormsg) + GetErrorMessage(rc);
	WindowMessageBox(wSciTE, sErrorMsg, mbsOK);
}

void SciTEWin::Execute() {
	if (buffers.SavingInBackground())
		// May be saving file that should be used by command so wait until all saved
		return;

	SciTEBase::Execute();
	if (!jobQueue.HasCommandToRun())
		// No commands to execute - possibly cancelled in SciTEBase::Execute
		return;

	cmdWorker.Initialise(false);
	cmdWorker.outputScroll = props.GetInt("output.scroll", 1);
	cmdWorker.originalEnd = wOutput.Length();
	cmdWorker.commandTime.Duration(true);
	const Job job = jobQueue.jobQueue[cmdWorker.icmd];
	cmdWorker.flags = job.flags;
	if (scrollOutput)
		wOutput.GotoPos(wOutput.Length());

	if (job.jobType == JobSubsystem::extension) {
		// Execute extensions synchronously
		if (extender) {
			UndoBlock ub(wEditor, job.flags & jobGroupUndo);
			extender->OnExecute(job.command.c_str());
		}

		ExecuteNext();
	} else {
		// Execute other jobs asynchronously on a new thread
		PerformOnNewThread(&cmdWorker);
		if (pTaskBar && props.GetInt("icon.busy")) {
			pTaskBar->SetOverlayIcon(MainHWND(), iconBusy, L"Executing");
		}
	}
}

void SciTEWin::StopExecute() {
	if (hWriteSubProcess && (hWriteSubProcess != INVALID_HANDLE_VALUE)) {
		const char stop[] = "\032";
		DWORD bytesWrote = 0;
		::WriteFile(hWriteSubProcess, stop, static_cast<DWORD>(strlen(stop)), &bytesWrote, nullptr);
		::Sleep(sleepTimeCancel);
	}

#ifdef USE_CONSOLE_EVENT
	if (subProcessGroupId) {
		// this also doesn't work
		OutputAppendStringSynchronised("\n>Attempting to cancel process...");

		if (!GenerateConsoleCtrlEvent(CTRL_BREAK_EVENT, subProcessGroupId)) {
			LONG errCode = GetLastError();
			OutputAppendStringSynchronised("\n>BREAK Failed ");
			std::string sError = StdStringFromInteger(errCode);
			OutputAppendStringSynchronised(sError);
			OutputAppendStringSynchronised("\n");
		}
		::Sleep(sleepTime);
	}
#endif

	jobQueue.SetCancelFlag(true);
}

void SciTEWin::AddCommand(std::string_view cmd, std::string_view dir, JobSubsystem jobType, std::string_view input, int flags) {
	if (!cmd.empty()) {
		if ((jobType == JobSubsystem::shell) && ((flags & jobForceQueue) == 0)) {
			std::string pCmd(cmd);
			parameterisedCommand = "";
			if (pCmd[0] == '*') {
				pCmd.erase(0, 1);
				parameterisedCommand = pCmd;
				if (!ParametersDialog(true)) {
					return;
				}
			} else {
				ParamGrab();
			}
			pCmd = props.Expand(pCmd);
			ShellExec(pCmd, dir);
		} else {
			SciTEBase::AddCommand(cmd, dir, jobType, input, flags);
		}
	}
}

void SciTEWin::PostOnMainThread(int cmd, Worker *pWorker) {
	::PostMessageW(HwndOf(wSciTE), SCITE_WORKER, cmd, FromPtr(pWorker));
}

void SciTEWin::WorkerCommand(int cmd, Worker *pWorker) {
	if (cmd < WORK_PLATFORM) {
		SciTEBase::WorkerCommand(cmd, pWorker);
	} else {
		if (cmd == WORK_EXECUTE) {
			// Move to next command
			ExecuteNext();
		}
	}
}

void SciTEWin::QuitProgram() {
	quitting = false;
	if (SaveIfUnsureAll() != SaveResult::cancelled) {
		if (fullScreen)	// Ensure tray visible on exit
			FullScreenToggle();
		quitting = true;
		// If ongoing saves, wait for them to complete.
		if (!buffers.SavingInBackground()) {
			::PostQuitMessage(0);
			wSciTE.Destroy();
		}
	}
}

void SciTEWin::RestorePosition() {
	const int left = propsSession.GetInt("position.left", CW_USEDEFAULT);
	const int top = propsSession.GetInt("position.top", CW_USEDEFAULT);
	const int width = propsSession.GetInt("position.width", CW_USEDEFAULT);
	const int height = propsSession.GetInt("position.height", CW_USEDEFAULT);
	cmdShow = propsSession.GetInt("position.maximize", 0) ? SW_MAXIMIZE : 0;

	constexpr int defaultValue = CW_USEDEFAULT;
	if (left != defaultValue &&
			top != defaultValue &&
			width != defaultValue &&
			height != defaultValue) {
		winPlace.length = sizeof(winPlace);
		winPlace.rcNormalPosition.left = left;
		winPlace.rcNormalPosition.right = left + width;
		winPlace.rcNormalPosition.top = top;
		winPlace.rcNormalPosition.bottom = top + height;
		::SetWindowPlacement(MainHWND(), &winPlace);
	}
}

void SciTEWin::CreateUI() {
	CreateBuffers();

	int left = props.GetInt("position.left", CW_USEDEFAULT);
	const int top = props.GetInt("position.top", CW_USEDEFAULT);
	int width = props.GetInt("position.width", CW_USEDEFAULT);
	int height = props.GetInt("position.height", CW_USEDEFAULT);
	cmdShow = props.GetInt("position.maximize", 0) ? SW_MAXIMIZE : 0;
	if (width == -1 || height == -1) {
		cmdShow = SW_MAXIMIZE;
		width = CW_USEDEFAULT;
		height = CW_USEDEFAULT;
	}

	if (props.GetInt("position.tile") && ::FindWindowW(className, nullptr) &&
			(left != static_cast<int>(CW_USEDEFAULT))) {
		left += width;
	}
	// Pass 'this' pointer in lpParam of CreateWindowExW().
	wSciTE = ::CreateWindowExW(
			 0,
			 className,
			 windowName.c_str(),
			 WS_CAPTION | WS_SYSMENU | WS_THICKFRAME |
			 WS_MINIMIZEBOX | WS_MAXIMIZEBOX |
			 WS_CLIPCHILDREN,
			 left, top, width, height,
			 {},
			 {},
			 hInstance,
			 this);
	if (!wSciTE.Created())
		exit(FALSE);

	if (props.GetInt("save.position"))
		RestorePosition();

	LocaliseMenus();
	std::vector<std::string> printMargins = StringSplit(
		props.GetString("print.margins"), ',');
	printMargins.resize(4); // Ensure indexing won't fail
	pagesetupMargin.left = IntegerFromString(printMargins[0], 0);
	pagesetupMargin.right = IntegerFromString(printMargins[1], 0);
	pagesetupMargin.top = IntegerFromString(printMargins[2], 0);
	pagesetupMargin.bottom = IntegerFromString(printMargins[3], 0);

	UIAvailable();
}

namespace {

constexpr GUI::gui_string_view whiteSpace = GUI_TEXT("\t ");

void RemoveInitialSpace(GUI::gui_string_view &s) noexcept {
	while (!s.empty() && IsSpaceOrTab(s.front())) {
		s.remove_prefix(1);
	}
}

}

/**
 * Break up the command line into individual arguments and strip double quotes
 * from each argument.
 * @return a vector of strings.
 */
std::vector<GUI::gui_string> SciTEWin::ProcessArgs(GUI::gui_string_view cmdLine) {
	std::vector<GUI::gui_string> args;
	GUI::gui_string_view cmds = cmdLine;
	RemoveInitialSpace(cmds);
	while (!cmds.empty()) {
		size_t endArg = 0;
		if (cmds.front() == '"') {	// Opening double-quote
			cmds.remove_prefix(1);
			endArg = cmds.find('"');
		} else {	// No double-quote, end of argument on first space
			endArg = cmds.find_first_of(whiteSpace);
		}
		GUI::gui_string_view arg = cmds;
		if (endArg != GUI::gui_string_view::npos) {
			// Reached end character
			arg = cmds.substr(0, endArg);
			cmds.remove_prefix(endArg+1);
		} else {
			// Ended at end of string without finding terminator
			cmds.remove_prefix(cmds.length());
		}
		args.emplace_back(arg);
		// Consume spaces between arguments
		RemoveInitialSpace(cmds);
	}

	return args;
}

/**
 * Process the command line, check for other instance wanting to open files,
 * create the SciTE window, perform batch processing (print) or transmit command line
 * to other instance and exit or just show the window and open files.
 */
void SciTEWin::Run(const GUI::gui_char *cmdLine) {
	// Load the default session file
	if (props.GetInt("save.session") || props.GetInt("save.position") || props.GetInt("save.recent")) {
		LoadSessionFile(GUI_TEXT(""));
	}

	// Break up the command line into individual arguments
	const std::vector<GUI::gui_string> args = ProcessArgs(cmdLine);
	// Read the command line parameters:
	// In case the check.if.already.open property has been set or reset on the command line,
	// we still get a last chance to force checking or to open a separate instance;
	// Check if the user just want to print the file(s).
	// Don't process files yet.
	const bool bBatchProcessing = ProcessCommandLine(args, 0);

	// No need to check for other instances when doing a batch job:
	// perform some tasks and exit immediately.
	if (!bBatchProcessing && props.GetInt("check.if.already.open") != 0) {
		uniqueInstance.CheckOtherInstance();
	}

	// We create the window, so it can be found by EnumWindows below,
	// and the Scintilla control is thus created, allowing to print the file(s).
	// We don't show it yet, so if it is destroyed (duplicate instance), it will
	// not flash on the taskbar or on the display.
	CreateUI();

	if (bBatchProcessing) {
		// Reprocess the command line and read the files
		ProcessCommandLine(args, 1);
		Print(false);	// Don't ask user for print parameters
		// Done, we exit the program
		::PostQuitMessage(0);
		wSciTE.Destroy();
		return;
	}

	if (props.GetInt("check.if.already.open") != 0 && uniqueInstance.FindOtherInstance()) {
		uniqueInstance.SendCommands(GUI::UTF8FromString(cmdLine).c_str());

		// Kill itself, leaving room to the previous instance
		::PostQuitMessage(0);
		wSciTE.Destroy();
		return;	// Don't do anything else
	}

	// OK, the instance will be displayed
	SizeSubWindows();
	wSciTE.Show();
	if (cmdShow) {	// assume SW_MAXIMIZE only
		::ShowWindow(MainHWND(), cmdShow);
	}

	// Open all files given on command line.
	// The filenames containing spaces must be enquoted.
	// In case of not using buffers they get closed immediately except
	// the last one, but they move to the MRU file list
	ProcessCommandLine(args, 1);
	Redraw();
}

/**
 * Draw the split bar.
 */
void ContentWin::Paint(HDC hDC, GUI::Rectangle) noexcept {
	const GUI::Rectangle rcInternal = GetClientPosition();

	const int heightClient = rcInternal.Height();
	const int widthClient = rcInternal.Width();

	const int heightEditor = heightClient - pSciTEWin->heightOutput - pSciTEWin->heightBar;
	const int yBorder = heightEditor;
	const int xBorder = widthClient - pSciTEWin->heightOutput - pSciTEWin->heightBar;
	for (int i = 0; i < pSciTEWin->heightBar; i++) {
		int colourIndex = COLOR_3DFACE;
		if (pSciTEWin->flatterUI) {
			if (i == 0 || i == pSciTEWin->heightBar - 1)
				colourIndex = COLOR_3DFACE;
			else
				colourIndex = COLOR_WINDOW;
		} else {
			if (i == 1)
				colourIndex = COLOR_3DHIGHLIGHT;
			else if (i == pSciTEWin->heightBar - 2)
				colourIndex = COLOR_3DSHADOW;
			else if (i == pSciTEWin->heightBar - 1)
				colourIndex = COLOR_3DDKSHADOW;
			else
				colourIndex = COLOR_3DFACE;
		}
		HPEN pen = ::CreatePen(0, 1, ::GetSysColor(colourIndex));
		HPEN penOld = SelectPen(hDC, pen);
		if (pSciTEWin->splitVertical) {
			::MoveToEx(hDC, xBorder + i, 0, nullptr);
			::LineTo(hDC, xBorder + i, heightClient);
		} else {
			::MoveToEx(hDC, 0, yBorder + i, nullptr);
			::LineTo(hDC, widthClient, yBorder + i);
		}
		SelectPen(hDC, penOld);
		DeletePen(pen);
	}
}

void SciTEWin::AboutDialog() {
#ifdef RB_BUILD
	AboutDialogWithBuild(0);
#else
#ifdef STATIC_BUILD
	AboutDialogWithBuild(1);
#else
	AboutDialogWithBuild(0);
#endif
#endif // RB_BUILD
}

/**
 * Open files dropped on the SciTE window.
 */
void SciTEWin::DropFiles(HDROP hdrop) {
	// If drag'n'drop inside the SciTE window but outside
	// Scintilla, hdrop is null, and an exception is generated!
	if (hdrop) {
		const bool tempFilesSyncLoad = props.GetInt("temp.files.sync.load") != 0;
		GUI::gui_char tempDirTest[1];
		const DWORD tempDirLen = ::GetTempPathW(0, tempDirTest);
		GUI::gui_string tempDir(tempDirLen-1, L'\0');
		::GetTempPathW(tempDirLen, tempDir.data());
		bool isTempFile = false;
		const int filesDropped = ::DragQueryFileW(hdrop, 0xffffffff, nullptr, 0);
		// Append paths to dropFilesQueue, to finish drag operation soon
		for (int i = 0; i < filesDropped; ++i) {
			const int lenPath = ::DragQueryFileW(hdrop, i, nullptr, 0);
			GUI::gui_string pathDropped(lenPath, L'\0');
			::DragQueryFileW(hdrop, i, pathDropped.data(), lenPath+1);
			// Only do this for the first file in the drop op
			// as all are coming from the same drag location
			if (i == 0 && tempFilesSyncLoad) {
				// check if file's parent dir is temp
				if (pathDropped.starts_with(tempDir)) {
					isTempFile = true;
				}
			}
			if (isTempFile) {
				if (!Open(pathDropped, ofSynchronous)) {
					break;
				}
			} else {
				dropFilesQueue.emplace_back(pathDropped);
			}
		}
		::DragFinish(hdrop);
		// Put SciTE to forefront
		// May not work for Win2k, but OK for lower versions
		// Note: how to drop a file to an iconic window?
		// Actually, it is the Send To command that generates a drop.
		if (::IsIconic(MainHWND())) {
			::ShowWindow(MainHWND(), SW_RESTORE);
		}
		::SetForegroundWindow(MainHWND());
		// Post message to ourself for opening the files so we can finish the drop message and
		// the drop source will respond when open operation takes long time (opening big files...)
		if (!dropFilesQueue.empty()) {
			::PostMessage(MainHWND(), SCITE_DROP, 0, 0);
		}
	}
}

/**
 * Handle simple wild-card file patterns and directory requests.
 */
bool SciTEWin::PreOpenCheck(const GUI::gui_string &file) {
	bool isHandled = false;
	HANDLE hFFile {};
	WIN32_FIND_DATA ffile {};
	const DWORD fileattributes = ::GetFileAttributes(file.c_str());
	int nbuffers = props.GetInt("buffers");
	FilePath fpArg(file);

	if (fileattributes != INVALID_FILE_ATTRIBUTES) {	// arg is an existing directory or filename
		// if the command line argument is a directory, use OpenDialog()
		if (fileattributes & FILE_ATTRIBUTE_DIRECTORY) {
			OpenDialog(fpArg, GUI::StringFromUTF8(props.GetExpandedString("open.filter")));
			isHandled = true;
		}
	} else if (nbuffers > 1 && (hFFile = ::FindFirstFile(file.c_str(), &ffile)) != INVALID_HANDLE_VALUE) {
		// If several buffers is accepted and the arg is a filename pattern matching at least an existing file
		isHandled = true;
		FilePath fpDir = fpArg.Directory();

		do {
			if (!(ffile.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) {	// Skip directories
				Open(FilePath(fpDir, ffile.cFileName));
				--nbuffers;
			}
		} while (nbuffers > 0 && ::FindNextFile(hFFile, &ffile));
		::FindClose(hFFile);
	} else {

		// if the filename is only an extension, open the dialog box with it as the extension filter
		if (!fpArg.BaseName().IsSet()) {
			isHandled = true;
			FilePath fpDir = fpArg.Directory();
			if (!fpDir.IsSet())
				fpDir = FilePath(GUI_TEXT("."));
			FilePath fpName = fpArg.Name();
			GUI::gui_string wildcard(GUI_TEXT("*"));
			wildcard += fpName.AsText();
			wildcard += GUI_TEXT("|*");
			wildcard += fpName.AsText();

			OpenDialog(fpDir, wildcard);
		} else if (!fpArg.Extension().IsSet()) {
			// if the filename has no extension, try to match a file with list of standard extensions
			std::string extensions = props.GetExpandedString("source.default.extensions");
			if (!extensions.empty()) {
				std::ranges::replace(extensions, '|', '\0');
				size_t start = 0;
				while (start < extensions.length()) {
					GUI::gui_string filterName = GUI::StringFromUTF8(extensions.c_str() + start);
					GUI::gui_string nameWithExtension = fpArg.AsText();
					nameWithExtension += filterName;
					if (::GetFileAttributes(nameWithExtension.c_str()) != INVALID_FILE_ATTRIBUTES) {
						isHandled = true;
						Open(nameWithExtension);
						break;	// Found!
					}
					// Next extension
					start += strlen(extensions.c_str() + start) + 1;
				}
			}
		}
	}

	return isHandled;
}

/* return true if stdin is blocked:
	- stdin is the console (isatty() == 1)
	- a valid handle for stdin cannot be generated
	- the handle appears to be the console - this may be a duplicate of using isatty() == 1
	- the pipe cannot be peeked, which appears to be from command lines such as "scite <file.txt"
	otherwise it is unblocked
*/
bool SciTEWin::IsStdinBlocked() noexcept {
	DWORD unreadMessages = 0;
	INPUT_RECORD irec[1] = {};
	char bytebuffer = '\0';
	HANDLE hStdIn = ::GetStdHandle(STD_INPUT_HANDLE);
	if (hStdIn == INVALID_HANDLE_VALUE) {
		/* an invalid handle, assume that stdin is blocked by falling to bottom */;
	} else if (::PeekConsoleInput(hStdIn, irec, 1, &unreadMessages) != 0) {
		/* it is the console, assume that stdin is blocked by falling to bottom */;
	} else if (::GetLastError() == ERROR_INVALID_HANDLE) {
		for (int n = 0; n < 4; n++) {
			/*	if this fails, it is either
				- a busy pipe "scite \*.,cxx /s /b | s -@",
				- another type of pipe "scite - <file", or
				- a blocked pipe "findstring nothing | scite -"
				in any case, retry in a short bit
			*/
			if (::PeekNamedPipe(hStdIn, &bytebuffer, sizeof(bytebuffer), nullptr, nullptr, &unreadMessages) != 0) {
				if (unreadMessages != 0) {
					return false; /* is a pipe and it is not blocked */
				}
			}
			::Sleep(sleepTimeBusy);
		}
	}
	return true;
}

void SciTEWin::MinimizeToTray() noexcept {
	NOTIFYICONDATA nid {};
	nid.cbSize = sizeof(nid);
	nid.hWnd = MainHWND();
	nid.uID = 1;
	nid.uFlags = NIF_MESSAGE | NIF_ICON | NIF_TIP;
	nid.uCallbackMessage = SCITE_TRAY;
	nid.hIcon = IconLoad(L"SCITE");
	StringCopy(nid.szTip, L"SciTE");
	::ShowWindow(MainHWND(), SW_MINIMIZE);
	if (::Shell_NotifyIcon(NIM_ADD, &nid)) {
		::ShowWindow(MainHWND(), SW_HIDE);
	}
}

void SciTEWin::RestoreFromTray() noexcept {
	NOTIFYICONDATA nid {};
	nid.cbSize = sizeof(nid);
	nid.hWnd = MainHWND();
	nid.uID = 1;
	::ShowWindow(MainHWND(), SW_SHOW);
	::Sleep(sleepTime);
	::Shell_NotifyIcon(NIM_DELETE, &nid);
}

void SciTEWin::SettingChanged(WPARAM wParam, LPARAM lParam) {
	if (lParam) {
		const GUI::gui_string_view sv(PtrParam<const wchar_t *>(lParam));
		if (sv == L"ImmersiveColorSet") {
			CheckAppearanceChanged();
		}
	}
	wEditor.Send(WM_SETTINGCHANGE, wParam, lParam);
	wOutput.Send(WM_SETTINGCHANGE, wParam, lParam);
}

void SciTEWin::SysColourChanged(WPARAM wParam, LPARAM lParam) {
	CheckAppearanceChanged();
	wEditor.Send(WM_SYSCOLORCHANGE, wParam, lParam);
	wOutput.Send(WM_SYSCOLORCHANGE, wParam, lParam);
}

void SciTEWin::ScaleChanged(WPARAM wParam, LPARAM lParam) {
	const int scale = LOWORD(wParam) * 100 / 96;
	if (SetScaleFactor(scale)) {
		wEditor.Send(WM_DPICHANGED, wParam, lParam);
		wOutput.Send(WM_DPICHANGED, wParam, lParam);
		ReloadProperties();
		const RECT *rect = PtrParam<const RECT *>(lParam);
		::SetWindowPos(MainHWND(), {}, rect->left, rect->top, rect->right - rect->left, rect->bottom - rect->top,
			SWP_NOZORDER | SWP_NOACTIVATE);

		if (!fnSystemParametersInfoForDpi) {
			fnSystemParametersInfoForDpi = DLLFunction<SystemParametersInfoForDpiSig>(
				L"user32.dll", "SystemParametersInfoForDpi");
		}

		if (fnSystemParametersInfoForDpi) {
			LOGFONTW lfIconTitle{};
			if (fnSystemParametersInfoForDpi(SPI_GETICONTITLELOGFONT, sizeof(lfIconTitle),
				&lfIconTitle, FALSE, LOWORD(wParam))) {
				const HFONT fontTabsPrevious = fontTabs;
				fontTabs = ::CreateFontIndirectW(&lfIconTitle);
				SetWindowFont(HwndOf(wTabBar), fontTabs, 0);
				::DeleteObject(fontTabsPrevious);
				SizeSubWindows();
			}
		}
	}
}

inline bool KeyMatch(const std::string &sKey, int keyval, int modifiers) {
	return SciTEKeys::MatchKeyCode(
		       SciTEKeys::ParseKeyCode(sKey), keyval, modifiers);
}

LRESULT SciTEWin::KeyDown(WPARAM wParam) {
	// Look through lexer menu
	const SA::KeyMod modifiers =
		(IsKeyDown(VK_SHIFT) ? SA::KeyMod::Shift : SA::KeyMod::Norm) |
		(IsKeyDown(VK_CONTROL) ? SA::KeyMod::Ctrl : SA::KeyMod::Norm) |
		(IsKeyDown(VK_MENU) ? SA::KeyMod::Alt : SA::KeyMod::Norm);

	const int keyVal = static_cast<int>(wParam);
	const int modifierAsInt = static_cast<int>(modifiers);

#ifndef RB_ONKEY
	if (extender && extender->OnKey(keyVal, modifierAsInt))
		return 1l;
#else
	//!-start-[OnKey]
	if (extender) {
		char ch[4]{};
		static bool sPrevIsDeadKey = false;
		if (/*bool bIsDeadKey =*/ MapVirtualKey(static_cast<UINT>(wParam), 2) & 0x80008000) {
			//sPrevIsDeadKey == true ? sPrevIsDeadKey = false : sPrevIsDeadKey = true;
			sPrevIsDeadKey = !sPrevIsDeadKey;
		}
		else {
			if (sPrevIsDeadKey == false) {
				UINT uFlags = 1;
				if (IsKeyDown(VK_MENU) && wParam >= VK_NUMPAD0 && wParam <= VK_NUMPAD9) {
					uFlags = 0;
				}

				unsigned char masKS[256]{};
				if (::GetKeyboardState(masKS) && ::ToAscii(static_cast<UINT>(wParam), MapVirtualKey(static_cast<UINT>(wParam), MAPVK_VK_TO_VSC), masKS, (LPWORD)ch, uFlags) != 1) {
					ch[0] = 0;
				}
			}
			sPrevIsDeadKey = false;
		}

		if (extender->OnKey(static_cast<int>(wParam), modifierAsInt, ch[0])) {
			return 1l;
		}
	}
	//!-end-[OnKey]
#endif // !RB_ONKEY

	for (unsigned int j = 0; j < languageMenu.size(); j++) {
		if (KeyMatch(languageMenu[j].menuKey, keyVal, modifierAsInt)) {
			SciTEBase::MenuCommand(IDM_LANGUAGE + j);
			return 1l;
		}
	}

	// loop through the Tools menu's active commands.
	HMENU hMenu = ::GetMenu(MainHWND());
	HMENU hToolsMenu = ::GetSubMenu(hMenu, menuTools);
	for (int tool = 0; tool < toolMax; ++tool) {
		MENUITEMINFO mii {};
		mii.cbSize = sizeof(MENUITEMINFO);
		mii.fMask = MIIM_DATA;
		if (::GetMenuItemInfo(hToolsMenu, IDM_TOOLS+tool, FALSE, &mii) && mii.dwItemData) {
			if (SciTEKeys::MatchKeyCode(static_cast<long>(mii.dwItemData), keyVal, modifierAsInt)) {
				SciTEBase::MenuCommand(IDM_TOOLS+tool);
				return 1l;
			}
		}
	}

	// loop through the keyboard short cuts defined by user.. if found
	// exec it the command defined
	for (const ShortcutItem &scut : shortCutItemList) {
		if (KeyMatch(scut.menuKey, keyVal, modifierAsInt)) {
			const int commandNum = SciTEBase::GetMenuCommandAsInt(scut.menuCommand);
			if (commandNum != -1) {
				// its possible that the command is for scintilla directly
				// all scintilla commands are larger then 2000
#ifdef RB_TOOLS_MAX
				if (commandNum < 2000 || (commandNum > IDM_TOOLS && commandNum < IDM_TOOLS + toolMax)) { //!-change-[ToolsMax]
#else
				if (commandNum < 2000) {
#endif //RB_TOOLS_MAX
					SciTEBase::MenuCommand(commandNum);
				} else {
					PaneFocused().Call(static_cast<SA::Message>(commandNum));
				}
				return 1l;
			}
		}
	}

	return 0;
}

LRESULT SciTEWin::KeyUp(WPARAM wParam) {
	if (wParam == VK_CONTROL) {
		EndStackedTabbing();
	}
	return 0;
}

#ifndef RB_ExtContextMenu
//!-remove-[ExtendedContextMenu]
void SciTEWin::AddToPopUp(const char *label, int cmd, bool enabled) {
	GUI::gui_string localised = localiser.Text(label);
	HMENU menu = static_cast<HMENU>(popup.GetID());
	if (localised.empty())
		::AppendMenuW(menu, MF_SEPARATOR, 0, L"");
	else if (enabled)
		::AppendMenuW(menu, MF_STRING, cmd, localised.c_str());
	else
		::AppendMenuW(menu, MF_STRING | MF_DISABLED | MF_GRAYED, cmd, localised.c_str());
}
#endif // !RB_ExtContextMenu

LRESULT SciTEWin::ContextMenuMessage(UINT iMessage, WPARAM wParam, LPARAM lParam) {
	GUI::ScintillaWindow *w = &wEditor;
	GUI::Point pt = PointFromLong(lParam);
	if ((pt.x == -1) && (pt.y == -1)) {
		// Caused by keyboard so display menu near caret
		if (wOutput.HasFocus())
			w = &wOutput;
		const SA::Position position = w->CurrentPos();
		pt.x = w->PointXFromPosition(position);
		pt.y = w->PointYFromPosition(position);
		POINT spt = {pt.x, pt.y};
		::ClientToScreen(HwndOf(*w), &spt);
		pt = GUI::Point(spt.x, spt.y);
	} else {
		const GUI::Rectangle rcEditor = wEditor.GetPosition();
		if (!rcEditor.Contains(pt)) {
			const GUI::Rectangle rcOutput = wOutput.GetPosition();
			if (rcOutput.Contains(pt)) {
				w = &wOutput;
			} else {	// In frame so use default.
				return ::DefWindowProc(MainHWND(), iMessage, wParam, lParam);
			}
		}
	}
	menuSource = ::GetDlgCtrlID(HwndOf(*w));
	const GUI::Point ptClient = ClientFromScreen(HwndOf(*w), pt);
	ContextMenu(*w, pt, ptClient, wSciTE);
	return 0;
}

void SciTEWin::CheckForScintillaFailure(SA::Status statusFailure) noexcept {
	static int boxesVisible = 0;
	if ((statusFailure > SA::Status::Ok) && (boxesVisible == 0)) {
		boxesVisible++;
		constexpr size_t bufferSize = 200;
		// Fixed size stack buffer in case dynamic memory exhausted
		wchar_t buff[bufferSize] = L"";
		if (statusFailure == SA::Status::BadAlloc) {
			wcscpy(buff, L"Memory exhausted.");
		} else {
			swprintf(buff, std::size(buff), L"Scintilla failed with status %d.", static_cast<int>(statusFailure));
		}
		wcscat(buff, L" SciTE will now close.");
		::MessageBoxW(MainHWND(), buff, L"Failure in Scintilla", MB_OK | MB_ICONERROR | MB_APPLMODAL);
		exit(FALSE);
	}
}

LRESULT SciTEWin::WndProc(UINT iMessage, WPARAM wParam, LPARAM lParam) {
	try {
		const LRESULT uim = uniqueInstance.CheckMessage(iMessage, wParam, lParam);
		if (uim != 0) {
			return uim;
		}

		switch (iMessage) {

		case WM_CREATE:
			Creation();
			break;

		case WM_COMMAND:
			Command(wParam, lParam);
			break;

		case WM_CONTEXTMENU:
			return ContextMenuMessage(iMessage, wParam, lParam);

		case WM_ENTERMENULOOP:
			if (!wParam)
				menuSource = 0;
			break;

		case WM_SYSCOMMAND:
			if ((wParam == SC_MINIMIZE) && props.GetInt("minimize.to.tray")) {
				MinimizeToTray();
				return 0;
			}
			return ::DefWindowProc(MainHWND(), iMessage, wParam, lParam);

		case SCITE_TRAY:
			if (lParam == WM_LBUTTONDOWN) {
				RestoreFromTray();
				::ShowWindow(MainHWND(), SW_RESTORE);
				::FlashWindow(MainHWND(), FALSE);
			}
			break;

#ifdef RB_NODBCLK
			//!-start-[new_on_dbl_clk]
		case WM_LBUTTONDBLCLK:
			::SendMessage(MainHWND(), WM_COMMAND, IDM_NEW, 0);
			return 0;
			//!-end-[new_on_dbl_clk]
#endif // RB_NODBCLK

		case SCITE_DROP:
			// Open the files
			while (!dropFilesQueue.empty()) {
				const FilePath file(dropFilesQueue.front());
				dropFilesQueue.pop_front();
				if (file.Exists()) {
					Open(file);
				} else {
					GUI::gui_string msg = LocaliseMessage("Could not open file '^0'.", file.AsText());
					WindowMessageBox(wSciTE, msg);
				}
			}
			break;

		case SCITE_WORKER:
			WorkerCommand(static_cast<int>(wParam), PtrParam<Worker *>(lParam));
			break;

		case SCITE_SHOWOUTPUT:
			SetOutputVisibility(true);
			break;

		case WM_NOTIFY:
			Notify(PtrParam<SCNotification *>(lParam));
			break;

		case WM_KEYDOWN:
			return KeyDown(wParam);

		case WM_KEYUP:
			return KeyUp(wParam);

		case WM_APPCOMMAND:
			switch (GET_APPCOMMAND_LPARAM(lParam)) {
				case APPCOMMAND_BROWSER_BACKWARD:
					return KeyDown(VK_BROWSER_BACK);
				case APPCOMMAND_BROWSER_FORWARD:
					return KeyDown(VK_BROWSER_FORWARD);
				default:
					return ::DefWindowProcW(MainHWND(), iMessage, wParam, lParam);
			}
			return TRUE;

		case WM_SIZE:
			if (wParam != SIZE_MINIMIZED)
				SizeSubWindows();
			break;

		case WM_MOVE:
			wEditor.CallTipCancel();
#ifdef RB_ACCANCELONMOVE
			wEditor.AutoCCancel();
#endif // RB_ACCANCELONMOVE
			break;

		case WM_GETMINMAXINFO: {
				MINMAXINFO *pmmi = PtrParam<MINMAXINFO *>(lParam);
				if (fullScreen) {
					pmmi->ptMaxSize.x = ::GetSystemMetrics(SM_CXSCREEN) +
							    (2 * ::GetSystemMetrics(SM_CXSIZEFRAME));
					pmmi->ptMaxSize.y = ::GetSystemMetrics(SM_CYSCREEN) +
							    ::GetSystemMetrics(SM_CYCAPTION) +
							    ::GetSystemMetrics(SM_CYMENU) +
							    (2 * ::GetSystemMetrics(SM_CYSIZEFRAME));
					pmmi->ptMaxTrackSize.x = pmmi->ptMaxSize.x;
					pmmi->ptMaxTrackSize.y = pmmi->ptMaxSize.y;
					return 0;
				}
				return ::DefWindowProc(MainHWND(), iMessage, wParam, lParam);
			}

		case WM_INITMENU:
			CheckMenus();
			break;

		case WM_CLOSE:
			QuitProgram();
			return 0;

		case WM_QUERYENDSESSION:
			QuitProgram();
			return 1;

		case WM_DESTROY:
			break;

		case WM_SETTINGCHANGE:
			SettingChanged(wParam, lParam);
			break;

		case WM_SYSCOLORCHANGE:
			SysColourChanged(wParam, lParam);
			break;

		case WM_DPICHANGED:
			ScaleChanged(wParam, lParam);
			return ::DefWindowProcW(MainHWND(), iMessage, wParam, lParam);

		case WM_ACTIVATEAPP:
			if (props.GetInt("selection.always.visible", 0) == 0) {
				wEditor.HideSelection(!wParam);
			}
			// Do not want to display dialog yet as may be in middle of system mouse capture
			::PostMessage(MainHWND(), WM_COMMAND, IDM_ACTIVATE, wParam);
			break;

		case WM_ACTIVATE:
			if (wParam != WA_INACTIVE) {
				if (searchStrip.visible)
					searchStrip.Focus();
				else if (findStrip.visible)
					findStrip.Focus();
				else if (replaceStrip.visible)
					replaceStrip.Focus();
				else if (filterStrip.visible)
					filterStrip.Focus();
				else if (userStrip.visible)
					userStrip.Focus();
				else
					::SetFocus(wFocus);
			}
			break;

		case WM_TIMER:
			OnTimer();
			break;

		case WM_DROPFILES:
			DropFiles(PtrParam<HDROP>(wParam));
			break;

		case WM_COPYDATA:
			return uniqueInstance.CopyData(PtrParam<COPYDATASTRUCT *>(lParam));

		default:
			return ::DefWindowProcW(MainHWND(), iMessage, wParam, lParam);
		}
	} catch (const SA::Failure &sf) {
		CheckForScintillaFailure(sf.status);
	}
	return 0;
}

LRESULT CALLBACK SciTEWin::TWndProc(
	HWND hWnd, UINT iMessage, WPARAM wParam, LPARAM lParam) {
	if (iMessage == WM_CREATE) {
		SciTEWin *scitePassed = static_cast<SciTEWin *>(SetWindowPointerFromCreate(hWnd, lParam));
		scitePassed->wSciTE = hWnd;
	}
	// Find C++ object associated with window.
	SciTEWin *scite = static_cast<SciTEWin *>(PointerFromWindow(hWnd));
	// scite will be zero if WM_CREATE not seen yet
	if (scite) {
		return scite->WndProc(iMessage, wParam, lParam);
	}
	return ::DefWindowProcW(hWnd, iMessage, wParam, lParam);
}

LRESULT ContentWin::WndProc(UINT iMessage, WPARAM wParam, LPARAM lParam) {
	try {
		switch (iMessage) {

		case WM_CREATE:
			pSciTEWin->wContent = GetID();
			return ::DefWindowProc(Hwnd(), iMessage, wParam, lParam);

		case WM_COMMAND:
		case WM_NOTIFY:
			return pSciTEWin->WndProc(iMessage, wParam, lParam);

		case WM_PAINT: {
				PAINTSTRUCT ps;
				::BeginPaint(Hwnd(), &ps);
				const GUI::Rectangle rcPaint(ps.rcPaint.left, ps.rcPaint.top, ps.rcPaint.right, ps.rcPaint.bottom);
				Paint(ps.hdc, rcPaint);
				::EndPaint(Hwnd(), &ps);
				return 0;
			}

		case WM_ERASEBKGND: {
				constexpr LONG largeSize = 4000;
				const RECT rc { 0, 0, largeSize, largeSize };
				HBRUSH hbrFace = CreateSolidBrush(::GetSysColor(COLOR_3DFACE));
				::FillRect(PtrParam<HDC>(wParam), &rc, hbrFace);
				::DeleteObject(hbrFace);
				return 0;
			}

		case WM_LBUTTONDOWN:
			pSciTEWin->ptStartDrag = PointFromLong(lParam);
			capturedMouse = true;
			pSciTEWin->heightOutputStartDrag = pSciTEWin->heightOutput;
			::SetCapture(Hwnd());
			break;

		case WM_MOUSEMOVE:
			if (capturedMouse) {
				pSciTEWin->MoveSplit(PointFromLong(lParam));
#ifdef RB_ONMOVESPL
				pSciTEWin->wEditor.Send(WM_PAINT);//+
				pSciTEWin->wOutput.Send(WM_PAINT);//+
#endif // RB_ONMOVESPL
			}
			break;

		case WM_LBUTTONUP:
			if (capturedMouse) {
				pSciTEWin->MoveSplit(PointFromLong(lParam));
				capturedMouse = false;
				::ReleaseCapture();
#ifdef RB_ONMOVESPL
				pSciTEWin->wEditor.Send(WM_PAINT);//+
				pSciTEWin->wOutput.Send(WM_PAINT);//+
#endif // RB_ONMOVESPL
			}
			break;

		case WM_CAPTURECHANGED:
			capturedMouse = false;
			break;

		case WM_SETCURSOR:
			if (ControlIDOfCommand(static_cast<unsigned long>(lParam)) == HTCLIENT) {
				const GUI::Point ptCursor = PointOfCursor();
				const GUI::Rectangle rcScintilla = pSciTEWin->wEditor.GetPosition();
				const GUI::Rectangle rcOutput = pSciTEWin->wOutput.GetPosition();
				if (!rcScintilla.Contains(ptCursor) && !rcOutput.Contains(ptCursor)) {
					::SetCursor(::LoadCursor({}, pSciTEWin->splitVertical ? IDC_SIZEWE : IDC_SIZENS));
					return TRUE;
				}
			}
			return ::DefWindowProc(Hwnd(), iMessage, wParam, lParam);

		default:
			return ::DefWindowProc(Hwnd(), iMessage, wParam, lParam);

		}
	} catch (...) {
	}
	return 0;
}

// Convert String from UTF-8 to doc encoding
std::string SciTEWin::EncodeString(const std::string &s) {
	UINT codePageDocument = wEditor.CodePage();

	if (codePageDocument != SA::CpUtf8) {
		codePageDocument = CodePageFromCharSet(characterSet, codePageDocument);
		std::wstring sWide = StringDecode(s, CP_UTF8);
		return StringEncode(sWide, codePageDocument);
	}
	return SciTEBase::EncodeString(s);
}

// Convert String from doc encoding to UTF-8
std::string SciTEWin::GetRangeInUIEncoding(GUI::ScintillaWindow &win, SA::Span span) {
	std::string s = SciTEBase::GetRangeInUIEncoding(win, span);

	UINT codePageDocument = wEditor.CodePage();

	if (codePageDocument != SA::CpUtf8) {
		codePageDocument = CodePageFromCharSet(characterSet, codePageDocument);
		std::wstring sWide = StringDecode(s, codePageDocument);
		return StringEncode(sWide, CP_UTF8);
	}
	return s;
}

uintptr_t SciTEWin::EventLoop() {
	MSG msg {};
	msg.wParam = 0;
	BOOL going = TRUE;
	while (going) {
		if (needIdle) {
			const BOOL haveMessage = PeekMessageW(&msg, {}, 0, 0, PM_NOREMOVE);
			if (!haveMessage) {
				OnIdle();
				continue;
			}
		}
		going = ::GetMessageW(&msg, {}, 0, 0);
		if (going > 0) {
			if (!ModelessHandler(&msg)) {
				if (!GetID() ||
						::TranslateAcceleratorW(static_cast<HWND>(GetID()), hAccTable, &msg) == 0) {
					::TranslateMessage(&msg);
					::DispatchMessageW(&msg);
				}
			}
		}
	}
	return msg.wParam;
}

namespace {

void RestrictDLLPath() noexcept {
	// Try to limit the locations where DLLs will be loaded from to prevent binary planting.
	// That is where a bad DLL is placed in the current directory or in the PATH.
	using SetDefaultDllDirectoriesSig = BOOL(WINAPI *)(DWORD DirectoryFlags);
	using SetDllDirectorySig = BOOL(WINAPI *)(LPCTSTR lpPathName);
	HMODULE kernel32 = ::GetModuleHandleW(L"kernel32.dll");
	if (kernel32) {
		// SetDefaultDllDirectories is stronger, limiting search path to just the application and
		// system directories but is only available on Windows 8+
		SetDefaultDllDirectoriesSig SetDefaultDllDirectoriesFn =
			DLLFunction<SetDefaultDllDirectoriesSig>(
				kernel32, "SetDefaultDllDirectories");
		if (SetDefaultDllDirectoriesFn) {
			SetDefaultDllDirectoriesFn(LOAD_LIBRARY_SEARCH_APPLICATION_DIR | LOAD_LIBRARY_SEARCH_SYSTEM32);
		} else {
			SetDllDirectorySig SetDllDirectoryFn =
				DLLFunction<SetDllDirectorySig>(kernel32, "SetDllDirectoryW");
			if (SetDllDirectoryFn) {
				// For security, remove current directory from the DLL search path
				SetDllDirectoryFn(L"");
			}
		}
	}
}

}

#if defined(_MSC_VER) && defined(_PREFAST_)
// Stop warning for WinMain. Microsoft headers have annotations and MinGW don't.
#pragma warning(disable: 28251)
#endif

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE, LPWSTR, int) {

	RestrictDLLPath();

	if (!SetScitePath()) {
		::MessageBoxW({}, L"Failed to set SciTE path", L"Error", MB_OK | MB_ICONERROR);
		return 1;
	}

#ifndef NO_EXTENSIONS
	MultiplexExtension multiExtender;

#ifndef NO_LUA
	multiExtender.RegisterExtension(LuaExtension::Instance());
#endif

#ifndef NO_FILER
	multiExtender.RegisterExtension(DirectorExtension::Instance());
#endif
#endif

	SciTEWin::Register(hInstance);
	Lexilla::SetDefaultDirectory(GetSciTEPath(FilePath()).AsUTF8());
#ifdef STATIC_BUILD
	Scintilla_RegisterClasses(hInstance);
	Lexilla::SetDefault(CreateLexer);
#else

	HMODULE hmod = ::LoadLibrary(scintillaName);
	if (!hmod) {
		GUI::gui_string explanation = scintillaName;
		explanation += L" could not be loaded.  SciTE will now close";
		::MessageBoxW({}, explanation.c_str(),
			     L"Error loading Scintilla", MB_OK | MB_ICONERROR);
	}
#endif

	uintptr_t result = 0;
	try {
#ifdef NO_EXTENSIONS
		Extension *extender = 0;
#else
		Extension *extender = &multiExtender;
#endif
		SciTEWin MainWind(extender);
		LPTSTR lptszCmdLine = GetCommandLine();
		if (*lptszCmdLine == '\"') {
			lptszCmdLine++;
			while (*lptszCmdLine && (*lptszCmdLine != '\"'))
				lptszCmdLine++;
			if (*lptszCmdLine == '\"')
				lptszCmdLine++;
		} else {
			while (*lptszCmdLine && (*lptszCmdLine != ' '))
				lptszCmdLine++;
		}
		while (*lptszCmdLine == ' ')
			lptszCmdLine++;
		try {
			MainWind.Run(lptszCmdLine);
			// Set the current directory always to the program directory
			// to ensure a opened file directory is never locked.
			GetSciTEPath(FilePath()).SetWorkingDirectory();
			result = MainWind.EventLoop();
		} catch (const SA::Failure &sf) {
			MainWind.CheckForScintillaFailure(sf.status);
		} catch (const std::bad_alloc &) {
			::MessageBoxW({}, L"Allocation failure", L"Failure in SciTE", MB_OK | MB_ICONERROR | MB_APPLMODAL);
		}
		MainWind.Finalise();
	} catch (std::bad_array_new_length &) {
		::MessageBoxW({}, L"Allocation failure", L"Failure to allocate SciTE at start up", MB_OK | MB_ICONERROR | MB_APPLMODAL);
	}

#ifdef STATIC_BUILD
	Scintilla_ReleaseResources();
#else

	if (hmod) {
		::FreeLibrary(hmod);
	}
#endif

	return static_cast<int>(result);
}

#if defined (RB_SUBMENU) || defined (RB_ExtContextMenu)
//!-start-[ExtendedContextMenu]
void MenuEx::CreatePopUp() {
	Destroy();
	mid = ::CreatePopupMenu();
}

void MenuEx::Destroy() noexcept {
	if (mid) {
		::DestroyMenu(reinterpret_cast<HMENU>(mid));
		mid = {};
	}
}

void MenuEx::Show(GUI::Point pt, const GUI::Window& w) {
	::TrackPopupMenu(reinterpret_cast<HMENU>(mid),
		0, pt.x - 4, pt.y, 0,
		reinterpret_cast<HWND>(w.GetID()), NULL);
	Destroy();
}

void MenuEx::Add(const GUI::gui_char* label, int cmd, int enabled, const char* mnemonic, int position) const {
	HMENU menu = reinterpret_cast<HMENU>(GetID());
	GUI::gui_string sTextMnemonic = label ? label : GUI_TEXT("");
	long keycode = 0;
	if (mnemonic && *mnemonic) {
		keycode = SciTEKeys::ParseKeyCode(mnemonic);
		if (keycode)
			sTextMnemonic += GUI_TEXT("\t") + GUI::StringFromUTF8(mnemonic);
	}

	UINT flags{};
	if (sTextMnemonic.empty())
		flags = MF_BYPOSITION | MF_SEPARATOR;
	else {
		switch (enabled)
		{
		case 1:
			flags = MF_BYPOSITION | MF_STRING;
			break;
		case 2:
			flags = MF_BYPOSITION | MF_STRING | MF_CHECKED;
			break;
		default:
			flags = MF_BYPOSITION | MF_STRING | MF_DISABLED | MF_GRAYED;
			break;
		}
	}

	::InsertMenuW(menu, (UINT)position, flags, cmd, sTextMnemonic.c_str());

	if (cmd >= IDM_TOOLS) {
		MENUITEMINFO mii{};
		mii.cbSize = sizeof(MENUITEMINFO);
		mii.fMask = MIIM_DATA;
		mii.dwItemData = static_cast<ULONG_PTR>(keycode);
		::SetMenuItemInfo(menu, cmd, FALSE, &mii);
	}
}

void MenuEx::AddSubMenu(const GUI::gui_string_view label, MenuEx& subMenu, int position) const {
	if (label.empty()) return;
	if (UINT_PTR id = reinterpret_cast<UINT_PTR>(subMenu.GetID()))
	{
		HMENU menu = reinterpret_cast<HMENU>(GetID());
		::InsertMenuW(menu, (UINT)position, MF_BYPOSITION | MF_STRING | MF_POPUP, id, label.data());
	}
}

void MenuEx::RemoveItems(int fromID, int toID/*-1*/) const {
	if (GetID() && fromID >= 0) {
		HMENU hMenu = reinterpret_cast<HMENU>(GetID());
		int	ptr = 0, to_check = 0;
		HMENU UMenu[300]{};
		UMenu[ptr++] = hMenu;

		int i;
		do {
			for (i = 0; i < ::GetMenuItemCount(UMenu[to_check]); i++)
				UMenu[ptr++] = ::GetSubMenu(UMenu[to_check], i);
		} while (++to_check <= ptr);

		for (i = ptr - 1; i > 0; i--) {
			while (GetMenuItemCount(UMenu[i]) > 0) ::DeleteMenu(UMenu[i], 0, MF_BYPOSITION);
		}

		for (i = ::GetMenuItemCount(hMenu) - 1; i >= 0; i--) {
			if (::GetMenuItemID(hMenu, i) >= (UINT)fromID && ::GetMenuItemID(hMenu, i) <= (UINT)toID)
				::DeleteMenu(hMenu, i, MF_BYPOSITION);
		}
	}
}

void MenuEx::CheckRadio(int checkID) const
{
	HMENU hMenu = reinterpret_cast<HMENU>(GetID());
	::CheckMenuRadioItem(hMenu, 0, Count() - 1, std::clamp(checkID, 0, Count() - 1), MF_BYPOSITION);
}

int MenuEx::Count() const
{
	HMENU hMenu = reinterpret_cast<HMENU>(GetID());
	return GetMenuItemCount(hMenu);
}
//!-end-[ExtendedContextMenu]
#endif // RB_SUBMENU || RB_ExtContextMenu
