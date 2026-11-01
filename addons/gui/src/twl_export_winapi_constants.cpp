#include <windows.h>
#include <CommCtrl.h>
#include <array>
#include "lua.hpp"

void lua_openconstants(lua_State* L)
{
	struct 	StructName {
		//std::string_view name{};
		const char* name{};
		DWORD value{};
	};
	auto open_constants = [L](const char* export_name, auto&& esc_collection){
		lua_createtable(L, std::size(esc_collection), 0);
		for (const auto& e: esc_collection)
		{
			lua_pushinteger(L, e.value);
			lua_setfield(L, -2, e.name);
		}
		//lua_setglobal(L, export_name); // move to gui
		lua_setfield(L, -2, export_name); // move to gui
	};
	open_constants("ECS", std::to_array<StructName>({
		{ "LEFT",			ES_LEFT },
		{ "CENTER",			ES_CENTER },
		{ "RIGHT",			ES_RIGHT },
		{ "MULTILINE",		ES_MULTILINE },
		{ "UPPERCASE",		ES_UPPERCASE },
		{ "LOWERCASE",		ES_LOWERCASE },
		{ "PASSWORD",		ES_PASSWORD },
		{ "AUTOVSCROLL",		ES_AUTOVSCROLL },
		{ "AUTOHSCROLL",		ES_AUTOHSCROLL },
		{ "NOHIDESEL",		ES_NOHIDESEL },
		{ "OEMCONVERT",		ES_OEMCONVERT },
		{ "READONLY",		ES_READONLY },
		{ "WANTRETURN",		ES_WANTRETURN },
		{ "NUMBER",			ES_NUMBER },
	})); 
	open_constants("CBS", std::to_array<StructName>({
		{ "SIMPLE",				CBS_SIMPLE },
		{ "DROPDOWN",			CBS_DROPDOWN },
		{ "DROPDOWNLIST",		CBS_DROPDOWNLIST },
		{ "OWNERDRAWFIXED",		CBS_OWNERDRAWFIXED },
		{ "OWNERDRAWVARIABLE",	CBS_OWNERDRAWVARIABLE },
		{ "AUTOHSCROLL",		CBS_AUTOHSCROLL },
		{ "OEMCONVERT",			CBS_OEMCONVERT },
		{ "SORT",				CBS_SORT },
		{ "HASSTRINGS",			CBS_HASSTRINGS },
		{ "NOINTEGRALHEIGHT",	CBS_NOINTEGRALHEIGHT },
		{ "DISABLENOSCROLL",	CBS_DISABLENOSCROLL },
		{ "UPPERCASE",			CBS_UPPERCASE },
		{ "LOWERCASE",			CBS_LOWERCASE },
	})); 
	open_constants("TBS", std::to_array<StructName>({
		{ "AUTOTICKS",		TBS_AUTOTICKS },
		{ "VERT",			TBS_VERT },
		{ "HORZ",			TBS_HORZ },
		{ "TOP",			TBS_TOP },
		{ "BOTTOM",			TBS_BOTTOM },
		{ "LEFT",			TBS_LEFT },
		{ "RIGHT",			TBS_RIGHT },
		{ "BOTH",			TBS_BOTH },
		{ "NOTICKS",		TBS_NOTICKS },
		{ "ENABLESELRANGE",	TBS_ENABLESELRANGE },
		{ "FIXEDLENGTH",	TBS_FIXEDLENGTH },
		{ "NOTHUMB",		TBS_NOTHUMB },
		{ "TOOLTIPS",		TBS_TOOLTIPS },
		{ "REVERSED",		TBS_REVERSED },
		{ "DOWNISLEFT",		TBS_DOWNISLEFT },
	})); 
	open_constants("SS", std::to_array<StructName>({
		{ "LEFT",				SS_LEFT },
		{ "CENTER",				SS_CENTER },
		{ "RIGHT",				SS_RIGHT },
		{ "ICON",				SS_ICON },
		{ "BLACKRECT",			SS_BLACKRECT },
		{ "GRAYRECT",			SS_GRAYRECT },
		{ "WHITERECT",			SS_WHITERECT },
		{ "BLACKFRAME",			SS_BLACKFRAME },
		{ "GRAYFRAME",			SS_GRAYFRAME },
		{ "WHITEFRAME",			SS_WHITEFRAME },
		{ "USERITEM",			SS_USERITEM },
		{ "SIMPLE",				SS_SIMPLE },
		{ "LEFTNOWORDWRAP",		SS_LEFTNOWORDWRAP },
		{ "OWNERDRAW",			SS_OWNERDRAW },
		{ "BITMAP",				SS_BITMAP },
		{ "ENHMETAFILE",			SS_ENHMETAFILE },
		{ "ETCHEDHORZ",			SS_ETCHEDHORZ },
		{ "ETCHEDVERT",			SS_ETCHEDVERT },
		{ "ETCHEDFRAME",			SS_ETCHEDFRAME },
		{ "TYPEMASK",			SS_TYPEMASK },
		{ "REALSIZECONTROL",		SS_REALSIZECONTROL },
		{ "NOPREFIX",			SS_NOPREFIX },
		{ "NOTIFY",				SS_NOTIFY },
		{ "CENTERIMAGE",			SS_CENTERIMAGE },
		{ "RIGHTJUST",			SS_RIGHTJUST },
		{ "REALSIZEIMAGE",		SS_REALSIZEIMAGE },
		{ "SUNKEN",				SS_SUNKEN },
		{ "EDITCONTROL",			SS_EDITCONTROL },
		{ "ENDELLIPSIS",			SS_ENDELLIPSIS },
		{ "PATHELLIPSIS",		SS_PATHELLIPSIS },
		{ "WORDELLIPSIS",		SS_WORDELLIPSIS },
		{ "ELLIPSISMASK",		SS_ELLIPSISMASK },
	}));	
	open_constants("TVS", std::to_array<StructName>({
		{ "HASBUTTONS",			TVS_HASBUTTONS },
		{ "HASLINES",			TVS_HASLINES },
		{ "LINESATROOT",		TVS_LINESATROOT },
		{ "EDITLABELS",			TVS_EDITLABELS },
		{ "DISABLEDRAGDROP",	TVS_DISABLEDRAGDROP },
		{ "SHOWSELALWAYS",		TVS_SHOWSELALWAYS },
		{ "RTLREADING",			TVS_RTLREADING },
		{ "NOTOOLTIPS",			TVS_NOTOOLTIPS },
		{ "CHECKBOXES",			TVS_CHECKBOXES },
		{ "TRACKSELECT",		TVS_TRACKSELECT },
		{ "SINGLEEXPAND",		TVS_SINGLEEXPAND },
		{ "INFOTIP",			TVS_INFOTIP },
		{ "FULLROWSELECT",		TVS_FULLROWSELECT },
		{ "NOSCROLL",			TVS_NOSCROLL },
		{ "NONEVENHEIGHT",		TVS_NONEVENHEIGHT },
		{ "NOHSCROLL",			TVS_NOHSCROLL },
	})); 	
	open_constants("UDS", std::to_array<StructName>({
		{ "WRAP",			UDS_WRAP },
		{ "SETBUDDYINT",	UDS_SETBUDDYINT },
		{ "ALIGNRIGHT",		UDS_ALIGNRIGHT },
		{ "ALIGNLEFT",		UDS_ALIGNLEFT },
		{ "AUTOBUDDY",		UDS_AUTOBUDDY },
		{ "ARROWKEYS",		UDS_ARROWKEYS },
		{ "HORZ",			UDS_HORZ },
		{ "NOTHOUSANDS",	UDS_NOTHOUSANDS },
		{ "HOTTRACK",		UDS_HOTTRACK },
	}));  	
	open_constants("PS", std::to_array<StructName>({
		{ "SOLID",			PS_SOLID },
		{ "DASH",			PS_DASH },
		{ "DOT",				PS_DOT },
		{ "DASHDOT",			PS_DASHDOT },
		{ "DASHDOTDOT",		PS_DASHDOTDOT },
		{ "NULL",			PS_NULL },
		{ "INSIDEFRAME",		PS_INSIDEFRAME },
		{ "USERSTYLE",		PS_USERSTYLE },
		{ "ALTERNATE",		PS_ALTERNATE },
	}));   	
	open_constants("HS", std::to_array<StructName>({
		{ "HORIZONTAL",		HS_HORIZONTAL },
		{ "VERTICAL",		HS_VERTICAL },
		{ "FDIAGONAL",		HS_FDIAGONAL },
		{ "BDIAGONAL",		HS_BDIAGONAL },
		{ "CROSS",			HS_CROSS },
		{ "DIAGCROSS",		HS_DIAGCROSS },
	}));   	
	open_constants("SO", std::to_array<StructName>({
		{ "WHITE_BRUSH",		WHITE_BRUSH },
		{ "LTGRAY_BRUSH",		LTGRAY_BRUSH },
		{ "GRAY_BRUSH",			GRAY_BRUSH },
		{ "DKGRAY_BRUSH",		DKGRAY_BRUSH },
		{ "BLACK_BRUSH",		BLACK_BRUSH },
		{ "NULL_BRUSH",			NULL_BRUSH },
		{ "HOLLOW_BRUSH",		HOLLOW_BRUSH },
		{ "WHITE_PEN",			WHITE_PEN },
		{ "BLACK_PEN",			BLACK_PEN },
		{ "NULL_PEN",			NULL_PEN },
		{ "OEM_FIXED_FONT",			OEM_FIXED_FONT },
		{ "ANSI_FIXED_FONT",		ANSI_FIXED_FONT },
		{ "ANSI_VAR_FONT",			ANSI_VAR_FONT },
		{ "SYSTEM_FONT",			SYSTEM_FONT },
		{ "DEVICE_DEFAULT_FONT",	DEVICE_DEFAULT_FONT },
		{ "DEFAULT_PALETTE",		DEFAULT_PALETTE },
		{ "SYSTEM_FIXED_FONT",		SYSTEM_FIXED_FONT },
	}));
	open_constants("TA", std::to_array<StructName>({
		{ "NOUPDATECP",		TA_NOUPDATECP },
		{ "UPDATECP",		TA_UPDATECP },
		{ "LEFT",			TA_LEFT },
		{ "RIGHT",			TA_RIGHT },
		{ "CENTER",			TA_CENTER },
		{ "TOP",			TA_TOP },
		{ "BOTTOM",			TA_BOTTOM },
		{ "BASELINE",		TA_BASELINE },
		{ "V_BASELINE",		VTA_BASELINE },
		{ "V_LEFT",			VTA_LEFT },
		{ "V_RIGHT",		VTA_RIGHT },
		{ "V_CENTER",		VTA_CENTER },
		{ "V_BOTTOM",		VTA_BOTTOM },
		{ "V_TOP",			VTA_TOP },
	}));
}