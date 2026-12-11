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
 * @brief The Settings dialog's pages.
 */

#include "pch.h"


BOOL CALLBACK AdvancedPageProc(HWND hwndDlg, UINT uMsg, WPARAM wParam, LPARAM lParam) {
	HKEY key;
	HMENU hmenu, hsub;
	MENUITEMINFO mio;
	RECT rc;
	TCHAR szInt[64];
	INT i, nTmp;
	DWORD u, v;
	WORD enc, lfmt, cp;
	switch (uMsg) {
	case WM_INITDIALOG:
		SendDlgItemMessage(hwndDlg, IDC_RECENT, BM_SETCHECK, (WPARAM) options.bRecentOnOwn, 0);
		SendDlgItemMessage(hwndDlg, IDC_CONTEXT_CURSOR, BM_SETCHECK, (WPARAM) options.bContextCursor, 0);
		SendDlgItemMessage(hwndDlg, IDC_CURRENT_FIND_FONT, BM_SETCHECK, (WPARAM) options.bCurrentFindFont, 0);
		SendDlgItemMessage(hwndDlg, IDC_SECONDARY_PRINT_FONT, BM_SETCHECK, (WPARAM) options.bPrintWithSecondaryFont, 0);
		SendDlgItemMessage(hwndDlg, IDC_STICKY_WINDOW, BM_SETCHECK, (WPARAM) options.bStickyWindow, 0);
		SendDlgItemMessage(hwndDlg, IDC_READONLY_MENU, BM_SETCHECK, (WPARAM) options.bReadOnlyMenu, 0);
		SendDlgItemMessage(hwndDlg, IDC_LINK_DC, BM_SETCHECK, (WPARAM) options.bLinkDoubleClick, 0);
		// These settings are stored as metapad named them, negatively (bNoSmartHome). Their check boxes are
		// phrased positively ("Enable smart home"), so a box is checked when its setting is FALSE.
		SendDlgItemMessage(hwndDlg, IDC_SHOW_GOTO_OFFSET, BM_SETCHECK, (WPARAM) !options.bHideGotoOffset, 0);
		SendDlgItemMessage(hwndDlg, IDC_SMARTHOME, BM_SETCHECK, (WPARAM) !options.bNoSmartHome, 0);
		SendDlgItemMessage(hwndDlg, IDC_AUTO_SAVE_EXTENSIONS, BM_SETCHECK, (WPARAM) !options.bNoAutoSaveExt, 0);
		SendDlgItemMessage(hwndDlg, IDC_SAVE_HISTORY, BM_SETCHECK, (WPARAM) !options.bNoSaveHistory, 0);
		SendDlgItemMessage(hwndDlg, IDC_FIND_SELECT, BM_SETCHECK, (WPARAM) !options.bNoFindAutoSelect, 0);
		SendDlgItemMessage(hwndDlg, IDC_FAVES, BM_SETCHECK, (WPARAM) !options.bNoFaves, 0);
		SendDlgItemMessage(hwndDlg, IDC_INSERT_TIME, BM_SETCHECK, (WPARAM) !options.bDontInsertTime, 0);
		SendDlgItemMessage(hwndDlg, IDC_WARNING_PROMPTS, BM_SETCHECK, (WPARAM) !options.bNoWarningPrompt, 0);
		SendDlgItemMessage(hwndDlg, IDC_SHOW_SCROLLBARS, BM_SETCHECK, (WPARAM) !options.bHideScrollbars, 0);
		SendDlgItemMessage(hwndDlg, IDC_UNDO_PROMPT, BM_SETCHECK, (WPARAM) !options.bSuppressUndoBufferPrompt, 0);
		SendMessage(hwndDlg, WM_COMMAND, MAKEWPARAM(IDC_STICKY_WINDOW, 0), 0);

		StringCchPrintf(szInt, ARRLEN(szInt), _T("%d"), options.nMaxMRU);
		SetDlgItemText(hwndDlg, IDC_EDIT_MAX_MRU, szInt);

		if (SetWindowTheme) SetWindowTheme(GetDlgItem(hwndDlg, IDC_BUTTON_FORMAT),_T(""),_T(""));
		SendDlgItemMessage(hwndDlg, IDC_BUTTON_FORMAT, BM_SETIMAGE, IMAGE_BITMAP, (LPARAM)(HANDLE)CreateMappedBitmap(hinstThis, IDB_DROP_ARROW, 0, NULL, 0));
		newFormat = options.nFormat;
		LocalizeDialog(IDD_PROPPAGE_A1, hwndDlg);
		return TRUE;
	case WM_NOTIFY:
		switch (((NMHDR FAR *)lParam)->code) {
		case PSN_KILLACTIVE:
			GetDlgItemText(hwndDlg, IDC_EDIT_MAX_MRU, szInt, 10);
			nTmp = _ttoi(szInt);
			if (nTmp < 0 || nTmp > 16) {
				ERROROUT(GetString(IDS_MAX_RECENT_WARNING));
				SetFocus(GetDlgItem(hwndDlg, IDC_EDIT_MAX_MRU));
				SetWindowLongPtr(hwndDlg, DWLP_MSGRESULT, TRUE);
			}
			return TRUE;
		case PSN_APPLY:
			GetDlgItemText(hwndDlg, IDC_EDIT_MAX_MRU, szInt, 3);
			nTmp = _ttoi(szInt);
			options.nMaxMRU = nTmp;

			options.bRecentOnOwn = (BST_CHECKED == SendDlgItemMessage(hwndDlg, IDC_RECENT, BM_GETCHECK, 0, 0));
			options.bContextCursor = (BST_CHECKED == SendDlgItemMessage(hwndDlg, IDC_CONTEXT_CURSOR, BM_GETCHECK, 0, 0));
			options.bCurrentFindFont = (BST_CHECKED == SendDlgItemMessage(hwndDlg, IDC_CURRENT_FIND_FONT, BM_GETCHECK, 0, 0));
			options.bPrintWithSecondaryFont = (BST_CHECKED == SendDlgItemMessage(hwndDlg, IDC_SECONDARY_PRINT_FONT, BM_GETCHECK, 0, 0));
			options.bStickyWindow = (BST_CHECKED == SendDlgItemMessage(hwndDlg, IDC_STICKY_WINDOW, BM_GETCHECK, 0, 0));
			options.bReadOnlyMenu = (BST_CHECKED == SendDlgItemMessage(hwndDlg, IDC_READONLY_MENU, BM_GETCHECK, 0, 0));
			options.bLinkDoubleClick = (BST_CHECKED == SendDlgItemMessage(hwndDlg, IDC_LINK_DC, BM_GETCHECK, 0, 0));
			// Positive check boxes for negative settings (see WM_INITDIALOG): the setting is TRUE when the box is not checked.
			options.bHideGotoOffset = (BST_CHECKED != SendDlgItemMessage(hwndDlg, IDC_SHOW_GOTO_OFFSET, BM_GETCHECK, 0, 0));
			options.bNoSmartHome = (BST_CHECKED != SendDlgItemMessage(hwndDlg, IDC_SMARTHOME, BM_GETCHECK, 0, 0));
			options.bNoAutoSaveExt = (BST_CHECKED != SendDlgItemMessage(hwndDlg, IDC_AUTO_SAVE_EXTENSIONS, BM_GETCHECK, 0, 0));
			options.bNoSaveHistory = (BST_CHECKED != SendDlgItemMessage(hwndDlg, IDC_SAVE_HISTORY, BM_GETCHECK, 0, 0));
			options.bNoFindAutoSelect = (BST_CHECKED != SendDlgItemMessage(hwndDlg, IDC_FIND_SELECT, BM_GETCHECK, 0, 0));
			options.bNoFaves = (BST_CHECKED != SendDlgItemMessage(hwndDlg, IDC_FAVES, BM_GETCHECK, 0, 0));
			options.bDontInsertTime = (BST_CHECKED != SendDlgItemMessage(hwndDlg, IDC_INSERT_TIME, BM_GETCHECK, 0, 0));
			options.bNoWarningPrompt = (BST_CHECKED != SendDlgItemMessage(hwndDlg, IDC_WARNING_PROMPTS, BM_GETCHECK, 0, 0));
			options.bHideScrollbars = (BST_CHECKED != SendDlgItemMessage(hwndDlg, IDC_SHOW_SCROLLBARS, BM_GETCHECK, 0, 0));
			options.bSuppressUndoBufferPrompt = (BST_CHECKED != SendDlgItemMessage(hwndDlg, IDC_UNDO_PROMPT, BM_GETCHECK, 0, 0));
			options.nFormat = newFormat;
			return TRUE;
		}
		return FALSE;
	case WM_DESTROY:
		newFormat = 0;
		return FALSE;
	case WM_COMMAND:
		switch (LOWORD(wParam)) {
		case IDC_STICKY_WINDOW:
			if (BST_CHECKED == SendDlgItemMessage(hwndDlg, IDC_STICKY_WINDOW, BM_GETCHECK, 0, 0))
				EnableWindow(GetDlgItem(hwndDlg, IDC_BUTTON_STICK), TRUE);
			else
				EnableWindow(GetDlgItem(hwndDlg, IDC_BUTTON_STICK), FALSE);
			break;
		case IDC_BUTTON_STICK:
			SaveWindowPlacement(hwnd);
			MessageBox(hwndDlg, GetString(IDS_STICKY_MESSAGE), GetString(STR_METAPAD), MB_ICONINFORMATION);
			break;
		case IDC_BUTTON_CLEAR_FIND:
			if (MessageBox(hwndDlg, GetString(IDS_CLEAR_FIND_WARNING), GetString(STR_METAPAD), MB_ICONEXCLAMATION | MB_OKCANCEL) == IDOK) {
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
			break;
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
			}
			break;
		case IDC_BUTTON_FORMAT:
			if (HIWORD(wParam) != BN_CLICKED) break;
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
			break;
		}
		return FALSE;
	default:
		return FALSE;
	}
}

BOOL CALLBACK Advanced2PageProc(HWND hwndDlg, UINT uMsg, WPARAM wParam, LPARAM lParam) {
	INT i;
	LPTSTR sz = NULL, buf = gTmpBuf;
	HINSTANCE hinstTemp;
	switch (uMsg) {
	case WM_INITDIALOG:
		SendDlgItemMessage(hwndDlg, IDC_EDIT_LANG_PLUGIN, EM_LIMITTEXT, (WPARAM)MAXFN-1, 0);
		SendDlgItemMessage(hwndDlg, IDC_CUSTOMDATE, EM_LIMITTEXT, (WPARAM)MAXDATEFORMAT-1, 0);
		SendDlgItemMessage(hwndDlg, IDC_CUSTOMDATE2, EM_LIMITTEXT, (WPARAM)MAXDATEFORMAT-1, 0);
		SetDlgItemText(hwndDlg, IDC_EDIT_LANG_PLUGIN, SCNUL(options.szLangPlugin));
		SetDlgItemText(hwndDlg, IDC_CUSTOMDATE, SCNUL(options.szCustomDate));
		SetDlgItemText(hwndDlg, IDC_CUSTOMDATE2, SCNUL(options.szCustomDate2));
		for (i = 0; i < 10; i++) {
			SendDlgItemMessage(hwndDlg, IDC_MACRO_1+i, EM_LIMITTEXT, (WPARAM)MAXMACRO-1, 0);
			SetDlgItemText(hwndDlg, IDC_MACRO_1+i, SCNUL(options.MacroArray[i]));
			StringCchPrintf(buf, GTMPBUF_LEN, GetString(IDC_TEXT_MACRO), (i+1)%10);
			SetDlgItemText(hwndDlg, IDC_TEXT_MACRO+i, buf);
		}
		if (!SCNUL(options.szLangPlugin)[0]) {
			SendDlgItemMessage(hwndDlg, IDC_RADIO_LANG_DEFAULT, BM_SETCHECK, (WPARAM)BST_CHECKED, 0);
			SendMessage(hwndDlg, WM_COMMAND, MAKEWPARAM(IDC_RADIO_LANG_DEFAULT, 0), 0);
		}
		else {
			SendDlgItemMessage(hwndDlg, IDC_RADIO_LANG_PLUGIN, BM_SETCHECK, (WPARAM)BST_CHECKED, 0);
			SendMessage(hwndDlg, WM_COMMAND, MAKEWPARAM(IDC_RADIO_LANG_PLUGIN, 0), 0);
		}
		LocalizeDialog(IDD_PROPPAGE_A2, hwndDlg);
		return TRUE;
	case WM_NOTIFY:
		switch (((NMHDR FAR *)lParam)->code) {
		case PSN_KILLACTIVE:
			if (BST_CHECKED == SendDlgItemMessage(hwndDlg, IDC_RADIO_LANG_PLUGIN, BM_GETCHECK, 0, 0)) {
				TCHAR* szPlugin = gTmpBuf;
				GetDlgItemText(hwndDlg, IDC_EDIT_LANG_PLUGIN, szPlugin, MAXFN);
				if (szPlugin[0] == _T('\0')) {
					ERROROUT(GetString(IDS_SELECT_PLUGIN_WARNING));
					SetFocus(GetDlgItem(hwndDlg, IDC_EDIT_LANG_PLUGIN));
					SetWindowLongPtr(hwndDlg, DWLP_MSGRESULT, TRUE);
				}
			}
			return TRUE;
		case PSN_APPLY:
			for (i = 0; i < 10; i++) {
				GetDlgItemText(hwndDlg, IDC_MACRO_1+i, buf, MAXMACRO);	SSTRCPY(options.MacroArray[i], buf);
			}
			GetDlgItemText(hwndDlg, IDC_CUSTOMDATE, buf, MAXDATEFORMAT);	SSTRCPY(options.szCustomDate, buf);
			GetDlgItemText(hwndDlg, IDC_CUSTOMDATE2, buf, MAXDATEFORMAT);	SSTRCPY(options.szCustomDate2, buf);

			if (BST_CHECKED == SendDlgItemMessage(hwndDlg, IDC_RADIO_LANG_DEFAULT, BM_GETCHECK, 0, 0)) {
				FREE(options.szLangPlugin);
			} else if (BST_CHECKED == SendDlgItemMessage(hwndDlg, IDC_RADIO_LANG_PLUGIN, BM_GETCHECK, 0, 0)) {
				GetDlgItemText(hwndDlg, IDC_EDIT_LANG_PLUGIN, buf, MAXFN);		SSTRCPY(options.szLangPlugin, buf);
			}
			break;
		}
		break;
	case WM_COMMAND:
		switch (LOWORD(wParam)) {
		case IDC_RADIO_LANG_DEFAULT:
			EnableWindow(GetDlgItem(hwndDlg, IDC_EDIT_LANG_PLUGIN), FALSE);
			EnableWindow(GetDlgItem(hwndDlg, IDC_BUTTON_BROWSE), FALSE);
			break;
		case IDC_RADIO_LANG_PLUGIN:
			EnableWindow(GetDlgItem(hwndDlg, IDC_EDIT_LANG_PLUGIN), TRUE);
			EnableWindow(GetDlgItem(hwndDlg, IDC_BUTTON_BROWSE), TRUE);
			break;
		case IDC_BUTTON_BROWSE:
			if (BrowseFile(hwndDlg, _T("dll"), NULL, FixFilterString((LPTSTR)GetString(IDS_FILTER_PLUGIN)), FALSE, FALSE, FALSE, &sz)){
				if (g_bDisablePluginVersionChecking) {
					SetDlgItemText(hwndDlg, IDC_EDIT_LANG_PLUGIN, sz);
				}
				else {
					if (LoadAndVerifyLanguagePlugin(sz, TRUE, &hinstTemp))
						SetDlgItemText(hwndDlg, IDC_EDIT_LANG_PLUGIN, sz);
					else {
						SendDlgItemMessage(hwndDlg, IDC_RADIO_LANG_DEFAULT, BM_SETCHECK, (WPARAM)BST_CHECKED, 0);
						SendDlgItemMessage(hwndDlg, IDC_RADIO_LANG_PLUGIN, BM_SETCHECK, (WPARAM)BST_UNCHECKED, 0);
						SendMessage(hwndDlg, WM_COMMAND, MAKEWPARAM(IDC_RADIO_LANG_DEFAULT, 0), 0);
					}
				}
			}
			FREE(sz);
		}
		break;
	default:
		return FALSE;
	}
	return TRUE;
}

BOOL CALLBACK ViewPageProc(HWND hwndDlg, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
	static LOGFONT TmpPrimaryFont, TmpSecondaryFont;
	static HFONT hfont = NULL, hfont2 = NULL;
	static COLORREF CustomClrs[16], TmpBackColour, TmpFontColour, TmpBackColour2, TmpFontColour2;
	static HBRUSH hbackbrush, hfontbrush;
	static HBRUSH hbackbrush2, hfontbrush2;

	switch (uMsg) {
	case WM_INITDIALOG:
		{
			TCHAR szInt[5];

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

			if (options.nPrimaryFont == 0)
				SendDlgItemMessage(hwndDlg, IDC_FONT_PRIMARY, BM_SETCHECK, (WPARAM)BST_CHECKED, 0);
			else
				SendDlgItemMessage(hwndDlg, IDC_FONT_PRIMARY_2, BM_SETCHECK, (WPARAM)BST_CHECKED, 0);

			if (options.nSecondaryFont == 0)
				SendDlgItemMessage(hwndDlg, IDC_FONT_SECONDARY, BM_SETCHECK, (WPARAM)BST_CHECKED, 0);
			else
				SendDlgItemMessage(hwndDlg, IDC_FONT_SECONDARY_2, BM_SETCHECK, (WPARAM)BST_CHECKED, 0);

			/*
			StringCchPrintf(szInt, ARRLEN(szInt), _T("%d"), options.nStatusFontWidth);
			SetDlgItemText(hwndDlg, IDC_EDIT_SB_FONT_WIDTH, szInt);
			*/

			StringCchPrintf(szInt, ARRLEN(szInt), _T("%d"), options.nSelectionMarginWidth);
			SetDlgItemText(hwndDlg, IDC_EDIT_SM_WIDTH, szInt);

			if (SetLWA) {
				StringCchPrintf(szInt, ARRLEN(szInt), _T("%d"), options.nTransparentPct);
				SetDlgItemText(hwndDlg, IDC_EDIT_TRANSPARENT, szInt);
			}
			else {
				EnableWindow(GetDlgItem(hwndDlg, IDC_STAT_TRANS), FALSE);
				EnableWindow(GetDlgItem(hwndDlg, IDC_EDIT_TRANSPARENT), FALSE);
			}

			SendDlgItemMessage(hwndDlg, IDC_FLAT_TOOLBAR, BM_SETCHECK, (WPARAM) options.bUnFlatToolbar, 0);
			SendDlgItemMessage(hwndDlg, IDC_DIGITGRP, BM_SETCHECK, (WPARAM) options.bDigitGrp, 0);
			SendDlgItemMessage(hwndDlg, IDC_SYSTEM_COLOURS, BM_SETCHECK, (WPARAM) options.bSystemColours, 0);
			SendDlgItemMessage(hwndDlg, IDC_SYSTEM_COLOURS2, BM_SETCHECK, (WPARAM) options.bSystemColours2, 0);
			SendMessage(hwndDlg, WM_COMMAND, MAKEWPARAM(IDC_SYSTEM_COLOURS, 0), 0);
			SendMessage(hwndDlg, WM_COMMAND, MAKEWPARAM(IDC_SYSTEM_COLOURS2, 0), 0);

			LocalizeDialog(IDD_PROPPAGE_VIEW, hwndDlg);
			hfont = CreateFontForDpi(&TmpPrimaryFont, DpiForWindow(hwndDlg));
			SendDlgItemMessage(hwndDlg, IDC_BTN_FONT1, WM_SETFONT, (WPARAM)hfont, 0);
			hfont2 = CreateFontForDpi(&TmpSecondaryFont, DpiForWindow(hwndDlg));
			SendDlgItemMessage(hwndDlg, IDC_BTN_FONT2, WM_SETFONT, (WPARAM)hfont2, 0);
		}
		return TRUE;
	case WM_NOTIFY:
		switch (((NMHDR FAR *)lParam)->code) {
		case PSN_KILLACTIVE:
			{
				TCHAR szInt[10];
				INT nTmp;

				/*
				GetDlgItemText(hwndDlg, IDC_EDIT_SB_FONT_WIDTH, szInt, 10);
				nTmp = _ttoi(szInt);
				if (nTmp < 1 || nTmp > 1000) {
					ERROROUT(_T("Enter a font size between 1 and 1000"));
					SetFocus(GetDlgItem(hwndDlg, IDC_EDIT_SB_FONT_WIDTH));
					SetWindowLongPtr(hwndDlg, DWLP_MSGRESULT, TRUE);
				}
				*/

				GetDlgItemText(hwndDlg, IDC_EDIT_SM_WIDTH, szInt, 10);
				nTmp = _ttoi(szInt);
				if (nTmp < 0 || nTmp > 300) {
					ERROROUT(GetString(IDS_MARGIN_WIDTH_WARNING));
					SetFocus(GetDlgItem(hwndDlg, IDC_EDIT_SM_WIDTH));
					SetWindowLongPtr(hwndDlg, DWLP_MSGRESULT, TRUE);
				}


				GetDlgItemText(hwndDlg, IDC_EDIT_TRANSPARENT, szInt, 10);
				nTmp = _ttoi(szInt);
				if (SetLWA && (nTmp < 1 || nTmp > 99)) {
					ERROROUT(GetString(IDS_TRANSPARENCY_WARNING));
					SetFocus(GetDlgItem(hwndDlg, IDC_EDIT_TRANSPARENT));
					SetWindowLongPtr(hwndDlg, DWLP_MSGRESULT, TRUE);
				}

				return TRUE;
			}
		case PSN_APPLY:
			{

				TCHAR szInt[5];
				INT nTmp;
/*
				GetDlgItemText(hwndDlg, IDC_EDIT_SB_FONT_WIDTH, szInt, 5);
				nTmp = _ttoi(szInt);
				options.nStatusFontWidth = nTmp;
*/
				GetDlgItemText(hwndDlg, IDC_EDIT_SM_WIDTH, szInt, 5);
				nTmp = _ttoi(szInt);
				options.nSelectionMarginWidth = nTmp;

				GetDlgItemText(hwndDlg, IDC_EDIT_TRANSPARENT, szInt, 5);
				nTmp = _ttoi(szInt);
				options.nTransparentPct = nTmp;

				if (BST_CHECKED == SendDlgItemMessage(hwndDlg, IDC_FONT_PRIMARY, BM_GETCHECK, 0, 0))
					options.nPrimaryFont = 0;
				else
					options.nPrimaryFont = 1;

				if (BST_CHECKED == SendDlgItemMessage(hwndDlg, IDC_FONT_SECONDARY, BM_GETCHECK, 0, 0))
					options.nSecondaryFont = 0;
				else
					options.nSecondaryFont = 1;

				if (BST_CHECKED == SendDlgItemMessage(hwndDlg, IDC_SYSTEM_COLOURS, BM_GETCHECK, 0, 0))
					options.bSystemColours = TRUE;
				else
					options.bSystemColours = FALSE;

				if (BST_CHECKED == SendDlgItemMessage(hwndDlg, IDC_SYSTEM_COLOURS2, BM_GETCHECK, 0, 0))
					options.bSystemColours2 = TRUE;
				else
					options.bSystemColours2 = FALSE;

				options.bUnFlatToolbar = (BST_CHECKED == SendDlgItemMessage(hwndDlg, IDC_FLAT_TOOLBAR, BM_GETCHECK, 0, 0));
				options.bDigitGrp = (BST_CHECKED == SendDlgItemMessage(hwndDlg, IDC_DIGITGRP, BM_GETCHECK, 0, 0));
				options.PrimaryFont = TmpPrimaryFont;
				options.SecondaryFont = TmpSecondaryFont;
				options.BackColour = TmpBackColour;
				options.FontColour = TmpFontColour;
				options.BackColour2 = TmpBackColour2;
				options.FontColour2 = TmpFontColour2;
			}
		case PSN_RESET:
			if (hfont) DeleteObject(hfont);
			if (hfont2) DeleteObject(hfont2);
			if (hbackbrush) DeleteObject(hbackbrush);
			if (hfontbrush) DeleteObject(hfontbrush);
			if (hbackbrush2) DeleteObject(hbackbrush2);
			if (hfontbrush2) DeleteObject(hfontbrush2);
			break;
		}
		break;
	case WM_CTLCOLORBTN:
		if (GetDlgItem(hwndDlg, IDC_COLOUR_BACK) == (HWND)lParam) return (BOOL)hbackbrush;
		if (GetDlgItem(hwndDlg, IDC_COLOUR_FONT) == (HWND)lParam) return (BOOL)hfontbrush;
		if (GetDlgItem(hwndDlg, IDC_COLOUR_BACK2) == (HWND)lParam) return (BOOL)hbackbrush2;
		if (GetDlgItem(hwndDlg, IDC_COLOUR_FONT2) == (HWND)lParam) return (BOOL)hfontbrush2;
		return FALSE;
	case WM_COMMAND:
		switch (LOWORD(wParam)) {
		case IDC_COLOUR_BACK:
		case IDC_COLOUR_FONT:
		case IDC_COLOUR_BACK2:
		case IDC_COLOUR_FONT2:
			{
				CHOOSECOLOR cc;

				ZeroMemory(&cc, sizeof(CHOOSECOLOR));
				cc.lStructSize = sizeof(CHOOSECOLOR);
				cc.hwndOwner = hwndDlg;
				cc.lpCustColors = (LPDWORD) CustomClrs;
				cc.Flags = CC_FULLOPEN | CC_RGBINIT;
				switch (LOWORD(wParam)) {
				case IDC_COLOUR_BACK:
					cc.rgbResult = TmpBackColour;
					if (ChooseColor(&cc)) {
						TmpBackColour = cc.rgbResult;
						if (hbackbrush)
							DeleteObject(hbackbrush);
						hbackbrush = CreateSolidBrush(TmpBackColour);
						InvalidateRect(GetDlgItem(hwndDlg, IDC_COLOUR_BACK), NULL, TRUE);
					}
					break;
				case IDC_COLOUR_FONT:
					cc.rgbResult = TmpFontColour;
					if (ChooseColor(&cc)) {
						TmpFontColour = cc.rgbResult;
						if (hfontbrush)
							DeleteObject(hfontbrush);
						hfontbrush = CreateSolidBrush(TmpFontColour);
						InvalidateRect(GetDlgItem(hwndDlg, IDC_COLOUR_FONT), NULL, TRUE);
					}
					break;
				case IDC_COLOUR_BACK2:
					cc.rgbResult = TmpBackColour2;
					if (ChooseColor(&cc)) {
						TmpBackColour2 = cc.rgbResult;
						if (hbackbrush2)
							DeleteObject(hbackbrush2);
						hbackbrush2 = CreateSolidBrush(TmpBackColour2);
						InvalidateRect(GetDlgItem(hwndDlg, IDC_COLOUR_BACK2), NULL, TRUE);
					}
					break;
				case IDC_COLOUR_FONT2:
					cc.rgbResult = TmpFontColour2;
					if (ChooseColor(&cc)) {
						TmpFontColour2 = cc.rgbResult;
						if (hfontbrush2)
							DeleteObject(hfontbrush2);
						hfontbrush2 = CreateSolidBrush(TmpFontColour2);
						InvalidateRect(GetDlgItem(hwndDlg, IDC_COLOUR_FONT2), NULL, TRUE);
					}
					break;
				}
			}
			return TRUE;
		case IDC_BTN_FONT1:
			{
				CHOOSEFONT cf;
				LOGFONT lf = TmpPrimaryFont;

				// ChooseFont works in pixels at the system DPI; settings hold pixels at 96 DPI.
				lf.lfHeight = FontHeightForChooseFont(lf.lfHeight);
				lf.lfWidth = 0;
				ZeroMemory(&cf, sizeof(CHOOSEFONT));
				cf.lStructSize = sizeof(CHOOSEFONT);
				cf.hwndOwner = hwndDlg;
				cf.lpLogFont = &lf;
				cf.Flags = CF_SCREENFONTS | CF_INITTOLOGFONTSTRUCT;
				if (ChooseFont(&cf)) {
					lf.lfHeight = cf.iPointSize > 0 ? FontHeightFromPoints(cf.iPointSize) : MulDiv(lf.lfHeight, 96, (int)GetDpiForSystem());
					lf.lfWidth = 0;
					TmpPrimaryFont = lf;
					if (hfont)
						DeleteObject(hfont);
					hfont = CreateFontForDpi(&TmpPrimaryFont, DpiForWindow(hwndDlg));
					SendDlgItemMessage(hwndDlg, IDC_BTN_FONT1, WM_SETFONT, (WPARAM)hfont, 0);
					SendDlgItemMessage(hwndDlg, IDC_FONT_PRIMARY, BM_SETCHECK, (WPARAM)FALSE, 0);
					SendDlgItemMessage(hwndDlg, IDC_FONT_PRIMARY_2, BM_SETCHECK, (WPARAM)TRUE, 0);
				}
				InvalidateRect(GetDlgItem(hwndDlg, IDC_BTN_FONT1), NULL, TRUE);
			}
			break;
		case IDC_BTN_FONT2:
			{
				CHOOSEFONT cf;
				LOGFONT lf = TmpSecondaryFont;

				// ChooseFont works in pixels at the system DPI; settings hold pixels at 96 DPI.
				lf.lfHeight = FontHeightForChooseFont(lf.lfHeight);
				lf.lfWidth = 0;
				ZeroMemory(&cf, sizeof(CHOOSEFONT));
				cf.lStructSize = sizeof(CHOOSEFONT);
				cf.hwndOwner = hwndDlg;
				cf.lpLogFont = &lf;
				cf.Flags = CF_SCREENFONTS | CF_INITTOLOGFONTSTRUCT;
				if (ChooseFont(&cf)) {
					lf.lfHeight = cf.iPointSize > 0 ? FontHeightFromPoints(cf.iPointSize) : MulDiv(lf.lfHeight, 96, (int)GetDpiForSystem());
					lf.lfWidth = 0;
					TmpSecondaryFont = lf;
					if (hfont2)
						DeleteObject(hfont2);
					hfont2 = CreateFontForDpi(&TmpSecondaryFont, DpiForWindow(hwndDlg));
					SendDlgItemMessage(hwndDlg, IDC_BTN_FONT2, WM_SETFONT, (WPARAM)hfont2, 0);
					SendDlgItemMessage(hwndDlg, IDC_FONT_SECONDARY, BM_SETCHECK, (WPARAM)FALSE, 0);
					SendDlgItemMessage(hwndDlg, IDC_FONT_SECONDARY_2, BM_SETCHECK, (WPARAM)TRUE, 0);
				}
				InvalidateRect(GetDlgItem(hwndDlg, IDC_BTN_FONT2), NULL, TRUE);
			}
			break;
		case IDC_SYSTEM_COLOURS:
			{
				BOOL bEnable;
				if (BST_CHECKED == SendDlgItemMessage(hwndDlg, IDC_SYSTEM_COLOURS, BM_GETCHECK, 0, 0)) {
					if (hfontbrush)
						DeleteObject(hfontbrush);
					hfontbrush = GetSysColorBrush(COLOR_WINDOWTEXT);
					TmpFontColour = GetSysColor(COLOR_WINDOWTEXT);

					if (hbackbrush)
						DeleteObject(hbackbrush);
					hbackbrush = GetSysColorBrush(COLOR_WINDOW);
					TmpBackColour = GetSysColor(COLOR_WINDOW);

					InvalidateRect(GetDlgItem(hwndDlg, IDC_COLOUR_BACK), NULL, TRUE);
					InvalidateRect(GetDlgItem(hwndDlg, IDC_COLOUR_FONT), NULL, TRUE);
					bEnable = FALSE;
				}
				else
					bEnable = TRUE;
				EnableWindow(GetDlgItem(hwndDlg, IDC_STAT_FONT), bEnable);
				EnableWindow(GetDlgItem(hwndDlg, IDC_STAT_WIND), bEnable);
				EnableWindow(GetDlgItem(hwndDlg, IDC_COLOUR_BACK), bEnable);
				EnableWindow(GetDlgItem(hwndDlg, IDC_COLOUR_FONT), bEnable);
			}
			return FALSE;
		case IDC_SYSTEM_COLOURS2:
			{
				BOOL bEnable;
				if (BST_CHECKED == SendDlgItemMessage(hwndDlg, IDC_SYSTEM_COLOURS2, BM_GETCHECK, 0, 0)) {
					if (hfontbrush2)
						DeleteObject(hfontbrush2);
					hfontbrush2 = GetSysColorBrush(COLOR_WINDOWTEXT);
					TmpFontColour2 = GetSysColor(COLOR_WINDOWTEXT);

					if (hbackbrush2)
						DeleteObject(hbackbrush2);
					hbackbrush2 = GetSysColorBrush(COLOR_WINDOW);
					TmpBackColour2 = GetSysColor(COLOR_WINDOW);

					InvalidateRect(GetDlgItem(hwndDlg, IDC_COLOUR_BACK2), NULL, TRUE);
					InvalidateRect(GetDlgItem(hwndDlg, IDC_COLOUR_FONT2), NULL, TRUE);
					bEnable = FALSE;
				}
				else
					bEnable = TRUE;
				EnableWindow(GetDlgItem(hwndDlg, IDC_STAT_FONT2), bEnable);
				EnableWindow(GetDlgItem(hwndDlg, IDC_STAT_WIND2), bEnable);
				EnableWindow(GetDlgItem(hwndDlg, IDC_COLOUR_BACK2), bEnable);
				EnableWindow(GetDlgItem(hwndDlg, IDC_COLOUR_FONT2), bEnable);
			}
			return FALSE;
		}
		break;
	default:
		return FALSE;
	}
	return TRUE;
}

BOOL CALLBACK GeneralPageProc(HWND hwndDlg, UINT uMsg, WPARAM wParam, LPARAM lParam) {
	LPTSTR sz = NULL, buf = gTmpBuf;
	TCHAR szInt[5];
	int nTmp;
	switch (uMsg) {
	case WM_INITDIALOG:
		CenterWindow(GetParent(hwndDlg));
		SendDlgItemMessage(hwndDlg, IDC_EDIT_BROWSER, EM_LIMITTEXT, (WPARAM)MAXFN-1, 0);
		SendDlgItemMessage(hwndDlg, IDC_EDIT_ARGS, EM_LIMITTEXT, (WPARAM)MAXARGS-1, 0);
		SendDlgItemMessage(hwndDlg, IDC_EDIT_QUOTE, EM_LIMITTEXT, (WPARAM)MAXQUOTE-1, 0);
		SetDlgItemText(hwndDlg, IDC_EDIT_BROWSER, SCNUL(options.szBrowser));
		SetDlgItemText(hwndDlg, IDC_EDIT_ARGS, SCNUL(options.szArgs));
		SetDlgItemText(hwndDlg, IDC_EDIT_BROWSER2, SCNUL(options.szBrowser2));
		SetDlgItemText(hwndDlg, IDC_EDIT_ARGS2, SCNUL(options.szArgs2));
		SetDlgItemText(hwndDlg, IDC_EDIT_QUOTE, SCNUL(options.szQuote));
		SendDlgItemMessage(hwndDlg, IDC_CHECK_QUICKEXIT, BM_SETCHECK, (WPARAM) options.bQuickExit, 0);
		SendDlgItemMessage(hwndDlg, IDC_CHECK_SAVEMENUSETTINGS, BM_SETCHECK, (WPARAM) options.bSaveMenuSettings, 0);
		SendDlgItemMessage(hwndDlg, IDC_CHECK_SAVEWINDOWPLACEMENT, BM_SETCHECK, (WPARAM) options.bSaveWindowPlacement, 0);
		SendDlgItemMessage(hwndDlg, IDC_CHECK_SAVEDIRECTORY, BM_SETCHECK, (WPARAM) options.bSaveDirectory, 0);
		SendDlgItemMessage(hwndDlg, IDC_CHECK_LAUNCH_CLOSE, BM_SETCHECK, (WPARAM) options.bLaunchClose, 0);
		SendDlgItemMessage(hwndDlg, IDC_FIND_AUTO_WRAP, BM_SETCHECK, (WPARAM)options.bFindAutoWrap, 0);
		SendDlgItemMessage(hwndDlg, IDC_AUTO_INDENT, BM_SETCHECK, (WPARAM)options.bAutoIndent, 0);
		SendDlgItemMessage(hwndDlg, IDC_INSERT_SPACES, BM_SETCHECK, (WPARAM)options.bInsertSpaces, 0);
		// "Show directory in caption" is the opposite of the setting it shows, bNoCaptionDir (see AdvancedPageProc).
		SendDlgItemMessage(hwndDlg, IDC_CAPTION_DIR, BM_SETCHECK, (WPARAM)!options.bNoCaptionDir, 0);

		StringCchPrintf(szInt, ARRLEN(szInt), _T("%d"), options.nTabStops);
		SetDlgItemText(hwndDlg, IDC_TAB_STOP, szInt);

		if (options.nLaunchSave == 0)
			SendDlgItemMessage(hwndDlg, IDC_LAUNCH_SAVE0, BM_SETCHECK, (WPARAM)BST_CHECKED, 0);
		else if (options.nLaunchSave == 1)
			SendDlgItemMessage(hwndDlg, IDC_LAUNCH_SAVE1, BM_SETCHECK, (WPARAM)BST_CHECKED, 0);
		else
			SendDlgItemMessage(hwndDlg, IDC_LAUNCH_SAVE2, BM_SETCHECK, (WPARAM)BST_CHECKED, 0);
		LocalizeDialog(IDD_PROPPAGE_GENERAL, hwndDlg);
		return TRUE;
	case WM_NOTIFY:
		switch (((NMHDR FAR *)lParam)->code) {
		case PSN_KILLACTIVE:
			GetDlgItemText(hwndDlg, IDC_TAB_STOP, szInt, 5);
			nTmp = _ttoi(szInt);
			if (nTmp < 1 || nTmp > 100) {
				ERROROUT(GetString(IDS_TAB_SIZE_WARNING));
				SetFocus(GetDlgItem(hwndDlg, IDC_TAB_STOP));
				SetWindowLongPtr(hwndDlg, DWLP_MSGRESULT, TRUE);
			}
			return TRUE;
		case PSN_APPLY:
			GetDlgItemText(hwndDlg, IDC_TAB_STOP, szInt, 5);
			nTmp = _ttoi(szInt);
			options.nTabStops = nTmp;

			GetDlgItemText(hwndDlg, IDC_EDIT_BROWSER, buf, MAXFN);		SSTRCPY(options.szBrowser, buf);
			GetDlgItemText(hwndDlg, IDC_EDIT_ARGS, buf, MAXARGS);		SSTRCPY(options.szArgs, buf);
			GetDlgItemText(hwndDlg, IDC_EDIT_BROWSER2, buf, MAXFN);		SSTRCPY(options.szBrowser2, buf);
			GetDlgItemText(hwndDlg, IDC_EDIT_ARGS2, buf, MAXARGS);		SSTRCPY(options.szArgs2, buf);
			GetDlgItemText(hwndDlg, IDC_EDIT_QUOTE, buf, MAXQUOTE);		SSTRCPY(options.szQuote, buf);

			if (BST_CHECKED == SendDlgItemMessage(hwndDlg, IDC_LAUNCH_SAVE0, BM_GETCHECK, 0, 0))
				options.nLaunchSave = 0;
			else if (BST_CHECKED == SendDlgItemMessage(hwndDlg, IDC_LAUNCH_SAVE1, BM_GETCHECK, 0, 0))
				options.nLaunchSave = 1;
			else
				options.nLaunchSave = 2;

			options.bNoCaptionDir = (BST_CHECKED != SendDlgItemMessage(hwndDlg, IDC_CAPTION_DIR, BM_GETCHECK, 0, 0));
			options.bAutoIndent = (BST_CHECKED == SendDlgItemMessage(hwndDlg, IDC_AUTO_INDENT, BM_GETCHECK, 0, 0));
			options.bInsertSpaces = (BST_CHECKED == SendDlgItemMessage(hwndDlg, IDC_INSERT_SPACES, BM_GETCHECK, 0, 0));
			options.bFindAutoWrap = (BST_CHECKED == SendDlgItemMessage(hwndDlg, IDC_FIND_AUTO_WRAP, BM_GETCHECK, 0, 0));
			options.bLaunchClose = (BST_CHECKED == SendDlgItemMessage(hwndDlg, IDC_CHECK_LAUNCH_CLOSE, BM_GETCHECK, 0, 0));
			options.bQuickExit = (BST_CHECKED == SendDlgItemMessage(hwndDlg, IDC_CHECK_QUICKEXIT, BM_GETCHECK, 0, 0));
			options.bSaveWindowPlacement = (BST_CHECKED == SendDlgItemMessage(hwndDlg, IDC_CHECK_SAVEWINDOWPLACEMENT, BM_GETCHECK, 0, 0));
			options.bSaveMenuSettings = (BST_CHECKED == SendDlgItemMessage(hwndDlg, IDC_CHECK_SAVEMENUSETTINGS, BM_GETCHECK, 0, 0));
			options.bSaveDirectory = (BST_CHECKED == SendDlgItemMessage(hwndDlg, IDC_CHECK_SAVEDIRECTORY, BM_GETCHECK, 0, 0));
			break;
		}
		break;
	case WM_COMMAND:
		switch (LOWORD(wParam)) {
		case IDC_BUTTON_BROWSE:
		case IDC_BUTTON_BROWSE2:
			if (BrowseFile(hwndDlg, _T("exe"), NULL, FixFilterString((LPTSTR)GetString(IDS_FILTER_EXEC)), FALSE, FALSE, FALSE, &sz))
				SetDlgItemText(hwndDlg, LOWORD(wParam) == IDC_BUTTON_BROWSE ? IDC_EDIT_BROWSER : IDC_EDIT_BROWSER2, sz);
			FREE(sz);
		}
		break;
	default:
		return FALSE;
	}
	return TRUE;
}

int CALLBACK SheetInitProc(HWND hwndDlg, UINT uMsg, LPARAM lParam) {
	if (uMsg == PSCB_PRECREATE) {
		if (((LPDLGTEMPLATEEX)lParam)->signature == 0xFFFF)
			((LPDLGTEMPLATEEX)lParam)->style &= ~DS_CONTEXTHELP;
		else
			((LPDLGTEMPLATE)lParam)->style &= ~DS_CONTEXTHELP;
	}
	return TRUE;
}
