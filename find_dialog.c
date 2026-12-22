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
 * @file find_dialog.c
 * @brief The Find and Replace dialogs' window procedure.
 */

#include "pch.h"


LRESULT APIENTRY FindProc(HWND hwndFind, UINT uMsg, WPARAM wParam, LPARAM lParam) {
	HMENU hmenu, hsub;
	BOOL bOkEna = TRUE;
	RECT rc;
	LPTSTR sz, szNew;
	LPTSTR szTmp = gTmpBuf;
	DWORD i=0, j=0, nPos;
	//printf("%X %X %X\n", uMsg, wParam, lParam);
	switch (uMsg) {
	case WM_INITDIALOG:
		switch(frDlgId) {
			case ID_FIND: LocalizeDialog(IDD_FIND, hwndFind); break;
			case ID_REPLACE: LocalizeDialog(IDD_REPLACE, hwndFind); break;
			case ID_INSERT_TEXT:
			case ID_PASTE_MUL: LocalizeDialog(IDD_INSERT, hwndFind); break;
		}
		break;
	case WM_SHOWWINDOW:
		return TRUE;
	}
	if (!hdlgFind) return FALSE;
	if (uMsg == WM_COMMAND) {
		ScheduleHighlights();	//its text, or Match Case or Whole Word, may have changed (highlight.c)
		if ((LOWORD(wParam) == IDC_DROP_FIND && (HIWORD(wParam) == CBN_EDITCHANGE || HIWORD(wParam) == CBN_SELCHANGE))
				|| ((LOWORD(wParam) == 0x410 || LOWORD(wParam) == 0x411) && HIWORD(wParam) == BN_CLICKED))
			FindAsYouType();	//chx1 and chx2: Whole Word and Match Case
	}
	switch (uMsg) {
	case WM_COMMAND:
		switch(LOWORD(wParam)){
		case IDC_FIND_TO_REPLACE:	//Find becomes Replace, with its text, where it is (metapad.c)
			if (HIWORD(wParam) == BN_CLICKED)
				PostMessage(hwnd, WM_COMMAND, MAKEWPARAM(ID_REPLACE, 0), 0);
			break;
		case IDC_ESCAPE:
		case IDC_ESCAPE2:
			if (HIWORD(wParam) != BN_CLICKED) break;
			hmenu = LocalizeMenu(IDR_ESCAPE_SEQUENCES);
			hsub = GetSubMenu(hmenu, 0);
			SendMessage(hwnd, WM_INITMENUPOPUP, (WPARAM)hsub, MAKELPARAM(1, FALSE));
			switch(LOWORD(wParam)){
				case IDC_ESCAPE:
					GetWindowRect(GetDlgItem(hwndFind, IDC_ESCAPE), &rc);
					SendDlgItemMessage(hwndFind, (frDlgId == ID_FIND || frDlgId == ID_REPLACE? IDC_DROP_FIND : IDC_DROP_INSERT), WM_GETTEXT, (WPARAM)MAXFIND, (LPARAM)szTmp);
					break;
				case IDC_ESCAPE2:
					GetWindowRect(GetDlgItem(hwndFind, IDC_ESCAPE2), &rc);
					SendDlgItemMessage(hwndFind, IDC_DROP_REPLACE, WM_GETTEXT, (WPARAM)MAXFIND, (LPARAM)szTmp);
					break;
			}

			if (bEscapeSequences)
				CheckMenuItem(hsub, ID_ESCAPE_ENABLE, MF_BYCOMMAND | MF_CHECKED);
			else {
				EnableMenuItem(hsub, ID_ESCAPE_NEWLINE, MF_BYCOMMAND | MF_GRAYED);
				EnableMenuItem(hsub, ID_ESCAPE_TAB, MF_BYCOMMAND | MF_GRAYED);
				EnableMenuItem(hsub, ID_ESCAPE_BACKSLASH, MF_BYCOMMAND | MF_GRAYED);
				EnableMenuItem(hsub, ID_ESCAPE_ANY, MF_BYCOMMAND | MF_GRAYED);
				EnableMenuItem(hsub, ID_ESCAPE_WILD0, MF_BYCOMMAND | MF_GRAYED);
				EnableMenuItem(hsub, ID_ESCAPE_WILD1, MF_BYCOMMAND | MF_GRAYED);
				EnableMenuItem(hsub, ID_ESCAPE_REP0, MF_BYCOMMAND | MF_GRAYED);
				EnableMenuItem(hsub, ID_ESCAPE_REP1, MF_BYCOMMAND | MF_GRAYED);
				EnableMenuItem(hsub, ID_ESCAPE_RAND, MF_BYCOMMAND | MF_GRAYED);
				EnableMenuItem(hsub, ID_ESCAPE_HEX, MF_BYCOMMAND | MF_GRAYED);
				EnableMenuItem(hsub, ID_ESCAPE_DEC, MF_BYCOMMAND | MF_GRAYED);
				EnableMenuItem(hsub, ID_ESCAPE_OCT, MF_BYCOMMAND | MF_GRAYED);
				EnableMenuItem(hsub, ID_ESCAPE_BIN, MF_BYCOMMAND | MF_GRAYED);
				EnableMenuItem(hsub, ID_ESCAPE_HEXS, MF_BYCOMMAND | MF_GRAYED);
				EnableMenuItem(hsub, ID_ESCAPE_B64S, MF_BYCOMMAND | MF_GRAYED);
#ifdef UNICODE
				EnableMenuItem(hsub, ID_ESCAPE_HEXU, MF_BYCOMMAND | MF_GRAYED);
				EnableMenuItem(hsub, ID_ESCAPE_B64SU, MF_BYCOMMAND | MF_GRAYED);
				EnableMenuItem(hsub, ID_ESCAPE_HEXSU, MF_BYCOMMAND | MF_GRAYED);
#endif
			}
			switch (TrackPopupMenuEx(hsub, TPM_RETURNCMD | TPM_TOPALIGN | TPM_LEFTALIGN | TPM_RIGHTBUTTON, rc.left, rc.bottom, hwnd, NULL)) {
				case ID_ESCAPE_NEWLINE:		StringCchCat(szTmp, GTMPBUF_LEN, _T("\\n")); break;
				case ID_ESCAPE_TAB:			StringCchCat(szTmp, GTMPBUF_LEN, _T("\\t")); break;
				case ID_ESCAPE_BACKSLASH:	StringCchCat(szTmp, GTMPBUF_LEN, _T("\\\\")); break;
				case ID_ESCAPE_ANY:			StringCchCat(szTmp, GTMPBUF_LEN, _T("\\_")); break;
				case ID_ESCAPE_WILD0:		StringCchCat(szTmp, GTMPBUF_LEN, _T("\\?")); break;
				case ID_ESCAPE_WILD1:		StringCchCat(szTmp, GTMPBUF_LEN, _T("\\*")); break;
				case ID_ESCAPE_REP0:		StringCchCat(szTmp, GTMPBUF_LEN, _T("\\-")); break;
				case ID_ESCAPE_REP1:		StringCchCat(szTmp, GTMPBUF_LEN, _T("\\+")); break;
				case ID_ESCAPE_RAND:		StringCchCat(szTmp, GTMPBUF_LEN, _T("\\$")); break;
				case ID_ESCAPE_HEX: 		StringCchCat(szTmp, GTMPBUF_LEN, _T("\\x")); break;
				case ID_ESCAPE_DEC: 		StringCchCat(szTmp, GTMPBUF_LEN, _T("\\d")); break;
				case ID_ESCAPE_OCT: 		StringCchCat(szTmp, GTMPBUF_LEN, _T("\\")); break;
				case ID_ESCAPE_BIN: 		StringCchCat(szTmp, GTMPBUF_LEN, _T("\\b")); break;
				case ID_ESCAPE_HEXU: 		StringCchCat(szTmp, GTMPBUF_LEN, _T("\\u")); break;
				case ID_ESCAPE_HEXS: 		StringCchCat(szTmp, GTMPBUF_LEN, _T("\\X\\")); j = 1; break;
				case ID_ESCAPE_HEXSU: 		StringCchCat(szTmp, GTMPBUF_LEN, _T("\\U\\")); j = 1; break;
				case ID_ESCAPE_B64S: 		StringCchCat(szTmp, GTMPBUF_LEN, _T("\\S\\")); j = 1; break;
				case ID_ESCAPE_B64SU: 		StringCchCat(szTmp, GTMPBUF_LEN, _T("\\W\\")); j = 1; break;
				case ID_ESCAPE_ENABLE:
					bEscapeSequences = !GetCheckedState(hsub, ID_ESCAPE_ENABLE, TRUE);
					break;
			}

			switch(LOWORD(wParam)){
				case IDC_ESCAPE:
					i = (frDlgId == ID_FIND || frDlgId == ID_REPLACE? IDC_DROP_FIND : IDC_DROP_INSERT); break;
				case IDC_ESCAPE2:
					i = IDC_DROP_REPLACE; break;
			}
			SendDlgItemMessage(hwndFind, i, WM_SETTEXT, (WPARAM)(BOOL)FALSE, (LPARAM)szTmp);
			if (i == IDC_DROP_FIND && (frDlgId == ID_FIND || frDlgId == ID_REPLACE))
				FindAsYouType();
			SetFocus(GetDlgItem(hwndFind, i));
			if (j) {
				j = lstrlen(szTmp);
				SendDlgItemMessage(hwndFind, i, CB_SETEDITSEL, 0, MAKELPARAM(j-1, j-1));
			} else
				SendDlgItemMessage(hwndFind, i, CB_SETEDITSEL, 0, -1);

			DestroyMenu(hmenu);
			break;
		case IDC_NUM:
		case IDC_DROP_INSERT:
			if (HIWORD(wParam) != EN_CHANGE && HIWORD(wParam) != CBN_EDITCHANGE && HIWORD(wParam) != CBN_SELCHANGE && HIWORD(wParam) != CBN_SETFOCUS) break;
			bOkEna &= (0 != SendDlgItemMessage(hdlgFind, IDC_DROP_INSERT, WM_GETTEXTLENGTH, 0, 0) || SendDlgItemMessage(hdlgFind, IDC_DROP_INSERT, CB_GETCURSEL, 0, 0) >= 0);
			bOkEna &= (0 != SendDlgItemMessage(hdlgFind, IDC_NUM, WM_GETTEXTLENGTH, 0, 0));
		case IDC_DROP_FIND:
		case IDC_DROP_REPLACE:
			if (HIWORD(wParam) != EN_CHANGE && HIWORD(wParam) != CBN_EDITCHANGE && HIWORD(wParam) != CBN_SELCHANGE && HIWORD(wParam) != CBN_SETFOCUS) break;
			bOkEna &= (0 != SendDlgItemMessage(hdlgFind, IDC_DROP_FIND, WM_GETTEXTLENGTH, 0, 0) || SendDlgItemMessage(hdlgFind, IDC_DROP_FIND, CB_GETCURSEL, 0, 0) >= 0);
			EnableWindow(GetDlgItem(hdlgFind, IDOK), bOkEna);
			if (frDlgId == ID_FIND)
				EnableWindow(GetDlgItem(hdlgFind, IDC_FIND_COUNT), bOkEna);
			if (frDlgId == ID_REPLACE){
				EnableWindow(GetDlgItem(hdlgFind, 1024), bOkEna);
				EnableWindow(GetDlgItem(hdlgFind, 1025), bOkEna);
				SendDlgItemMessage(hdlgFind, IDC_DROP_FIND, WM_GETTEXT, MAXFIND, (WPARAM)szTmp);
				if (bEscapeSequences) bOkEna &= ParseForEscapeSeqs(szTmp, NULL, NULL);
				i = lstrlen(szTmp);
				SendDlgItemMessage(hdlgFind, IDC_DROP_REPLACE, WM_GETTEXT, MAXFIND, (WPARAM)szTmp);
				if (bEscapeSequences) bOkEna &= ParseForEscapeSeqs(szTmp, NULL, NULL);
				j = lstrlen(szTmp);
				bOkEna &= i > j;
				EnableWindow(GetDlgItem(hdlgFind, 1026), bOkEna);
			}
			break;
		case IDOK:
		case 0x400:
		case 0x401:
		case 0x402:
		case IDC_FIND_COUNT:
			if (HIWORD(wParam) != BN_CLICKED) break;
			switch (frDlgId) {
				case ID_REPLACE:
					SendDlgItemMessage(hdlgFind, IDC_DROP_REPLACE, WM_GETTEXT, MAXFIND, (WPARAM)szTmp);
					nPos = (DWORD)SendDlgItemMessage(hdlgFind, IDC_DROP_REPLACE, CB_FINDSTRINGEXACT, 0, (WPARAM)szTmp);
					if (nPos == CB_ERR) {
						if (SendDlgItemMessage(hdlgFind, IDC_DROP_REPLACE, CB_GETCOUNT, 0, 0) >= NUMFINDS)
							SendDlgItemMessage(hdlgFind, IDC_DROP_REPLACE, CB_DELETESTRING, (LPARAM)NUMFINDS-1, 0);
					} else {
						SendDlgItemMessage(hdlgFind, IDC_DROP_REPLACE, CB_DELETESTRING, (LPARAM)nPos, 0);
					}
					SendDlgItemMessage(hdlgFind, IDC_DROP_REPLACE, CB_INSERTSTRING, 0, (WPARAM)szTmp);
					SendDlgItemMessage(hdlgFind, IDC_DROP_REPLACE, CB_SETCURSEL, (LPARAM)0, 0);
					FREE(pbReplaceTextSpec);	//with escape sequences off, nothing else forgets the last wildcards
					if (bEscapeSequences && !ParseForEscapeSeqs(szTmp, &pbReplaceTextSpec, GetString(IDS_ESCAPE_CTX_REPLACE))) return FALSE;
					SSTRCPY(szReplaceText, szTmp);
				case ID_FIND:
					SendDlgItemMessage(hdlgFind, IDC_DROP_FIND, WM_GETTEXT, MAXFIND, (WPARAM)szTmp);
					nPos = (DWORD)SendDlgItemMessage(hdlgFind, IDC_DROP_FIND, CB_FINDSTRINGEXACT, 0, (WPARAM)szTmp);
					if (nPos == CB_ERR) {
						if (SendDlgItemMessage(hdlgFind, IDC_DROP_FIND, CB_GETCOUNT, 0, 0) >= NUMFINDS)
							SendDlgItemMessage(hdlgFind, IDC_DROP_FIND, CB_DELETESTRING, (LPARAM)NUMFINDS-1, 0);
					} else {
						SendDlgItemMessage(hdlgFind, IDC_DROP_FIND, CB_DELETESTRING, (LPARAM)nPos, 0);
					}
					SendDlgItemMessage(hdlgFind, IDC_DROP_FIND, CB_INSERTSTRING, 0, (WPARAM)szTmp);
					SendDlgItemMessage(hdlgFind, IDC_DROP_FIND, CB_SETCURSEL, (LPARAM)0, 0);
					bWholeWord = (BOOL)SendDlgItemMessage(hdlgFind, 0x410, BM_GETCHECK, 0, 0);
					bMatchCase = (BOOL)SendDlgItemMessage(hdlgFind, 0x411, BM_GETCHECK, 0, 0);
					bDown = (frDlgId != ID_FIND || SendDlgItemMessage(hdlgFind, 0x421, BM_GETCHECK, 0, 0));
					FREE(pbFindTextSpec);
					if (bEscapeSequences && !ParseForEscapeSeqs(szTmp, &pbFindTextSpec, GetString(IDS_ESCAPE_CTX_FIND))) return FALSE;
					SSTRCPY(szFindText, szTmp);
					break;
				case ID_INSERT_TEXT:
				case ID_PASTE_MUL:
					SendDlgItemMessage(hdlgFind, IDC_NUM, WM_GETTEXT, 16, (WPARAM)szTmp);
					j = _ttol(szTmp);
					if (!j) return FALSE;
					SendDlgItemMessage(hdlgFind, IDC_DROP_INSERT, WM_GETTEXT, MAXINSERT, (WPARAM)szTmp);
					if (frDlgId == ID_PASTE_MUL && lstrcmp(szTmp, SCNUL(szInsert)) != 0)
						frDlgId = ID_INSERT_TEXT;
					if (frDlgId == ID_INSERT_TEXT) {
						nPos = (DWORD)SendDlgItemMessage(hdlgFind, IDC_DROP_INSERT, CB_FINDSTRINGEXACT, 0, (WPARAM)szTmp);
						if (nPos == CB_ERR) {
							if (SendDlgItemMessage(hdlgFind, IDC_DROP_INSERT, CB_GETCOUNT, 0, 0) >= NUMINSERTS)
								SendDlgItemMessage(hdlgFind, IDC_DROP_INSERT, CB_DELETESTRING, (LPARAM)NUMINSERTS-1, 0);
						} else {
							SendDlgItemMessage(hdlgFind, IDC_DROP_INSERT, CB_DELETESTRING, (LPARAM)nPos, 0);
						}
						SendDlgItemMessage(hdlgFind, IDC_DROP_INSERT, CB_INSERTSTRING, 0, (WPARAM)szTmp);
						SendDlgItemMessage(hdlgFind, IDC_DROP_INSERT, CB_SETCURSEL, (LPARAM)0, 0);
					}
					if (bEscapeSequences && !ParseForEscapeSeqs(szTmp, NULL, GetString(IDS_ESCAPE_CTX_INSERT))) return FALSE;
					if (!(i = lstrlen(szTmp)))
						return FALSE;
					SSTRCPY(szInsert, szTmp);
					if (options.bWarningPrompts && (LONGLONG)i * j > LARGEPASTEWARN) {
						StringCchPrintf(szTmp, GTMPBUF_LEN, GetString(IDS_LARGE_PASTE_WARNING), FormatNumber((LONGLONG)i * j, options.bDigitGrp, 0));
						nPos = MessageBox(hdlgFind, szTmp, GetString(STR_METAPAD), MB_ICONQUESTION|MB_OKCANCEL);
						if (nPos == IDCANCEL)
							return FALSE;
					}
					
					//GetLineFmt(szInsert, l1, 0, &i, &j, &k, &nPos, NULL);
					//ImportLineFmt(&szInsert, &l1, (nFormat >> 16) & 0xfff, i, j, k, nPos, &bOkEna);
					szNew = (LPTSTR)HeapAlloc(globalHeap, 0, ((LONGLONG)i * j + 1) * sizeof(TCHAR));
					if (!szNew) {
						ReportLastError();
						return FALSE;
					}
					for (sz = szNew, i = lstrlen(szInsert); j; j--, sz += i)
						StringCchCopy(sz, (size_t)j * i + 1, szInsert);	//j copies left, in i * j + 1
					*sz = _T('\0');
					SendMessage(client, EM_REPLACESEL, (WPARAM)TRUE, (LPARAM)szNew);
					bCloseAfterInsert = (BST_CHECKED == SendDlgItemMessage(hdlgFind, IDC_CLOSE_AFTER_INSERT, BM_GETCHECK, 0, 0));
					if (bCloseAfterInsert) PostMessage(hdlgFind, WM_CLOSE, 0, 0);
					FREE(szNew);
					QueueUpdateStatus();
				default:
					return FALSE;
			}

			i = 0;
			switch (LOWORD(wParam)){
				case 0x400:
					if (!ReplaceAll(NULL, 1, 0, &szFindText, &szReplaceText, &pbFindTextSpec, &pbReplaceTextSpec, NULL, TRUE, bMatchCase, bWholeWord, 1, 0, FALSE, NULL, NULL)) {
						if (!SearchFile(szFindText, bMatchCase, TRUE, bWholeWord, pbFindTextSpec)) break;
						if (!ReplaceAll(NULL, 1, 0, &szFindText, &szReplaceText, &pbFindTextSpec, &pbReplaceTextSpec, NULL, TRUE, bMatchCase, bWholeWord, 1, 0, FALSE, NULL, NULL)) break;
					}				
				case IDOK:
					i = SearchFile(szFindText, bMatchCase, bDown || frDlgId != ID_FIND, bWholeWord, pbFindTextSpec);
					if (frDlgId == ID_FIND) {
						bCloseAfterFind = (BST_CHECKED == SendDlgItemMessage(hdlgFind, IDC_CLOSE_AFTER_FIND, BM_GETCHECK, 0, 0));
						if (bCloseAfterFind) PostMessage(hdlgFind, WM_CLOSE, 0, 0);
					}
					break;
				case IDC_FIND_COUNT: {
					HCURSOR hCur = SetCursor(LoadCursor(NULL, IDC_WAIT));
					LPCTSTR text = GetShadowBuffer(&j);

					nPos = text ? CountMatches(text, j, szFindText, pbFindTextSpec, bMatchCase, bWholeWord) : 0;
					SetCursor(hCur);
					if (nPos) {
						StringCchPrintf(szTmp, GTMPBUF_LEN, GetString(IDS_MATCHES_FOUND), FormatNumber(nPos, options.bDigitGrp, 0));
						MessageBox(hdlgFind, szTmp, GetString(STR_METAPAD), MB_OK | MB_ICONINFORMATION);
					} else
						MessageBox(hdlgFind, GetString(IDS_ERROR_SEARCH), GetString(STR_METAPAD), MB_OK | MB_ICONINFORMATION);
					break;
				}
				case 0x402:
				case 0x401:
					i = ReplaceAll(hdlgFind, 1, (LOWORD(wParam) == 0x402 ? 1 : 0), &szFindText, &szReplaceText, &pbFindTextSpec, &pbReplaceTextSpec, szTmp, bOkEna = (BST_CHECKED == SendDlgItemMessage(hdlgFind, IDC_RADIO_SELECTION, BM_GETCHECK, 0, 0)), bMatchCase, bWholeWord, 0, 0, FALSE, NULL, NULL);
					QueueUpdateStatus();
					bCloseAfterReplace = (BST_CHECKED == SendDlgItemMessage(hdlgFind, IDC_CLOSE_AFTER_REPLACE, BM_GETCHECK, 0, 0));
					if (bCloseAfterReplace) PostMessage(hdlgFind, WM_CLOSE, 0, 0);
					if (!bOkEna) return FALSE;
					break;
			}
			if (i && !IsSelectionVisible()) SendMessage(hwnd, WM_COMMAND, (WPARAM)ID_SCROLLTO_SELA, 0);
			break;
		case IDCANCEL:
			if (HIWORD(wParam) != BN_CLICKED) break;
			switch (frDlgId){
				case ID_REPLACE:
					for (i = 0; i < NUMFINDS; i++) {
						SendDlgItemMessage(hdlgFind, IDC_DROP_REPLACE, CB_GETLBTEXT, i, (WPARAM)szTmp);
						SSTRCPY(ReplaceArray[i], szTmp);
					}
				case ID_FIND:
					for (i = 0; i < NUMFINDS; i++) {
						SendDlgItemMessage(hdlgFind, IDC_DROP_FIND, CB_GETLBTEXT, i, (WPARAM)szTmp);
						SSTRCPY(FindArray[i], szTmp);
					}
					bWholeWord = (BOOL)SendDlgItemMessage(hdlgFind, 0x410, BM_GETCHECK, 0, 0);
					bMatchCase = (BOOL)SendDlgItemMessage(hdlgFind, 0x411, BM_GETCHECK, 0, 0);
					bDown = (frDlgId != ID_FIND || SendDlgItemMessage(hdlgFind, 0x421, BM_GETCHECK, 0, 0));
					break;
				case ID_INSERT_TEXT:
					for (i = 0; i < NUMINSERTS; i++) {
						SendDlgItemMessage(hdlgFind, IDC_DROP_INSERT, CB_GETLBTEXT, i, (WPARAM)szTmp);
						SSTRCPY(InsertArray[i], szTmp);
					}
					break;
			}
			gfr.Flags = FR_ENABLETEMPLATE | FR_ENABLEHOOK;
			if (wpOrigFindProc) SetWindowLongPtr(hdlgFind, GWLP_WNDPROC, (LONG_PTR)wpOrigFindProc);
			hdlgFind = NULL;
			ClearHighlights();
			frDlgId = -1;
			FREE(szInsert);
			break;
		}
		break;
	case WM_KEYDOWN:
		if ((lParam & 0xffff) > 1) break;
	case WM_SYSCOMMAND:
		switch(wParam) {
			case 'V':
			case 'Z':
			case 'Y':
				if (!(GetKeyState(VK_SHIFT) & 0x8000)) return FALSE;
			case 'F':
			case 'H':
			case 'S':
			case VK_TAB:
				if (!(GetKeyState(VK_CONTROL) & 0x8000)) return FALSE;
		}
		switch(wParam) {
			case 'V': SendMessage(hwnd, WM_COMMAND, (WPARAM)ID_PASTE_MUL, 0); return TRUE;
			case 'F': SendMessage(hwnd, WM_COMMAND, (WPARAM)ID_FIND, 0); return TRUE;
			case 'H': SendMessage(hwnd, WM_COMMAND, (WPARAM)ID_REPLACE, 0); return TRUE;
			case 'S': SendMessage(hwnd, WM_COMMAND, (WPARAM)(GetKeyState(VK_SHIFT) & 0x8000 ? ID_MYFILE_SAVEAS : ID_MYFILE_SAVE), 0); return TRUE;
			case 'Z': SendMessage(hwnd, WM_COMMAND, (WPARAM)ID_MYEDIT_UNDO, 0); return TRUE;
			case 'Y': SendMessage(hwnd, WM_COMMAND, (WPARAM)ID_MYEDIT_REDO, 0); return TRUE;
			case VK_F3: SendMessage(hwnd, WM_COMMAND, (WPARAM)(GetKeyState(VK_SHIFT) & 0x8000 ? ID_FIND_PREV : ID_FIND_NEXT), 0); return TRUE;
			case VK_F12: SendMessage(hdlgFind, WM_COMMAND, MAKEWPARAM(IDC_ESCAPE, BN_CLICKED), 0); return TRUE;
			case VK_F1:
			case VK_TAB: SendMessage(hwnd, WM_ACTIVATE, 0, 0); return TRUE;
		}
		break;
	}
	if (wpOrigFindProc) return CallWindowProc(wpOrigFindProc, hwndFind, uMsg, wParam, lParam);
	return FALSE;
}
