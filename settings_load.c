/****************************************************************************/
/*                                                                          */
/*   metapad 3.6+                                                           */
/*                                                                          */
/*   Copyright (C) 2021 SoBiT Corp                                          */
/*   Copyright (C) 2013 Mario Rugiero                                       */
/*   Copyright (C) 1999-2011 Alexander Davidson                             */
/*                                                                          */
/*   This program is free software: you can redistribute it and/or modify   */
/*   it under the terms of the GNU General Public License as published by   */
/*   the Free Software Foundation, either version 3 of the License, or      */
/*   (at your option) any later version.                                    */
/*                                                                          */
/*   This program is distributed in the hope that it will be useful,        */
/*   but WITHOUT ANY WARRANTY; without even the implied warranty of         */
/*   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the          */
/*   GNU General Public License for more details.                           */
/*                                                                          */
/*   You should have received a copy of the GNU General Public License      */
/*   along with this program.  If not, see <http://www.gnu.org/licenses/>.  */
/*                                                                          */
/****************************************************************************/

/**
 * @file settings_load.c
 * @brief Settings loading functions.
 */

#include "pch.h"

/**
 * Load a binary option.
 *
 * @param hKey A handle to an open registry key. If NULL, loads the option from an ini file.
 * @param name Name of the value to get.
 * @param lpData Pointer to the place to store the data.
 * @param cbData The size of lpData, in bytes.
 * @return TRUE if the value was loaded successfully, FALSE otherwise.
 */
static void LoadOptionBinary(HKEY hKey, LPCTSTR name, LPBYTE lpData, DWORD cbData)
{
	if (hKey) {
		RegQueryValueEx(hKey, name, NULL, NULL, lpData, &cbData);
	}
	else {
		// The INI file holds the value in base64, 4 characters for every 3 bytes, so twice cbData
		// characters hold it. A longer value is cut off, and only its first cbData bytes are kept.
		UINT cch = (cbData + 1) * 2;
		LPTSTR szBuffer = (LPTSTR)HeapAlloc(globalHeap, HEAP_ZERO_MEMORY, cch * sizeof(TCHAR));
		LPBYTE bin = (LPBYTE)HeapAlloc(globalHeap, 0, cch);	//at most a byte for each character
		if (szBuffer && bin) {
			EncodeBase(64, lpData, szBuffer, cbData, NULL);
			if (GetPrivateProfileString(GetString(STR_OPTIONS), name, szBuffer, szBuffer, cch, SCNUL(szMetapadIni)) > 0) {
				INT len = DecodeBase(64, szBuffer, bin, -1, 0, 1, TRUE, NULL);
				if (len > 0)
					CopyMemory(lpData, bin, MIN((DWORD)len, cbData));
			}
		}
		FREE(szBuffer);
		FREE(bin);
	}
}

static int CALLBACK FoundFont(const LOGFONT* lf, const TEXTMETRIC* tm, DWORD type, LPARAM lParam)
{
	UNREFERENCED_PARAMETER(lf);
	UNREFERENCED_PARAMETER(tm);
	UNREFERENCED_PARAMETER(type);
	*(BOOL*)lParam = TRUE;
	return 0;	//one is enough
}

/** Whether a font family is installed. */
static BOOL IsFontInstalled(LPCTSTR face)
{
	LOGFONT lf;
	BOOL found = FALSE;
	HDC dc = GetDC(NULL);

	if (!dc)
		return FALSE;
	ZeroMemory(&lf, sizeof(lf));
	lf.lfCharSet = DEFAULT_CHARSET;
	StringCchCopy(lf.lfFaceName, ARRLEN(lf.lfFaceName), face);
	EnumFontFamiliesEx(dc, &lf, (FONTENUMPROC)FoundFont, (LPARAM)&found, 0);
	ReleaseDC(NULL, dc);
	return found;
}

/**
 * Loads a setting that metapad stored under another name and with the opposite meaning
 * (bNoSmartHome for bSmartHome). The old name is read only when the new one is missing: in
 * settings imported from metapad's registry key, and in a metapad.ini renamed for Metapad X.
 *
 * @param hKey A handle to an open registry key. If NULL, loads the option from an ini file.
 * @param id The string ID of the setting's name.
 * @param legacyName The name metapad stored the opposite value under.
 * @param value The setting, which keeps its value if neither name is stored.
 */
static void LoadOptionRenamed(HKEY hKey, WORD id, LPCTSTR legacyName, BOOL* value)
{
	BOOL legacy;

	if (!LoadOptionNumeric(hKey, GetString(id), (LPBYTE)value, sizeof(BOOL)) &&
		LoadOptionNumeric(hKey, legacyName, (LPBYTE)&legacy, sizeof(BOOL)))
		*value = !legacy;
}

/**
 * Load metapad's options.
 */
void LoadOptions(void) {
	HKEY key = NULL;
	DWORD dwBufferSize;
	TCHAR keyname[20];
	int i;

	options.nTabStops = 4;
	options.rMargins.top = options.rMargins.bottom = options.rMargins.left = options.rMargins.right = 500;
	options.nLaunchSave = 0;
	options.bFindAutoWrap = options.bSaveWindowPlacement = options.bLaunchClose = options.bQuickExit = TRUE;
	options.bCaptionDir = FALSE;
	options.bAutoIndent = TRUE;
	options.bInsertSpaces = FALSE;
	options.bSystemColours = TRUE;
	options.bSystemColours2 = TRUE;
	options.bSaveMenuSettings = TRUE;
	options.bSaveDirectory = TRUE;
	options.bSmartHome = TRUE;
	options.bAutoSaveExt = TRUE;
	options.bContextCursor = FALSE;
	options.bCurrentFindFont = FALSE;
	options.bPrintWithSecondaryFont = FALSE;
	options.bSaveHistory = TRUE;
	options.bFindAutoSelect = TRUE;
	options.bKeepRecovery = TRUE;
	options.bFaves = TRUE;

	ZeroMemory(&options.PrimaryFont, sizeof(LOGFONT));
	// The primary font is Consolas 11 pt until the user chooses another: Windows 10 and 11 always
	// have it, and it is Notepad's font. (The stock fixed-width font, nPrimaryFont 0, is a bitmap font.)
	options.nPrimaryFont = 1;
	options.PrimaryFont.lfHeight = FontHeightFromPoints(110);
	options.PrimaryFont.lfWeight = FW_NORMAL;
	options.PrimaryFont.lfCharSet = DEFAULT_CHARSET;
	options.PrimaryFont.lfPitchAndFamily = FIXED_PITCH | FF_MODERN;
	StringCchCopy(options.PrimaryFont.lfFaceName, ARRLEN(options.PrimaryFont.lfFaceName), _T("Consolas"));
	// The secondary font is Cascadia Mono 11 pt, Windows Terminal's font, which Windows 11 has. Windows 10
	// doesn't, so there it is Consolas. (The stock ANSI fixed-width font, nSecondaryFont 0, is a bitmap font.)
	options.nSecondaryFont = 1;
	options.SecondaryFont = options.PrimaryFont;
	if (IsFontInstalled(_T("Cascadia Mono")))
		StringCchCopy(options.SecondaryFont.lfFaceName, ARRLEN(options.SecondaryFont.lfFaceName), _T("Cascadia Mono"));
	ZeroMemory(&options.MacroArray, sizeof(options.MacroArray));
	options.szFavDir = NULL;
	options.szQuote = NULL;
	options.szCustomDate = NULL;
	options.szCustomDate2 = NULL;
	options.szArgs = NULL;
	options.szArgs2 = NULL;
	options.szBrowser = NULL;
	options.szBrowser2 = NULL;
	options.szLangPlugin = NULL;
	options.bShowGotoOffset = TRUE;
	options.bRecentOnOwn = FALSE;
	options.bInsertTime = TRUE;
	options.bWarningPrompts = TRUE;
	options.bDigitGrp = TRUE;
	options.bStickyWindow = FALSE;
	options.bReadOnlyMenu = FALSE;
	//options.nStatusFontWidth = 16;
	options.nSelectionMarginWidth = 10;
	options.nMaxMRU = 8;
	options.nFormat = FC_ENC_ANSI | (FC_LFMT_DOS << 16);
	options.nTransparentPct = 25;
	options.nAppTheme = APPTHEME_SYSTEM;
	options.BackColour = GetSysColor(COLOR_WINDOW);
	options.FontColour = GetSysColor(COLOR_WINDOWTEXT);
	options.BackColour2 = GetSysColor(COLOR_WINDOW);
	options.FontColour2 = GetSysColor(COLOR_WINDOWTEXT);

	options.bAlwaysShowScrollbars = TRUE;
	options.bLinkDoubleClick = FALSE;
	options.bUndoBufferPrompt = TRUE;

	if (!g_bIniMode) {
		if (RegOpenKeyEx(HKEY_CURRENT_USER, GetString(STR_REGKEY), 0, KEY_ALL_ACCESS, &key) != ERROR_SUCCESS) {
			//ReportLastError();
			//return;
			key = NULL;
		}
	}

	dwBufferSize = sizeof(int);
	LoadOptionRenamed(key, IDSS_SHOWGOTOOFFSET, _T("bHideGotoOffset"), &options.bShowGotoOffset);
	LoadOptionNumeric(key, GetString(IDSS_SYSTEMCOLOURS), (LPBYTE)&options.bSystemColours, dwBufferSize);
	LoadOptionNumeric(key, GetString(IDSS_SYSTEMCOLOURS2), (LPBYTE)&options.bSystemColours2, dwBufferSize);
	LoadOptionRenamed(key, IDSS_SMARTHOME, _T("bNoSmartHome"), &options.bSmartHome);
	LoadOptionRenamed(key, IDSS_AUTOSAVEEXT, _T("bNoAutoSaveExt"), &options.bAutoSaveExt);
	LoadOptionNumeric(key, GetString(IDSS_CONTEXTCURSOR), (LPBYTE)&options.bContextCursor, dwBufferSize);
	LoadOptionNumeric(key, GetString(IDSS_CURRENTFINDFONT), (LPBYTE)&options.bCurrentFindFont, dwBufferSize);
	LoadOptionNumeric(key, GetString(IDSS_PRINTWITHSECONDARYFONT), (LPBYTE)&options.bPrintWithSecondaryFont, dwBufferSize);
	LoadOptionRenamed(key, IDSS_SAVEHISTORY, _T("bNoSaveHistory"), &options.bSaveHistory);
	LoadOptionRenamed(key, IDSS_FINDAUTOSELECT, _T("bNoFindAutoSelect"), &options.bFindAutoSelect);
	LoadOptionNumeric(key, GetString(IDSS_KEEPRECOVERY), (LPBYTE)&options.bKeepRecovery, dwBufferSize);
	LoadOptionNumeric(key, GetString(IDSS_RECENTONOWN), (LPBYTE)&options.bRecentOnOwn, dwBufferSize);
	LoadOptionRenamed(key, IDSS_INSERTTIME, _T("bDontInsertTime"), &options.bInsertTime);
	LoadOptionRenamed(key, IDSS_WARNINGPROMPTS, _T("bNoWarningPrompt"), &options.bWarningPrompts);
	LoadOptionNumeric(key, GetString(IDSS_DIGITGRP), (LPBYTE)&options.bDigitGrp, dwBufferSize);
	LoadOptionNumeric(key, GetString(IDSS_APPTHEME), (LPBYTE)&options.nAppTheme, sizeof(UINT));
	if (options.nAppTheme > APPTHEME_DARK) options.nAppTheme = APPTHEME_SYSTEM;
	LoadOptionNumeric(key, GetString(IDSS_STICKYWINDOW), (LPBYTE)&options.bStickyWindow, dwBufferSize);
	LoadOptionNumeric(key, GetString(IDSS_READONLYMENU), (LPBYTE)&options.bReadOnlyMenu, dwBufferSize);
	LoadOptionNumeric(key, GetString(IDSS_SELECTIONMARGINWIDTH), (LPBYTE)&options.nSelectionMarginWidth, dwBufferSize);
	LoadOptionNumeric(key, GetString(IDSS_MAXMRU), (LPBYTE)&options.nMaxMRU, dwBufferSize);
	LoadOptionNumeric(key, GetString(IDSS_FORMAT), (LPBYTE)&options.nFormat, sizeof(DWORD));
	LoadOptionNumeric(key, GetString(IDSS_TRANSPARENTPCT), (LPBYTE)&options.nTransparentPct, dwBufferSize);
	LoadOptionRenamed(key, IDSS_CAPTIONDIR, _T("bNoCaptionDir"), &options.bCaptionDir);
	LoadOptionNumeric(key, GetString(IDSS_AUTOINDENT), (LPBYTE)&options.bAutoIndent, dwBufferSize);
	LoadOptionNumeric(key, GetString(IDSS_INSERTSPACES), (LPBYTE)&options.bInsertSpaces, dwBufferSize);
	LoadOptionNumeric(key, GetString(IDSS_FINDAUTOWRAP), (LPBYTE)&options.bFindAutoWrap, dwBufferSize);
	LoadOptionNumeric(key, GetString(IDSS_QUICKEXIT), (LPBYTE)&options.bQuickExit, dwBufferSize);
	LoadOptionNumeric(key, GetString(IDSS_SAVEWINDOWPLACEMENT), (LPBYTE)&options.bSaveWindowPlacement, dwBufferSize);
	LoadOptionNumeric(key, GetString(IDSS_SAVEMENUSETTINGS), (LPBYTE)&options.bSaveMenuSettings, dwBufferSize);
	LoadOptionNumeric(key, GetString(IDSS_SAVEDIRECTORY), (LPBYTE)&options.bSaveDirectory, dwBufferSize);
	LoadOptionNumeric(key, GetString(IDSS_LAUNCHCLOSE), (LPBYTE)&options.bLaunchClose, dwBufferSize);
	LoadOptionRenamed(key, IDSS_FAVES, _T("bNoFaves"), &options.bFaves);
	LoadOptionNumeric(key, GetString(IDSS_LINKDOUBLECLICK), (LPBYTE)&options.bLinkDoubleClick, dwBufferSize);
	LoadOptionRenamed(key, IDSS_ALWAYSSHOWSCROLLBARS, _T("bHideScrollbars"), &options.bAlwaysShowScrollbars);
	LoadOptionRenamed(key, IDSS_UNDOBUFFERPROMPT, _T("bSuppressUndoBufferPrompt"), &options.bUndoBufferPrompt);
	LoadOptionNumeric(key, GetString(IDSS_LAUNCHSAVE), (LPBYTE)&options.nLaunchSave, dwBufferSize);
	LoadOptionNumeric(key, GetString(IDSS_TABSTOPS), (LPBYTE)&options.nTabStops, dwBufferSize);
	LoadOptionNumeric(key, GetString(IDSS_NPRIMARYFONT), (LPBYTE)&options.nPrimaryFont, dwBufferSize);
	LoadOptionNumeric(key, GetString(IDSS_NSECONDARYFONT), (LPBYTE)&options.nSecondaryFont, dwBufferSize);
	dwBufferSize = sizeof(LOGFONT);
#ifdef UNICODE
	LoadOptionBinary(key, GetString(IDSS_PRIMARYFONT), (LPBYTE)&options.PrimaryFont, dwBufferSize);
	LoadOptionBinary(key, GetString(IDSS_SECONDARYFONT), (LPBYTE)&options.SecondaryFont, dwBufferSize);
#else
	LoadOptionBinary(key, GetString(IDSS_PRIMARYFONT), (LPBYTE)&options.PrimaryFont, dwBufferSize);
	LoadOptionBinary(key, GetString(IDSS_SECONDARYFONT), (LPBYTE)&options.SecondaryFont, dwBufferSize);
#endif
	LoadOptionString(key, GetString(IDSS_BROWSER), &options.szBrowser, MAXFN);
	LoadOptionString(key, GetString(IDSS_BROWSER2), &options.szBrowser2, MAXFN);
	LoadOptionString(key, GetString(IDSS_LANGPLUGIN), &options.szLangPlugin, MAXFN);
	LoadOptionString(key, GetString(IDSS_FAVDIR), &options.szFavDir, MAXFN);
	LoadOptionString(key, GetString(IDSS_ARGS), &options.szArgs, MAXARGS);
	LoadOptionString(key, GetString(IDSS_ARGS2), &options.szArgs2, MAXARGS);
	LoadOptionStringDefault(key, GetString(IDSS_QUOTE), &options.szQuote, MAXQUOTE, GetString(IDSD_QUOTE));

	LoadOptionStringDefault(key, GetString(IDSS_CUSTOMDATE), &options.szCustomDate, MAXDATEFORMAT, GetString(IDSD_CUSTOMDATE));
	LoadOptionString(key, GetString(IDSS_CUSTOMDATE2), &options.szCustomDate2, MAXDATEFORMAT);

	for (i = 0; i < 10; ++i) {
		StringCchPrintf(keyname, ARRLEN(keyname), GetString(IDSS_MACROARRAY), i);
		LoadOptionString(key, keyname, &options.MacroArray[i], MAXMACRO);
	}

	dwBufferSize = sizeof(COLORREF);
	LoadOptionBinary(key, GetString(IDSS_BACKCOLOUR), (LPBYTE)&options.BackColour, dwBufferSize);
	LoadOptionBinary(key, GetString(IDSS_FONTCOLOUR), (LPBYTE)&options.FontColour, dwBufferSize);
	LoadOptionBinary(key, GetString(IDSS_BACKCOLOUR2), (LPBYTE)&options.BackColour2, dwBufferSize);
	LoadOptionBinary(key, GetString(IDSS_FONTCOLOUR2), (LPBYTE)&options.FontColour2, dwBufferSize);

	dwBufferSize = sizeof(RECT);
	LoadOptionBinary(key, GetString(IDSS_MARGINS), (LPBYTE)&options.rMargins, dwBufferSize);

	if (key) RegCloseKey(key);

	if (options.nFormat < (1<<16))
		options.nFormat = FC_ENC_ANSI | (FC_LFMT_DOS << 16);
}

/**
 * Load a string option.
 *
 * @param hKey A handle to an open registry key. If NULL, loads the option from an ini file.
 * @param name Name of the value to get.
 * @param lpData Pointer to the place to store the data.
 * @param cbData The size of lpData, in bytes.
 * @return TRUE if the value was loaded successfully, FALSE otherwise.
 */
void LoadOptionString(HKEY hKey, LPCTSTR name, LPTSTR* lpData, DWORD cbData)
{
	DWORD clen = cbData + 1, buflen = clen * sizeof(TCHAR);
	LPTSTR buf = (LPTSTR)HeapAlloc(globalHeap, 0, buflen);
	if (buf) {
		buf[0] = _T('\0');
		if (hKey) RegQueryValueEx(hKey, name, NULL, NULL, (LPBYTE)buf, &buflen);
		else GetPrivateProfileString(GetString(STR_OPTIONS), name, buf, buf, clen, SCNUL(szMetapadIni));
		SSTRCPYA(*lpData, buf, 2);
		HeapFree(globalHeap, 0, (HGLOBAL)buf);
	}
}
void LoadOptionStringDefault(HKEY hKey, LPCTSTR name, LPTSTR* lpData, DWORD cbData, LPCTSTR defVal)
{
	LoadOptionString(hKey, name, lpData, cbData);
	if (defVal && defVal[0] && (!*lpData || !*lpData[0])) {
		SSTRCPYA(*lpData, defVal, 2);
	}
}

/**
 * Load a numeric option.
 *
 * @param hKey A handle to an open registry key. If NULL, loads the option from an ini file.
 * @param name Name of the value to get.
 * @param lpData Pointer to the place to store the data.
 * @param cbData The size of lpData, in bytes.
 * @return TRUE if the value was loaded successfully, FALSE otherwise.
 */
BOOL LoadOptionNumeric(HKEY hKey, LPCTSTR name, LPBYTE lpData, DWORD cbData) {
	DWORD clen = cbData;
	TCHAR val[16];
	if (hKey)
		return (RegQueryValueEx(hKey, name, NULL, NULL, lpData, &clen) == ERROR_SUCCESS);
	else if (GetPrivateProfileString(GetString(STR_OPTIONS), name, NULL, val, 16, SCNUL(szMetapadIni)) > 0) {
		*((DWORD*)lpData) = (DWORD)_ttol(val);
		return TRUE;
	} else
		return FALSE;
}

/**
 * Load main window's placement.
 *
 * @param[in] left Pointer to window's left border position.
 * @param[in] top Pointer to window's top border position.
 * @param[in] width Pointer to window's width.
 * @param[in] height Pointer to window's height.
 * @param[in] nShow Pointer to window's showing controls.
 */
void LoadWindowPlacement(int* left, int* top, int* width, int* height, int* nShow)
{
	HKEY key = NULL;
	DWORD dwBufferSize = sizeof(int);
	BOOL bSuccess = TRUE;

	if (!g_bIniMode) {
		if (RegOpenKeyEx(HKEY_CURRENT_USER, GetString(STR_REGKEY), 0, KEY_ALL_ACCESS, &key) != ERROR_SUCCESS) {
			bSuccess = FALSE;
		}
	}

	if (bSuccess) {
		bSuccess &= LoadOptionNumeric(key, GetString(IDSS_WLEFT), (LPBYTE)left, dwBufferSize);
		bSuccess &= LoadOptionNumeric(key, GetString(IDSS_WTOP), (LPBYTE)top, dwBufferSize);
		bSuccess &= LoadOptionNumeric(key, GetString(IDSS_WWIDTH), (LPBYTE)width, dwBufferSize);
		bSuccess &= LoadOptionNumeric(key, GetString(IDSS_WHEIGHT), (LPBYTE)height, dwBufferSize);
		bSuccess &= LoadOptionNumeric(key, GetString(IDSS_WSTATE), (LPBYTE)nShow, dwBufferSize);
	}

	if (key != NULL) {
		RegCloseKey(key);
	}

	if (!bSuccess) {
		*left = *top = *width = *height = CW_USEDEFAULT;
		*nShow = SW_SHOWNORMAL;
		options.bStickyWindow = 0;
	}
}

/**
 * Load metapad's menus and data.
 */
void LoadMenusAndData(void) {
	HKEY key = NULL;
	TCHAR keyname[20];
	int i;

	if (!g_bIniMode) {
		if (RegOpenKeyEx(HKEY_CURRENT_USER, GetString(STR_REGKEY), 0, KEY_ALL_ACCESS, &key) != ERROR_SUCCESS) {
			//bLoad = FALSE;
			key = NULL;
		}
	}

	if (options.bSaveMenuSettings) {
		LoadOptionNumeric(key, GetString(IDSS_WORDWRAP), (LPBYTE)&bWordWrap, sizeof(BOOL));
		LoadOptionNumeric(key, GetString(IDSS_FONTIDX), (LPBYTE)&bPrimaryFont, sizeof(BOOL));
		LoadOptionNumeric(key, GetString(IDSS_SMARTSELECT), (LPBYTE)&bSmartSelect, sizeof(BOOL));
		LoadOptionNumeric(key, GetString(IDSS_HYPERLINKS), (LPBYTE)&bHyperlinks, sizeof(BOOL));
		LoadOptionNumeric(key, GetString(IDSS_SHOWSTATUS), (LPBYTE)&bShowStatus, sizeof(BOOL));
		LoadOptionNumeric(key, GetString(IDSS_SHOWTOOLBAR), (LPBYTE)&bShowToolbar, sizeof(BOOL));
		LoadOptionNumeric(key, GetString(IDSS_LINENUMBERS), (LPBYTE)&bLineNumbers, sizeof(BOOL));
		LoadOptionNumeric(key, GetString(IDSS_ALWAYSONTOP), (LPBYTE)&bAlwaysOnTop, sizeof(BOOL));
		LoadOptionNumeric(key, GetString(IDSS_TRANSPARENT), (LPBYTE)&bTransparent, sizeof(BOOL));
		LoadOptionNumeric(key, GetString(IDSS_CLOSEAFTERFIND), (LPBYTE)&bCloseAfterFind, sizeof(BOOL));
		LoadOptionNumeric(key, GetString(IDSS_CLOSEAFTERREPLACE), (LPBYTE)&bCloseAfterReplace, sizeof(BOOL));
		LoadOptionNumeric(key, GetString(IDSS_CLOSEAFTERINSERT), (LPBYTE)&bCloseAfterInsert, sizeof(BOOL));
		LoadOptionNumeric(key, GetString(IDSS_ESCAPESEQUENCES), (LPBYTE)&bEscapeSequences, sizeof(BOOL));
	}
	LoadOptionStringDefault(key, GetString(IDSS_FILEFILTER), &szCustomFilter, MAXMACRO, GetString(IDS_DEFAULT_FILTER));

	if (options.bSaveHistory) {
		for (i = 0; i < NUMFINDS; ++i) {
			StringCchPrintf(keyname, ARRLEN(keyname), GetString(IDSS_FINDARRAY), i);
			LoadOptionString(key, keyname, &FindArray[i], MAXFIND);
		}
		for (i = 0; i < NUMFINDS; ++i) {
			StringCchPrintf(keyname, ARRLEN(keyname), GetString(IDSS_REPLACEARRAY), i);
			LoadOptionString(key, keyname, &ReplaceArray[i], MAXFIND);
			if (i == 0) LoadOptionString(key, keyname, &szReplaceText, MAXFIND);
		}
		for (i = 0; i < NUMINSERTS; ++i) {
			StringCchPrintf(keyname, ARRLEN(keyname), GetString(IDSS_INSERTARRAY), i);
			LoadOptionString(key, keyname, &InsertArray[i], MAXINSERT);
		}
	}

	if (options.bSaveDirectory)
		LoadOptionString(key, GetString(IDSS_LASTDIRECTORY), &szDir, MAXFN);

	if (key) RegCloseKey(key);
}
