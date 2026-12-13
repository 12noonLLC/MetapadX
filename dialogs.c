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
 * @file dialogs.c
 * @brief The About, Go To, Add Favorite and code page dialogs.
 */

#include "pch.h"


void CenterWindow(HWND hwndCenter)
{
	RECT r1, r2;
	GetWindowRect(GetParent(hwndCenter), &r1);
	GetWindowRect(hwndCenter, &r2);
	SetWindowPos(hwndCenter, HWND_TOP, (((r1.right - r1.left) - (r2.right - r2.left)) / 2) + r1.left, (((r1.bottom - r1.top) - (r2.bottom - r2.top)) / 2) + r1.top, 0, 0, SWP_NOZORDER | SWP_NOSIZE | SWP_NOACTIVATE);
}

BOOL CALLBACK AboutDialogProc(HWND hwndDlg, UINT uMsg, WPARAM wParam, LPARAM lParam) {
	static HFONT hfontTitle = NULL;
	static LOGFONT lfTitle;		//hfontTitle at the DPI below
	static UINT dpiTitle = 0;
	switch (uMsg) {
		case WM_INITDIALOG: {
			HFONT hfontDlg = (HFONT)SendMessage(hwndDlg, WM_GETFONT, 0, 0);
			CenterWindow(hwndDlg);
			SetWindowPos(client, 0, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED); // hack for icon jitter
			// The product name, in a larger semibold version of the dialog font. The dialog manager
			// would set the dialog font on it again on a DPI change: WM_DPICHANGED rescales it instead.
			if (hfontDlg && GetObject(hfontDlg, sizeof(lfTitle), &lfTitle)) {
				lfTitle.lfHeight = lfTitle.lfHeight * 3 / 2;
				lfTitle.lfWidth = 0;
				lfTitle.lfWeight = FW_SEMIBOLD;
				dpiTitle = DpiForWindow(hwndDlg);
				SetDialogControlDpiChangeBehavior(GetDlgItem(hwndDlg, IDC_STATICX), DCDC_DISABLE_FONT_UPDATE, DCDC_DISABLE_FONT_UPDATE);
				if ((hfontTitle = CreateFontIndirect(&lfTitle)) != NULL)
					SendDlgItemMessage(hwndDlg, IDC_STATICX, WM_SETFONT, (WPARAM)hfontTitle, FALSE);
			}
			// The About box is not passed to LocalizeDialog: that would replace the dialog font
			// with DEFAULT_GUI_FONT. Its texts are product names, notices and links.
			SetWindowText(hwndDlg, GetString(STR_ABOUT_TITLE));
			SetDlgItemText(hwndDlg, IDC_STATICX, GetString(STR_METAPAD));
			SetDlgItemText(hwndDlg, IDC_ABOUT_VERSION, GetString(STR_ABOUT));
			SetDlgItemText(hwndDlg, IDC_LINK_PROJECT, GetString(STR_URL));
			SetDlgItemText(hwndDlg, IDC_ABOUT_OWNER, GetString(STR_ABOUT_OWNER));
			SetDlgItemText(hwndDlg, IDC_LINK_COMPANY, GetString(STR_URL_COMPANY));
			SetDlgItemText(hwndDlg, IDC_STATIC_COPYRIGHT, GetString(STR_COPYRIGHT));
			SetDlgItemText(hwndDlg, IDC_LINK_LICENSE, GetString(STR_ABOUT_LICENSE));
			SetDlgItemText(hwndDlg, IDOK, GetString(IDC_OK));
			// Start on OK rather than on the first link.
			SetFocus(GetDlgItem(hwndDlg, IDOK));
			return FALSE;
		}
		case WM_DPICHANGED:
			if (hfontTitle && dpiTitle) {
				LOGFONT lf = lfTitle;
				HFONT hfontNew;
				lf.lfHeight = MulDiv(lfTitle.lfHeight, HIWORD(wParam), (int)dpiTitle);
				if ((hfontNew = CreateFontIndirect(&lf)) != NULL) {
					SendDlgItemMessage(hwndDlg, IDC_STATICX, WM_SETFONT, (WPARAM)hfontNew, TRUE);
					DeleteObject(hfontTitle);
					hfontTitle = hfontNew;
				}
			}
			return FALSE;	//the dialog manager resizes the dialog and lays it out again
		case WM_DESTROY:
			if (hfontTitle) {
				DeleteObject(hfontTitle);
				hfontTitle = NULL;
			}
			return FALSE;
		case WM_NOTIFY: {
			const NMLINK* pnml = (const NMLINK*)lParam;
			if ((pnml->hdr.code == NM_CLICK || pnml->hdr.code == NM_RETURN) &&
				(pnml->hdr.idFrom == IDC_LINK_PROJECT || pnml->hdr.idFrom == IDC_LINK_COMPANY || pnml->hdr.idFrom == IDC_LINK_LICENSE)) {
				ShellExecute(hwndDlg, _T("open"), pnml->item.szUrl, NULL, NULL, SW_SHOWNORMAL);
				return TRUE;
			}
			return FALSE;
		}
		case WM_COMMAND:
			switch (LOWORD(wParam)) {
				case IDOK:
				case IDCANCEL:
					EndDialog(hwndDlg, wParam);
					break;
				case IDC_ABOUT_LOGO:
					if (HIWORD(wParam) == STN_CLICKED)
						ShellExecute(hwndDlg, _T("open"), _T(VI_URL_COMPANY), NULL, NULL, SW_SHOWNORMAL);
					break;
			}
			break;
		default:
			return FALSE;
	}
	return TRUE;
}

BOOL CALLBACK AboutPluginDialogProc(HWND hwndDlg, UINT uMsg, WPARAM wParam, LPARAM lParam) {
	switch (uMsg) {
		case WM_INITDIALOG:
			SetDlgItemText(hwndDlg, IDC_EDIT_PLUGIN_LANG, GetString(IDS_PLUGIN_LANGUAGE));
			SetDlgItemText(hwndDlg, IDC_EDIT_PLUGIN_RELEASE, GetString(IDS_PLUGIN_RELEASE));
			SetDlgItemText(hwndDlg, IDC_EDIT_PLUGIN_TRANSLATOR, GetString(IDS_PLUGIN_TRANSLATOR));
			SetDlgItemText(hwndDlg, IDC_EDIT_PLUGIN_EMAIL, GetString(IDS_PLUGIN_EMAIL));
			LocalizeDialog(IDD_ABOUT_PLUGIN, hwndDlg);
			CenterWindow(hwndDlg);
			return TRUE;
		case WM_COMMAND:
			switch (LOWORD(wParam)) {
				case IDOK:
				case IDCANCEL:
					EndDialog(hwndDlg, wParam);
			}
			return TRUE;
		default:
			return FALSE;
	}
}

BOOL CALLBACK GotoDialogProc(HWND hwndDlg, UINT uMsg, WPARAM wParam, LPARAM lParam) {
	TCHAR szLine[12];
	LONG lLine, lCol = 0;
	switch (uMsg) {
		case WM_INITDIALOG:
			CenterWindow(hwndDlg);
			lCol = GetColNum(-1, -1, NULL, &lLine, NULL);
			StringCchPrintf(szLine, ARRLEN(szLine), _T("%d"), lLine+1);
			SetDlgItemText(hwndDlg, IDC_LINE, szLine);
			if (!options.bShowGotoOffset) {
				HWND hwndItem = GetDlgItem(hwndDlg, IDC_OFFSET);
				ShowWindow(hwndItem, SW_HIDE);
				hwndItem = GetDlgItem(hwndDlg, IDC_OFFSET_TEXT);
				ShowWindow(hwndItem, SW_HIDE);
			} else {
				StringCchPrintf(szLine, ARRLEN(szLine), _T("%d"), lCol);
				SetDlgItemText(hwndDlg, IDC_OFFSET, szLine);
				SendDlgItemMessage(hwndDlg, IDC_LINE, EM_SETSEL, 0, (LPARAM)-1);
			}
			LocalizeDialog(IDD_GOTO, hwndDlg);
			return TRUE;
		case WM_COMMAND:
			switch (LOWORD(wParam)) {
				case IDOK:
					GetDlgItemText(hwndDlg, IDC_LINE, szLine, 12);
					lLine = _ttol(szLine);
					if (options.bShowGotoOffset) {
						GetDlgItemText(hwndDlg, IDC_OFFSET, szLine, 12);
						lCol = _ttol(szLine);
					}
					GotoLine(lLine, lCol);
				case IDCANCEL:
					EndDialog(hwndDlg, wParam);
			}
			return TRUE;
		default:
			return FALSE;
	}
}

BOOL CALLBACK AddFavDialogProc(HWND hwndDlg, UINT uMsg, WPARAM wParam, LPARAM lParam) {
	TCHAR* szName = gTmpBuf;
	switch (uMsg) {
		case WM_INITDIALOG: {
			SetDlgItemText(hwndDlg, IDC_DATA, SCNUL8(szCaptionFile)+8);
			CenterWindow(hwndDlg);
			LocalizeDialog(IDD_FAV_NAME, hwndDlg);
			return TRUE;
		}
		case WM_COMMAND:
			switch (LOWORD(wParam)) {
				case IDOK:
					GetDlgItemText(hwndDlg, IDC_DATA, szName, MAXFN);
					WritePrivateProfileString(GetString(STR_FAV_APPNAME), szName, SCNUL(szFile), SCNUL(szFav));
					PopulateFavourites();
				case IDCANCEL:
					EndDialog(hwndDlg, wParam);
			}
			return TRUE;
		default:
			return FALSE;
	}
}

BOOL CALLBACK CPDialogProc(HWND hwndDlg, UINT uMsg, WPARAM wParam, LPARAM lParam) {
	LONG i, j;
	TCHAR buf[64], buf2[128];
	switch (uMsg) {
		case WM_INITDIALOG:
			CenterWindow(hwndDlg);
			for (i=0, j=GetNumKnownCPs(); i < j; i++) {
				PrintCPName(GetKnownCP(i), buf, ARRLEN(buf), _T("%d"));
				SendDlgItemMessage(hwndDlg, IDC_DATA, CB_ADDSTRING, 0, (LPARAM)buf);
			}
			LocalizeDialog(IDD_CP, hwndDlg);
			return TRUE;
		case WM_COMMAND:
			switch (LOWORD(wParam)) {
				case IDOK:
					GetDlgItemText(hwndDlg, IDC_DATA, buf, 16);
					i = _ttol(buf);
					if ((!i && (*buf < _T('0') || *buf > _T('9'))) || i < 0 || i > 0xffff || !MultiByteToWideChar(i, 0, (LPCSTR)_T(""), 1, NULL, 0)) {
						ERROROUT(GetString(IDS_ENC_BAD));
						SetFocus(hwndDlg);
						break;
					}
					if (newFormat) {
						newFormat = (1<<31) | (newFormat & 0xfff0000) | (WORD)i;
						PrintCPName((WORD)i, buf, ARRLEN(buf), GetString(ID_ENC_CODEPAGE));
						StringCchPrintf(buf2, ARRLEN(buf2), GetString(IDS_SETDEF_FORMAT_WARN), buf);
						MSGOUT(buf2);
					} else SetFileFormat((WORD)i | (1<<31), 1);
				case IDCANCEL:
					EndDialog(hwndDlg, wParam);
			}
			return TRUE;
		case WM_DESTROY:
			if (!newFormat) SetFocus(client);
			return FALSE;
		default:
			return FALSE;
	}
}

/**
 * Asks a question about the document's file.
 * @param question The string that asks it, with the file's name.
 * @param details The string that says what happened.
 * @param ids The buttons' strings, which are their IDs too. The first is the default.
 * @param n The number of buttons, at most 2.
 * @param flags The buttons of Windows' own to add (TDCBF_).
 * @return The button, or IDCANCEL.
 */
int AskAboutFile(WORD question, WORD details, const WORD* ids, int n, TASKDIALOG_COMMON_BUTTON_FLAGS flags)
{
	TCHAR title[MAX_PATH + 100], text[MAXSTRING], names[2][64];	//copies: a language plugin's strings share one buffer
	TASKDIALOG_BUTTON buttons[2];
	TASKDIALOGCONFIG tdc;
	LPCTSTR name = lstrrchr(szFile, _T('\\'));
	int i, button = IDCANCEL;

	StringCchPrintf(title, ARRLEN(title), GetString(question), name ? name + 1 : szFile);
	StringCchCopy(text, ARRLEN(text), GetString(details));
	for (i = 0; i < n; i++) {
		StringCchCopy(names[i], ARRLEN(names[i]), GetString(ids[i]));
		buttons[i].nButtonID = ids[i];
		buttons[i].pszButtonText = names[i];
	}
	ZeroMemory(&tdc, sizeof(tdc));
	tdc.cbSize = sizeof(tdc);
	tdc.hwndParent = hwnd;
	tdc.dwFlags = TDF_ALLOW_DIALOG_CANCELLATION | TDF_POSITION_RELATIVE_TO_WINDOW;
	tdc.dwCommonButtons = flags;
	tdc.pszWindowTitle = GetString(STR_METAPAD);
	tdc.pszMainIcon = TD_WARNING_ICON;
	tdc.pszMainInstruction = title;
	tdc.pszContent = text;
	tdc.cButtons = n;
	tdc.pButtons = buttons;
	tdc.nDefaultButton = ids[0];
	if (FAILED(TaskDialogIndirect(&tdc, &button, NULL, NULL)))
		button = IDCANCEL;
	return button;
}
