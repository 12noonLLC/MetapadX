/****************************************************************************/
/*                                                                          */
/*   metapad 3.6+                                                           */
/*                                                                          */
/*   Copyright (C) 2026 12noon LLC                                          */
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
 * @file settings_dialog.c
 * @brief The Settings dialog's pages: General, Appearance, Editing, Insert, Find, Files, and Viewers.
 */

#include "pch.h"


/** A check box on a Settings page, and the setting it shows. */
typedef struct {
	WORD idd;		//the page
	WORD idc;		//the check box
	BOOL* pValue;	//the setting: checked is TRUE
} SETTINGCHECK;

static const SETTINGCHECK settingChecks[] = {
	{ IDD_SETTINGS_GENERAL,		IDC_CHECK_SAVEWINDOWPLACEMENT,	&options.bSaveWindowPlacement },
	{ IDD_SETTINGS_GENERAL,		IDC_STICKY_WINDOW,				&options.bStickyWindow },
	{ IDD_SETTINGS_GENERAL,		IDC_CAPTION_DIR,				&options.bCaptionDir },
	{ IDD_SETTINGS_GENERAL,		IDC_CHECK_QUICKEXIT,			&options.bQuickExit },
	{ IDD_SETTINGS_GENERAL,		IDC_CHECK_SAVEMENUSETTINGS,		&options.bSaveMenuSettings },
	{ IDD_SETTINGS_GENERAL,		IDC_FAVES,						&options.bFaves },
	{ IDD_SETTINGS_GENERAL,		IDC_READONLY_MENU,				&options.bReadOnlyMenu },
	{ IDD_SETTINGS_APPEARANCE,	IDC_SYSTEM_COLOURS,				&options.bSystemColours },
	{ IDD_SETTINGS_APPEARANCE,	IDC_SYSTEM_COLOURS2,			&options.bSystemColours2 },
	{ IDD_SETTINGS_APPEARANCE,	IDC_SECONDARY_PRINT_FONT,		&options.bPrintWithSecondaryFont },
	{ IDD_SETTINGS_APPEARANCE,	IDC_SHOW_SCROLLBARS,			&options.bAlwaysShowScrollbars },
	{ IDD_SETTINGS_APPEARANCE,	IDC_DIGITGRP,					&options.bDigitGrp },
	{ IDD_SETTINGS_EDITING,		IDC_INSERT_SPACES,				&options.bInsertSpaces },
	{ IDD_SETTINGS_EDITING,		IDC_AUTO_INDENT,				&options.bAutoIndent },
	{ IDD_SETTINGS_EDITING,		IDC_SMARTHOME,					&options.bSmartHome },
	{ IDD_SETTINGS_EDITING,		IDC_CONTEXT_CURSOR,				&options.bContextCursor },
	{ IDD_SETTINGS_EDITING,		IDC_LINK_DC,					&options.bLinkDoubleClick },
	{ IDD_SETTINGS_EDITING,		IDC_UNDO_PROMPT,				&options.bUndoBufferPrompt },
	{ IDD_SETTINGS_INSERT,		IDC_INSERT_TIME,				&options.bInsertTime },
	{ IDD_SETTINGS_FIND,		IDC_FIND_AUTO_WRAP,				&options.bFindAutoWrap },
	{ IDD_SETTINGS_FIND,		IDC_FIND_SELECT,				&options.bFindAutoSelect },
	{ IDD_SETTINGS_FIND,		IDC_CURRENT_FIND_FONT,			&options.bCurrentFindFont },
	{ IDD_SETTINGS_FIND,		IDC_SAVE_HISTORY,				&options.bSaveHistory },
	{ IDD_SETTINGS_FIND,		IDC_SHOW_GOTO_OFFSET,			&options.bShowGotoOffset },
	{ IDD_SETTINGS_FILES,		IDC_CHECK_SAVEDIRECTORY,		&options.bSaveDirectory },
	{ IDD_SETTINGS_FILES,		IDC_AUTO_SAVE_EXTENSIONS,		&options.bAutoSaveExt },
	{ IDD_SETTINGS_FILES,		IDC_WARNING_PROMPTS,			&options.bWarningPrompts },
	{ IDD_SETTINGS_FILES,		IDC_KEEP_RECOVERY,				&options.bKeepRecovery },
	{ IDD_SETTINGS_FILES,		IDC_RECENT,						&options.bRecentOnOwn },
	{ IDD_SETTINGS_VIEWERS,		IDC_CHECK_LAUNCH_CLOSE,			&options.bLaunchClose },
};

/** Checks a page's check boxes from the settings. */
static void InitSettingChecks(HWND hwndDlg, WORD idd)
{
	int i;
	for (i = 0; i < ARRLEN(settingChecks); i++) {
		if (settingChecks[i].idd == idd)
			CheckDlgButton(hwndDlg, settingChecks[i].idc, *settingChecks[i].pValue ? BST_CHECKED : BST_UNCHECKED);
	}
}

/** Sets the settings from a page's check boxes. */
static void ApplySettingChecks(HWND hwndDlg, WORD idd)
{
	int i;
	for (i = 0; i < ARRLEN(settingChecks); i++) {
		if (settingChecks[i].idd == idd)
			*settingChecks[i].pValue = (IsDlgButtonChecked(hwndDlg, settingChecks[i].idc) == BST_CHECKED);
	}
}

static BOOL IsChecked(HWND hwndDlg, int idc)
{
	return IsDlgButtonChecked(hwndDlg, idc) == BST_CHECKED;
}

static void SetDlgItemNumber(HWND hwndDlg, int idc, int n)
{
	TCHAR sz[16];
	StringCchPrintf(sz, ARRLEN(sz), _T("%d"), n);
	SetDlgItemText(hwndDlg, idc, sz);
}

static int GetDlgItemNumber(HWND hwndDlg, int idc)
{
	TCHAR sz[16];
	GetDlgItemText(hwndDlg, idc, sz, ARRLEN(sz));
	return _ttoi(sz);
}

/** Whether a number box holds a number from nMin to nMax. If it doesn't, says so and puts the focus on the box. */
static BOOL CheckDlgItemNumber(HWND hwndDlg, int idc, int nMin, int nMax, WORD idsWarning)
{
	int n = GetDlgItemNumber(hwndDlg, idc);
	if (n >= nMin && n <= nMax)
		return TRUE;
	ERROROUT(GetString(idsWarning));
	SetFocus(GetDlgItem(hwndDlg, idc));
	return FALSE;
}

/** Checks one of two radio buttons, and clears the other. (CheckRadioButton clears every ID between them.) */
static void CheckRadioPair(HWND hwndDlg, int idcA, int idcB, BOOL bA)
{
	CheckDlgButton(hwndDlg, idcA, bA ? BST_CHECKED : BST_UNCHECKED);
	CheckDlgButton(hwndDlg, idcB, bA ? BST_UNCHECKED : BST_CHECKED);
}

static BOOL IsNotification(LPARAM lParam, UINT code)
{
	return ((NMHDR FAR *)lParam)->code == code;
}

/** Answers a property sheet notification: for PSN_KILLACTIVE, TRUE keeps the page open; for PSN_APPLY, PSNRET_NOERROR. */
static BOOL NotifyResult(HWND hwndDlg, LONG_PTR result)
{
	SetWindowLongPtr(hwndDlg, DWLP_MSGRESULT, result);
	return TRUE;
}


BOOL CALLBACK GeneralPageProc(HWND hwndDlg, UINT uMsg, WPARAM wParam, LPARAM lParam) {
	LPTSTR sz = NULL, buf = gTmpBuf;
	HINSTANCE hinstTemp;
	BOOL bPlugin;
	switch (uMsg) {
	case WM_INITDIALOG:
		CenterWindow(GetParent(hwndDlg));
		InitSettingChecks(hwndDlg, IDD_SETTINGS_GENERAL);
		EnableWindow(GetDlgItem(hwndDlg, IDC_BUTTON_STICK), options.bStickyWindow);
		SendDlgItemMessage(hwndDlg, IDC_EDIT_LANG_PLUGIN, EM_LIMITTEXT, (WPARAM)MAXFN-1, 0);
		SetDlgItemText(hwndDlg, IDC_EDIT_LANG_PLUGIN, SCNUL(options.szLangPlugin));
		bPlugin = SCNUL(options.szLangPlugin)[0] != _T('\0');
		CheckRadioButton(hwndDlg, IDC_RADIO_LANG_DEFAULT, IDC_RADIO_LANG_PLUGIN, bPlugin ? IDC_RADIO_LANG_PLUGIN : IDC_RADIO_LANG_DEFAULT);
		EnableWindow(GetDlgItem(hwndDlg, IDC_EDIT_LANG_PLUGIN), bPlugin);
		EnableWindow(GetDlgItem(hwndDlg, IDC_BUTTON_BROWSE), bPlugin);
		LocalizeDialog(IDD_SETTINGS_GENERAL, hwndDlg);
		return TRUE;
	case WM_NOTIFY:
		if (IsNotification(lParam, PSN_KILLACTIVE)) {
			if (IsChecked(hwndDlg, IDC_RADIO_LANG_PLUGIN)) {
				GetDlgItemText(hwndDlg, IDC_EDIT_LANG_PLUGIN, buf, MAXFN);
				if (buf[0] == _T('\0')) {
					ERROROUT(GetString(IDS_SELECT_PLUGIN_WARNING));
					SetFocus(GetDlgItem(hwndDlg, IDC_EDIT_LANG_PLUGIN));
					return NotifyResult(hwndDlg, TRUE);
				}
			}
			return NotifyResult(hwndDlg, FALSE);
		}
		if (IsNotification(lParam, PSN_APPLY)) {
			ApplySettingChecks(hwndDlg, IDD_SETTINGS_GENERAL);
			if (IsChecked(hwndDlg, IDC_RADIO_LANG_PLUGIN)) {
				GetDlgItemText(hwndDlg, IDC_EDIT_LANG_PLUGIN, buf, MAXFN);
				SSTRCPY(options.szLangPlugin, buf);
			} else {
				FREE(options.szLangPlugin);
			}
			return NotifyResult(hwndDlg, PSNRET_NOERROR);
		}
		return FALSE;
	case WM_COMMAND:
		switch (LOWORD(wParam)) {
		case IDC_STICKY_WINDOW:
			EnableWindow(GetDlgItem(hwndDlg, IDC_BUTTON_STICK), IsChecked(hwndDlg, IDC_STICKY_WINDOW));
			break;
		case IDC_BUTTON_STICK:
			SaveWindowPlacement(hwnd);
			MessageBox(hwndDlg, GetString(IDS_STICKY_MESSAGE), GetString(STR_METAPAD), MB_ICONINFORMATION);
			break;
		case IDC_RADIO_LANG_DEFAULT:
		case IDC_RADIO_LANG_PLUGIN:
			bPlugin = IsChecked(hwndDlg, IDC_RADIO_LANG_PLUGIN);
			EnableWindow(GetDlgItem(hwndDlg, IDC_EDIT_LANG_PLUGIN), bPlugin);
			EnableWindow(GetDlgItem(hwndDlg, IDC_BUTTON_BROWSE), bPlugin);
			break;
		case IDC_BUTTON_BROWSE:
			if (BrowseFile(hwndDlg, _T("dll"), NULL, FixFilterString((LPTSTR)GetString(IDS_FILTER_PLUGIN)), FALSE, FALSE, FALSE, &sz)) {
				if (g_bDisablePluginVersionChecking || LoadAndVerifyLanguagePlugin(sz, TRUE, &hinstTemp))
					SetDlgItemText(hwndDlg, IDC_EDIT_LANG_PLUGIN, sz);
				else {
					CheckRadioButton(hwndDlg, IDC_RADIO_LANG_DEFAULT, IDC_RADIO_LANG_PLUGIN, IDC_RADIO_LANG_DEFAULT);
					EnableWindow(GetDlgItem(hwndDlg, IDC_EDIT_LANG_PLUGIN), FALSE);
					EnableWindow(GetDlgItem(hwndDlg, IDC_BUTTON_BROWSE), FALSE);
				}
			}
			FREE(sz);
			break;
		}
		return FALSE;
	default:
		return FALSE;
	}
}

/** Shows the colors a font uses, or grays them while it uses the system's (or the theme's). */
static void EnableFontColors(HWND hwndDlg, BOOL bSecondary, BOOL bEnable)
{
	EnableWindow(GetDlgItem(hwndDlg, bSecondary ? IDC_STAT_WIND2 : IDC_STAT_WIND), bEnable);
	EnableWindow(GetDlgItem(hwndDlg, bSecondary ? IDC_COLOUR_BACK2 : IDC_COLOUR_BACK), bEnable);
	EnableWindow(GetDlgItem(hwndDlg, bSecondary ? IDC_STAT_FONT2 : IDC_STAT_FONT), bEnable);
	EnableWindow(GetDlgItem(hwndDlg, bSecondary ? IDC_COLOUR_FONT2 : IDC_COLOUR_FONT), bEnable);
}

/** Lets the user choose a font, and shows it on its button. */
static BOOL ChooseSettingsFont(HWND hwndDlg, LOGFONT* plf, HFONT* phfont, int idcButton, int idcStock, int idcCustom)
{
	CHOOSEFONT cf;
	LOGFONT lf = *plf;

	// ChooseFont works in pixels at the system DPI; settings hold pixels at 96 DPI.
	lf.lfHeight = FontHeightForChooseFont(lf.lfHeight);
	lf.lfWidth = 0;
	ZeroMemory(&cf, sizeof(CHOOSEFONT));
	cf.lStructSize = sizeof(CHOOSEFONT);
	cf.hwndOwner = hwndDlg;
	cf.lpLogFont = &lf;
	cf.Flags = CF_SCREENFONTS | CF_INITTOLOGFONTSTRUCT;
	if (!ChooseFont(&cf))
		return FALSE;
	lf.lfHeight = cf.iPointSize > 0 ? FontHeightFromPoints(cf.iPointSize) : MulDiv(lf.lfHeight, 96, (int)GetDpiForSystem());
	lf.lfWidth = 0;
	*plf = lf;
	if (*phfont)
		DeleteObject(*phfont);
	*phfont = CreateFontForDpi(plf, DpiForWindow(hwndDlg));
	SendDlgItemMessage(hwndDlg, idcButton, WM_SETFONT, (WPARAM)*phfont, TRUE);
	CheckRadioPair(hwndDlg, idcStock, idcCustom, FALSE);
	return TRUE;
}

/** Lets the user choose a color, and shows it on its swatch. */
static void ChooseSettingsColor(HWND hwndDlg, int idc, COLORREF* pColor, HBRUSH* phbr)
{
	static COLORREF customColors[16];
	CHOOSECOLOR cc;

	ZeroMemory(&cc, sizeof(CHOOSECOLOR));
	cc.lStructSize = sizeof(CHOOSECOLOR);
	cc.hwndOwner = hwndDlg;
	cc.lpCustColors = (LPDWORD)customColors;
	cc.Flags = CC_FULLOPEN | CC_RGBINIT;
	cc.rgbResult = *pColor;
	if (ChooseColor(&cc)) {
		*pColor = cc.rgbResult;
		if (*phbr)
			DeleteObject(*phbr);
		*phbr = CreateSolidBrush(*pColor);
		InvalidateRect(GetDlgItem(hwndDlg, idc), NULL, TRUE);
	}
}

BOOL CALLBACK AppearancePageProc(HWND hwndDlg, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
	static LOGFONT TmpPrimaryFont, TmpSecondaryFont;
	static HFONT hfont = NULL, hfont2 = NULL;
	static COLORREF TmpBackColour, TmpFontColour, TmpBackColour2, TmpFontColour2;
	static HBRUSH hbackbrush, hfontbrush;
	static HBRUSH hbackbrush2, hfontbrush2;
	BOOL bSecondary;

	switch (uMsg) {
	case WM_INITDIALOG:
		TmpPrimaryFont = options.PrimaryFont;
		TmpSecondaryFont = options.SecondaryFont;
		TmpBackColour = options.BackColour;
		TmpFontColour = options.FontColour;
		TmpBackColour2 = options.BackColour2;
		TmpFontColour2 = options.FontColour2;

		hbackbrush = CreateSolidBrush(TmpBackColour);
		hfontbrush = CreateSolidBrush(TmpFontColour);
		hbackbrush2 = CreateSolidBrush(TmpBackColour2);
		hfontbrush2 = CreateSolidBrush(TmpFontColour2);

		CheckRadioButton(hwndDlg, IDC_THEME_SYSTEM, IDC_THEME_DARK, IDC_THEME_SYSTEM + (options.nAppTheme <= APPTHEME_DARK ? options.nAppTheme : APPTHEME_SYSTEM));
		CheckRadioPair(hwndDlg, IDC_FONT_PRIMARY, IDC_FONT_PRIMARY_2, options.nPrimaryFont == 0);
		CheckRadioPair(hwndDlg, IDC_FONT_SECONDARY, IDC_FONT_SECONDARY_2, options.nSecondaryFont == 0);
		InitSettingChecks(hwndDlg, IDD_SETTINGS_APPEARANCE);
		SendMessage(hwndDlg, WM_COMMAND, MAKEWPARAM(IDC_SYSTEM_COLOURS, BN_CLICKED), 0);
		SendMessage(hwndDlg, WM_COMMAND, MAKEWPARAM(IDC_SYSTEM_COLOURS2, BN_CLICKED), 0);

		SetDlgItemNumber(hwndDlg, IDC_EDIT_SM_WIDTH, options.nSelectionMarginWidth);
		if (SetLWA)
			SetDlgItemNumber(hwndDlg, IDC_EDIT_TRANSPARENT, options.nTransparentPct);
		else {
			EnableWindow(GetDlgItem(hwndDlg, IDC_STAT_TRANS), FALSE);
			EnableWindow(GetDlgItem(hwndDlg, IDC_EDIT_TRANSPARENT), FALSE);
		}

		LocalizeDialog(IDD_SETTINGS_APPEARANCE, hwndDlg);
		// After LocalizeDialog, which gives every control the dialog font: each font's button shows the font.
		hfont = CreateFontForDpi(&TmpPrimaryFont, DpiForWindow(hwndDlg));
		SendDlgItemMessage(hwndDlg, IDC_BTN_FONT1, WM_SETFONT, (WPARAM)hfont, 0);
		hfont2 = CreateFontForDpi(&TmpSecondaryFont, DpiForWindow(hwndDlg));
		SendDlgItemMessage(hwndDlg, IDC_BTN_FONT2, WM_SETFONT, (WPARAM)hfont2, 0);
		return TRUE;
	case WM_NOTIFY:
		if (IsNotification(lParam, PSN_KILLACTIVE)) {
			return NotifyResult(hwndDlg, !CheckDlgItemNumber(hwndDlg, IDC_EDIT_SM_WIDTH, 0, 300, IDS_MARGIN_WIDTH_WARNING) ||
				(SetLWA && !CheckDlgItemNumber(hwndDlg, IDC_EDIT_TRANSPARENT, 1, 99, IDS_TRANSPARENCY_WARNING)));
		}
		if (IsNotification(lParam, PSN_APPLY)) {
			ApplySettingChecks(hwndDlg, IDD_SETTINGS_APPEARANCE);
			options.nSelectionMarginWidth = GetDlgItemNumber(hwndDlg, IDC_EDIT_SM_WIDTH);
			options.nTransparentPct = GetDlgItemNumber(hwndDlg, IDC_EDIT_TRANSPARENT);
			options.nPrimaryFont = IsChecked(hwndDlg, IDC_FONT_PRIMARY) ? 0 : 1;
			options.nSecondaryFont = IsChecked(hwndDlg, IDC_FONT_SECONDARY) ? 0 : 1;
			if (IsChecked(hwndDlg, IDC_THEME_DARK))
				options.nAppTheme = APPTHEME_DARK;
			else if (IsChecked(hwndDlg, IDC_THEME_LIGHT))
				options.nAppTheme = APPTHEME_LIGHT;
			else
				options.nAppTheme = APPTHEME_SYSTEM;
			options.PrimaryFont = TmpPrimaryFont;
			options.SecondaryFont = TmpSecondaryFont;
			options.BackColour = TmpBackColour;
			options.FontColour = TmpFontColour;
			options.BackColour2 = TmpBackColour2;
			options.FontColour2 = TmpFontColour2;
		}
		if (IsNotification(lParam, PSN_APPLY) || IsNotification(lParam, PSN_RESET)) {
			if (hfont) DeleteObject(hfont);
			if (hfont2) DeleteObject(hfont2);
			if (hbackbrush) DeleteObject(hbackbrush);
			if (hfontbrush) DeleteObject(hfontbrush);
			if (hbackbrush2) DeleteObject(hbackbrush2);
			if (hfontbrush2) DeleteObject(hfontbrush2);
			hfont = hfont2 = NULL;
			hbackbrush = hfontbrush = hbackbrush2 = hfontbrush2 = NULL;
			return NotifyResult(hwndDlg, PSNRET_NOERROR);
		}
		return FALSE;
	case WM_CTLCOLORBTN:
		if (GetDlgItem(hwndDlg, IDC_COLOUR_BACK) == (HWND)lParam) return (BOOL)(INT_PTR)hbackbrush;
		if (GetDlgItem(hwndDlg, IDC_COLOUR_FONT) == (HWND)lParam) return (BOOL)(INT_PTR)hfontbrush;
		if (GetDlgItem(hwndDlg, IDC_COLOUR_BACK2) == (HWND)lParam) return (BOOL)(INT_PTR)hbackbrush2;
		if (GetDlgItem(hwndDlg, IDC_COLOUR_FONT2) == (HWND)lParam) return (BOOL)(INT_PTR)hfontbrush2;
		return FALSE;
	case WM_COMMAND:
		switch (LOWORD(wParam)) {
		case IDC_COLOUR_BACK:
			ChooseSettingsColor(hwndDlg, IDC_COLOUR_BACK, &TmpBackColour, &hbackbrush);
			return TRUE;
		case IDC_COLOUR_FONT:
			ChooseSettingsColor(hwndDlg, IDC_COLOUR_FONT, &TmpFontColour, &hfontbrush);
			return TRUE;
		case IDC_COLOUR_BACK2:
			ChooseSettingsColor(hwndDlg, IDC_COLOUR_BACK2, &TmpBackColour2, &hbackbrush2);
			return TRUE;
		case IDC_COLOUR_FONT2:
			ChooseSettingsColor(hwndDlg, IDC_COLOUR_FONT2, &TmpFontColour2, &hfontbrush2);
			return TRUE;
		case IDC_BTN_FONT1:
			ChooseSettingsFont(hwndDlg, &TmpPrimaryFont, &hfont, IDC_BTN_FONT1, IDC_FONT_PRIMARY, IDC_FONT_PRIMARY_2);
			return TRUE;
		case IDC_BTN_FONT2:
			ChooseSettingsFont(hwndDlg, &TmpSecondaryFont, &hfont2, IDC_BTN_FONT2, IDC_FONT_SECONDARY, IDC_FONT_SECONDARY_2);
			return TRUE;
		case IDC_SYSTEM_COLOURS:
		case IDC_SYSTEM_COLOURS2:
			if (HIWORD(wParam) != BN_CLICKED) break;
			bSecondary = (LOWORD(wParam) == IDC_SYSTEM_COLOURS2);
			if (IsChecked(hwndDlg, LOWORD(wParam))) {
				// The swatches show the system's colors, which the font uses while the box is checked.
				HBRUSH* phbrBack = bSecondary ? &hbackbrush2 : &hbackbrush;
				HBRUSH* phbrFont = bSecondary ? &hfontbrush2 : &hfontbrush;
				if (*phbrFont) DeleteObject(*phbrFont);
				*phbrFont = CreateSolidBrush(GetSysColor(COLOR_WINDOWTEXT));
				*(bSecondary ? &TmpFontColour2 : &TmpFontColour) = GetSysColor(COLOR_WINDOWTEXT);
				if (*phbrBack) DeleteObject(*phbrBack);
				*phbrBack = CreateSolidBrush(GetSysColor(COLOR_WINDOW));
				*(bSecondary ? &TmpBackColour2 : &TmpBackColour) = GetSysColor(COLOR_WINDOW);
				InvalidateRect(GetDlgItem(hwndDlg, bSecondary ? IDC_COLOUR_BACK2 : IDC_COLOUR_BACK), NULL, TRUE);
				InvalidateRect(GetDlgItem(hwndDlg, bSecondary ? IDC_COLOUR_FONT2 : IDC_COLOUR_FONT), NULL, TRUE);
				EnableFontColors(hwndDlg, bSecondary, FALSE);
			} else
				EnableFontColors(hwndDlg, bSecondary, TRUE);
			break;
		}
		return FALSE;
	default:
		return FALSE;
	}
}

BOOL CALLBACK EditingPageProc(HWND hwndDlg, UINT uMsg, WPARAM wParam, LPARAM lParam) {
	UNREFERENCED_PARAMETER(wParam);
	switch (uMsg) {
	case WM_INITDIALOG:
		InitSettingChecks(hwndDlg, IDD_SETTINGS_EDITING);
		SetDlgItemNumber(hwndDlg, IDC_TAB_STOP, options.nTabStops);
		LocalizeDialog(IDD_SETTINGS_EDITING, hwndDlg);
		return TRUE;
	case WM_NOTIFY:
		if (IsNotification(lParam, PSN_KILLACTIVE)) {
			return NotifyResult(hwndDlg, !CheckDlgItemNumber(hwndDlg, IDC_TAB_STOP, 1, 100, IDS_TAB_SIZE_WARNING));
		}
		if (IsNotification(lParam, PSN_APPLY)) {
			ApplySettingChecks(hwndDlg, IDD_SETTINGS_EDITING);
			options.nTabStops = GetDlgItemNumber(hwndDlg, IDC_TAB_STOP);
			return NotifyResult(hwndDlg, PSNRET_NOERROR);
		}
		return FALSE;
	default:
		return FALSE;
	}
}

BOOL CALLBACK InsertPageProc(HWND hwndDlg, UINT uMsg, WPARAM wParam, LPARAM lParam) {
	INT i;
	LPTSTR buf = gTmpBuf;
	UNREFERENCED_PARAMETER(wParam);
	switch (uMsg) {
	case WM_INITDIALOG:
		InitSettingChecks(hwndDlg, IDD_SETTINGS_INSERT);
		for (i = 0; i < 10; i++) {
			SendDlgItemMessage(hwndDlg, IDC_MACRO_1+i, EM_LIMITTEXT, (WPARAM)MAXMACRO-1, 0);
			SetDlgItemText(hwndDlg, IDC_MACRO_1+i, SCNUL(options.MacroArray[i]));
			StringCchPrintf(buf, GTMPBUF_LEN, GetString(IDC_TEXT_MACRO), (i+1)%10);
			SetDlgItemText(hwndDlg, IDC_TEXT_MACRO+i, buf);
		}
		SendDlgItemMessage(hwndDlg, IDC_EDIT_QUOTE, EM_LIMITTEXT, (WPARAM)MAXQUOTE-1, 0);
		SetDlgItemText(hwndDlg, IDC_EDIT_QUOTE, SCNUL(options.szQuote));
		SendDlgItemMessage(hwndDlg, IDC_CUSTOMDATE, EM_LIMITTEXT, (WPARAM)MAXDATEFORMAT-1, 0);
		SendDlgItemMessage(hwndDlg, IDC_CUSTOMDATE2, EM_LIMITTEXT, (WPARAM)MAXDATEFORMAT-1, 0);
		SetDlgItemText(hwndDlg, IDC_CUSTOMDATE, SCNUL(options.szCustomDate));
		SetDlgItemText(hwndDlg, IDC_CUSTOMDATE2, SCNUL(options.szCustomDate2));
		LocalizeDialog(IDD_SETTINGS_INSERT, hwndDlg);
		return TRUE;
	case WM_NOTIFY:
		if (IsNotification(lParam, PSN_APPLY)) {
			ApplySettingChecks(hwndDlg, IDD_SETTINGS_INSERT);
			for (i = 0; i < 10; i++) {
				GetDlgItemText(hwndDlg, IDC_MACRO_1+i, buf, MAXMACRO);	SSTRCPY(options.MacroArray[i], buf);
			}
			GetDlgItemText(hwndDlg, IDC_EDIT_QUOTE, buf, MAXQUOTE);			SSTRCPY(options.szQuote, buf);
			GetDlgItemText(hwndDlg, IDC_CUSTOMDATE, buf, MAXDATEFORMAT);	SSTRCPY(options.szCustomDate, buf);
			GetDlgItemText(hwndDlg, IDC_CUSTOMDATE2, buf, MAXDATEFORMAT);	SSTRCPY(options.szCustomDate2, buf);
			return NotifyResult(hwndDlg, PSNRET_NOERROR);
		}
		return FALSE;
	default:
		return FALSE;
	}
}

BOOL CALLBACK FindPageProc(HWND hwndDlg, UINT uMsg, WPARAM wParam, LPARAM lParam) {
	INT i;
	switch (uMsg) {
	case WM_INITDIALOG:
		InitSettingChecks(hwndDlg, IDD_SETTINGS_FIND);
		LocalizeDialog(IDD_SETTINGS_FIND, hwndDlg);
		return TRUE;
	case WM_NOTIFY:
		if (IsNotification(lParam, PSN_APPLY)) {
			ApplySettingChecks(hwndDlg, IDD_SETTINGS_FIND);
			return NotifyResult(hwndDlg, PSNRET_NOERROR);
		}
		return FALSE;
	case WM_COMMAND:
		if (LOWORD(wParam) == IDC_BUTTON_CLEAR_FIND &&
				MessageBox(hwndDlg, GetString(IDS_CLEAR_FIND_WARNING), GetString(STR_METAPAD), MB_ICONEXCLAMATION | MB_OKCANCEL) == IDOK) {
			for (i = 0; i < NUMFINDS; i++)
				FREE(FindArray[i]);
			for (i = 0; i < NUMFINDS; i++)
				FREE(ReplaceArray[i]);
			for (i = 0; i < NUMINSERTS; i++)
				FREE(InsertArray[i]);
			ZeroMemory(FindArray, sizeof(FindArray));
			ZeroMemory(ReplaceArray, sizeof(ReplaceArray));
			ZeroMemory(InsertArray, sizeof(InsertArray));
		}
		return FALSE;
	default:
		return FALSE;
	}
}

/** Shows the menu of file formats under the "Set Default File Format" button, and keeps the one chosen in newFormat. */
static void ChooseDefaultFormat(HWND hwndDlg)
{
	HMENU hmenu, hsub;
	MENUITEMINFO mio;
	RECT rc;
	TCHAR szInt[64];
	DWORD u, v;
	WORD enc, lfmt, cp;

	hmenu = LocalizeMenu(IDR_MENU);
	hsub = GetSubMenu(hmenu, 0);
	hsub = GetSubMenu(hsub, MPOS_FILE_FORMAT_STATIC);
	SendMessage(hwnd, WM_INITMENUPOPUP, (WPARAM)hsub, MAKELPARAM(1, FALSE));
	GetWindowRect(GetDlgItem(hwndDlg, IDC_BUTTON_FORMAT), &rc);
	enc = cp = (WORD)newFormat;
	lfmt = (newFormat >> 16) & 0xfff;
	if (newFormat >> 31) enc = FC_ENC_CODEPAGE;

	mio.cbSize = sizeof(MENUITEMINFO);
	mio.fMask = MIIM_TYPE | MIIM_ID;
	for (u = 0, v = GetMenuItemCount(hsub); u < v; u++){
		mio.fType = MFT_STRING;
		mio.cch = sizeof(szInt)/sizeof(TCHAR);
		mio.dwTypeData = szInt;
		GetMenuItemInfo(hsub, u, TRUE, &mio);
		AlterMenuAccelText(szInt, NULL, szInt, ARRLEN(szInt));
		SetMenuItemInfo(hsub, u, TRUE, &mio);
	}
	if (enc == FC_ENC_CODEPAGE){
		PrintCPName(cp, szInt, ARRLEN(szInt), GetString(ID_ENC_CODEPAGE));
		mio.fType = MFT_STRING;
		mio.dwTypeData = szInt;
		mio.wID = ID_ENC_CODEPAGE;
		InsertMenuItem(hsub, v, TRUE, &mio);
	}
	CheckMenuRadioItem(hsub, ID_ENC_BASE, ID_ENC_END, enc % 1000 + ID_MENUCMD_BASE, MF_BYCOMMAND);
	CheckMenuRadioItem(hsub, ID_LFMT_BASE, ID_LFMT_END, lfmt % 1000 + ID_MENUCMD_BASE, MF_BYCOMMAND);
	switch (v = TrackPopupMenuEx(hsub, TPM_RETURNCMD | TPM_TOPALIGN | TPM_LEFTALIGN | TPM_RIGHTBUTTON, rc.left, rc.bottom, hwnd, NULL)) {
		case ID_ENC_CODEPAGE: break;
		case ID_ENC_CUSTOM:
			DialogBox(hinstThis, MAKEINTRESOURCE(IDD_CP), hwndDlg, (DLGPROC)CPDialogProc);
			break;
		case 0: break;
		default:
			if (!v) break;
			v = v % 1000 + FC_BASE;
			if (v >= FC_LFMT_BASE && v < FC_LFMT_END) v <<= 16;
			if (!(v & 0x8000ffff)) v |= newFormat & 0x8000ffff;
			if (!(v & 0xfff0000)) v |= newFormat & 0xfff0000;
			newFormat = v;
	}
	DestroyMenu(hmenu);
}

BOOL CALLBACK FilesPageProc(HWND hwndDlg, UINT uMsg, WPARAM wParam, LPARAM lParam) {
	HKEY key;
	TCHAR szInt[64];
	DWORD v;
	switch (uMsg) {
	case WM_INITDIALOG:
		InitSettingChecks(hwndDlg, IDD_SETTINGS_FILES);
		SetDlgItemNumber(hwndDlg, IDC_EDIT_MAX_MRU, options.nMaxMRU);
		if (SetWindowTheme) SetWindowTheme(GetDlgItem(hwndDlg, IDC_BUTTON_FORMAT),_T(""),_T(""));
		SendDlgItemMessage(hwndDlg, IDC_BUTTON_FORMAT, BM_SETIMAGE, IMAGE_BITMAP, (LPARAM)(HANDLE)CreateMappedBitmap(hinstThis, IDB_DROP_ARROW, 0, NULL, 0));
		newFormat = options.nFormat;
		LocalizeDialog(IDD_SETTINGS_FILES, hwndDlg);
		return TRUE;
	case WM_NOTIFY:
		if (IsNotification(lParam, PSN_KILLACTIVE)) {
			return NotifyResult(hwndDlg, !CheckDlgItemNumber(hwndDlg, IDC_EDIT_MAX_MRU, 0, 16, IDS_MAX_RECENT_WARNING));
		}
		if (IsNotification(lParam, PSN_APPLY)) {
			ApplySettingChecks(hwndDlg, IDD_SETTINGS_FILES);
			options.nMaxMRU = GetDlgItemNumber(hwndDlg, IDC_EDIT_MAX_MRU);
			options.nFormat = newFormat;
			return NotifyResult(hwndDlg, PSNRET_NOERROR);
		}
		return FALSE;
	case WM_DESTROY:
		newFormat = 0;
		return FALSE;
	case WM_COMMAND:
		switch (LOWORD(wParam)) {
		case IDC_BUTTON_CLEAR_RECENT:
			if (MessageBox(hwndDlg, GetString(IDS_CLEAR_RECENT_WARNING), GetString(STR_METAPAD), MB_ICONEXCLAMATION | MB_OKCANCEL) == IDOK) {
				key = NULL;
				if (!g_bIniMode && RegCreateKeyEx(HKEY_CURRENT_USER, GetString(STR_REGKEY), 0, NULL, 0, KEY_ALL_ACCESS, NULL, &key, NULL) != ERROR_SUCCESS) {
					ReportLastError();
					break;
				}
				for (v = 1; v <= options.nMaxMRU; ++v) {
					StringCchPrintf(szInt, ARRLEN(szInt), GetString(IDSS_MRU), v);
					SaveOption(key, szInt, REG_SZ, NULL, 1);
				}
				if (key != NULL)
					RegCloseKey(key);
				PopulateMRUList();
				SaveBookmarkLines(NULL, NULL, 0);	//forgets the bookmarks of the files that were recent, unless they are favorites
			}
			break;
		case IDC_BUTTON_FORMAT:
			if (HIWORD(wParam) == BN_CLICKED)
				ChooseDefaultFormat(hwndDlg);
			break;
		}
		return FALSE;
	default:
		return FALSE;
	}
}

BOOL CALLBACK ViewersPageProc(HWND hwndDlg, UINT uMsg, WPARAM wParam, LPARAM lParam) {
	LPTSTR sz = NULL, buf = gTmpBuf;
	switch (uMsg) {
	case WM_INITDIALOG:
		InitSettingChecks(hwndDlg, IDD_SETTINGS_VIEWERS);
		SendDlgItemMessage(hwndDlg, IDC_EDIT_BROWSER, EM_LIMITTEXT, (WPARAM)MAXFN-1, 0);
		SendDlgItemMessage(hwndDlg, IDC_EDIT_ARGS, EM_LIMITTEXT, (WPARAM)MAXARGS-1, 0);
		SendDlgItemMessage(hwndDlg, IDC_EDIT_BROWSER2, EM_LIMITTEXT, (WPARAM)MAXFN-1, 0);
		SendDlgItemMessage(hwndDlg, IDC_EDIT_ARGS2, EM_LIMITTEXT, (WPARAM)MAXARGS-1, 0);
		SetDlgItemText(hwndDlg, IDC_EDIT_BROWSER, SCNUL(options.szBrowser));
		SetDlgItemText(hwndDlg, IDC_EDIT_ARGS, SCNUL(options.szArgs));
		SetDlgItemText(hwndDlg, IDC_EDIT_BROWSER2, SCNUL(options.szBrowser2));
		SetDlgItemText(hwndDlg, IDC_EDIT_ARGS2, SCNUL(options.szArgs2));
		CheckRadioButton(hwndDlg, IDC_LAUNCH_SAVE0, IDC_LAUNCH_SAVE2, options.nLaunchSave == 0 ? IDC_LAUNCH_SAVE0 : options.nLaunchSave == 1 ? IDC_LAUNCH_SAVE1 : IDC_LAUNCH_SAVE2);
		LocalizeDialog(IDD_SETTINGS_VIEWERS, hwndDlg);
		return TRUE;
	case WM_NOTIFY:
		if (IsNotification(lParam, PSN_APPLY)) {
			ApplySettingChecks(hwndDlg, IDD_SETTINGS_VIEWERS);
			GetDlgItemText(hwndDlg, IDC_EDIT_BROWSER, buf, MAXFN);		SSTRCPY(options.szBrowser, buf);
			GetDlgItemText(hwndDlg, IDC_EDIT_ARGS, buf, MAXARGS);		SSTRCPY(options.szArgs, buf);
			GetDlgItemText(hwndDlg, IDC_EDIT_BROWSER2, buf, MAXFN);		SSTRCPY(options.szBrowser2, buf);
			GetDlgItemText(hwndDlg, IDC_EDIT_ARGS2, buf, MAXARGS);		SSTRCPY(options.szArgs2, buf);
			if (IsChecked(hwndDlg, IDC_LAUNCH_SAVE0))
				options.nLaunchSave = 0;
			else if (IsChecked(hwndDlg, IDC_LAUNCH_SAVE1))
				options.nLaunchSave = 1;
			else
				options.nLaunchSave = 2;
			return NotifyResult(hwndDlg, PSNRET_NOERROR);
		}
		return FALSE;
	case WM_COMMAND:
		switch (LOWORD(wParam)) {
		case IDC_BUTTON_BROWSE:
		case IDC_BUTTON_BROWSE2:
			if (BrowseFile(hwndDlg, _T("exe"), NULL, FixFilterString((LPTSTR)GetString(IDS_FILTER_EXEC)), FALSE, FALSE, FALSE, &sz))
				SetDlgItemText(hwndDlg, LOWORD(wParam) == IDC_BUTTON_BROWSE ? IDC_EDIT_BROWSER : IDC_EDIT_BROWSER2, sz);
			FREE(sz);
			break;
		}
		return FALSE;
	default:
		return FALSE;
	}
}

int CALLBACK SheetInitProc(HWND hwndDlg, UINT uMsg, LPARAM lParam) {
	UNREFERENCED_PARAMETER(hwndDlg);
	if (uMsg == PSCB_PRECREATE) {
		if (((LPDLGTEMPLATEEX)lParam)->signature == 0xFFFF)
			((LPDLGTEMPLATEEX)lParam)->style &= ~DS_CONTEXTHELP;
		else
			((LPDLGTEMPLATE)lParam)->style &= ~DS_CONTEXTHELP;
	}
	return TRUE;
}
