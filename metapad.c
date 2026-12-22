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
 * @file metapad.c
 * @brief The main window's window procedure, startup, and the global variables' definitions.
 */

#include "pch.h"

#include "include/w32crt.h"

//#pragma comment(linker, "/OPT:NOWIN98" )



SLWA SetLWA = NULL;
HANDLE globalHeap = NULL;
HINSTANCE hinstThis = NULL;
UINT_PTR tmrUpdate = 0;
WNDPROC wpOrigFindProc = NULL;
int _fltused = 0x9875; // see CMISCDAT.C for more info on this
TCHAR gTmpBuf[GTMPBUF_LEN];



#ifdef _DEBUG
	size_t __stktop;
	void __stkchk(){
		int x = 0;
		TCHAR m[32];
		StringCchPrintf(m, ARRLEN(m), _T("Stack: %d"), __stktop - (size_t)&x);
		MSGOUT(m);
	}
#endif

///// Implementation /////



/**
 * Cleanup objects.
 */
void CleanUp(void)
{
	KillTimer(hwnd, IDT_UPDATE);
	tmrUpdate = 0;
	if (szShadow) {
		szShadow -= 8;
		FREE(szShadow);
	}
	if (hfontmain) DeleteObject(hfontmain);
	if (hfontfind) DeleteObject(hfontfind);
	FreeChrome();
	UnloadLanguagePlugin();

	FreeRecovery();
	FreeBookmarks();
	FreeGutter();
	FreeLines();
	DestroyWindow(client);
	if (hmodRichEdit) {
		FreeLibrary(hmodRichEdit);
		hmodRichEdit = NULL;
	}
}

void ReportError(UINT err) {
	UINT i;
	LPCTSTR errMsg = GetString(IDS_ERROR_MSG);
	TCHAR msgBuf[MAXSTRING];

	i = FormatMessage(FORMAT_MESSAGE_FROM_SYSTEM, NULL, err, MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT), msgBuf, MAXSTRING-lstrlen(errMsg)-12, NULL);
	StringCchPrintf(&msgBuf[i], ARRLEN(msgBuf) - i, errMsg, err);
	//Owned by the main window, which it keeps disabled until it closes (no owner before the window exists).
	MessageBox(hwnd, msgBuf, GetString(STR_METAPAD), MB_OK | MB_ICONSTOP);
/*
#ifndef	_DEBUG
	PostQuitMessage(0);
#endif
*/
}
void ReportLastError(void) {
	ReportError(GetLastError());
}

LRESULT WINAPI MainWndProc(HWND hwndMain, UINT Msg, WPARAM wParam, LPARAM lParam)
{
	static TEXTRANGE tr;
	static BYTE keys[256];
	static CHARRANGE cr, cr2;
	static PAGESETUPDLG psd;
	static PROPSHEETHEADER psh;
	static const struct {
		WORD idd;
		DLGPROC proc;
	} settingsPages[] = {
		{ IDD_SETTINGS_GENERAL, (DLGPROC)GeneralPageProc },
		{ IDD_SETTINGS_APPEARANCE, (DLGPROC)AppearancePageProc },
		{ IDD_SETTINGS_EDITING, (DLGPROC)EditingPageProc },
		{ IDD_SETTINGS_INSERT, (DLGPROC)InsertPageProc },
		{ IDD_SETTINGS_FIND, (DLGPROC)FindPageProc },
		{ IDD_SETTINGS_FILES, (DLGPROC)FilesPageProc },
		{ IDD_SETTINGS_VIEWERS, (DLGPROC)ViewersPageProc },
	};
	static PROPSHEETPAGE pages[ARRLEN(settingsPages)];
	static TCHAR szPageTitles[ARRLEN(settingsPages)][64];
	static WINDOWPLACEMENT wp, wp2;
	static option_struct tmpOptions;
	static TCHAR gDummyBuf[1], gDummyBuf2[1];
	static BOOL bAskedToSave = FALSE;	//Windows is ending, and there is nothing left to ask about

	ENLINK* pLink;
	POINT pt;
	HBITMAP hb;
	HCURSOR hCur;
	HDROP hDrop;
	HGLOBAL hMem, hMem2;
	HKEY key;
	HMENU hMenu;
	LPTOOLTIPTEXT lpttt;
	LPCTSTR szOld;
	LPTSTR sz = NULL, szNew = NULL;
	LPTSTR szTmp = gTmpBuf;
	BOOL b = FALSE, abort, uni;
	BYTE base;
	DWORD l, sl, len;
	LONG i, j, k, nPos, ena, enc;

	switch(Msg) {
//	case WM_ERASEBKGND:
//		return (LRESULT)1;
	case WM_ERASEBKGND:
		if (IsDarkTheme()) {	//behind the toolbar, which is transparent
			RECT rc;

			GetClientRect(hwndMain, &rc);
			FillThemeColor((HDC)wParam, &rc, TC_CHROME);
			return (LRESULT)1;
		}
		return DefWindowProc(hwndMain, Msg, wParam, lParam);
	case WM_DESTROY:
		ClearHighlights();
		SaveBookmarks();
		if (options.bSaveWindowPlacement && !options.bStickyWindow)
			SaveWindowPlacement(hwndMain);
		SaveMenusAndData();
		CleanUp();
		PostQuitMessage(0);
		break;
	case WM_ACTIVATEAPP:	//also when the person comes back to the Find dialog
		if (wParam)
			CheckWatchedFile();
		return DefWindowProc(hwndMain, Msg, wParam, lParam);
	case WM_FILE_CHECKED:
		WatchedFileChecked();
		break;
	case WM_ACTIVATE:
		if (bLoading) break;
		UpdateStatus(FALSE);
		if (status && bShowStatus)
			InvalidateRect(status, NULL, TRUE);
		SetFocus(client);
		break;
	case WM_DROPFILES:
		hDrop = (HDROP) wParam;
		if (!SaveIfDirty())
			break;
		DragQueryFile(hDrop, 0, szTmp, MAXFN);
		DragFinish(hDrop);
		LoadFile(szTmp, FALSE, TRUE, FALSE, 0, NULL);
		break;
	case WM_DPICHANGED:
		// Moved to a monitor with another DPI, or its scale changed: take the size Windows suggests
		// for the new DPI, then rebuild the toolbar, status bar and editor zoom for it.
		{
			const RECT* prcNew = (const RECT*)lParam;
			SetWindowPos(hwndMain, NULL, prcNew->left, prcNew->top, prcNew->right - prcNew->left, prcNew->bottom - prcNew->top, SWP_NOZORDER | SWP_NOACTIVATE);
		}
		SetMainWindowIcon();	//the title bar and Alt+Tab icons, at their sizes for the new DPI
		if (client) RefreshChrome();
		return 0;
	case WM_SETTINGCHANGE:
		if (wParam == SPI_SETNONCLIENTMETRICS && client)	//the status bar font may have changed (Settings > Accessibility > Text size)
			RefreshChrome();
		if (client && (wParam == SPI_SETHIGHCONTRAST || (lParam && lstrcmpi((LPCTSTR)lParam, _T("ImmersiveColorSet")) == 0)) && UpdateTheme())
			ApplyTheme();	//Windows switched between light and dark mode, or high contrast
		break;
	case WM_SYSCOLORCHANGE:
		if (status && IsWindow(status))
			SendMessage(status, WM_SYSCOLORCHANGE, wParam, lParam);
		if (client) RefreshChrome();	//the toolbar glyphs are drawn in the text colours
		break;
	case WM_SIZING:
		InvalidateRect(client, NULL, FALSE); // ML: for decreasing window size, update scroll bar
		break;
	case WM_SIZE:
		if (client == NULL) break;
		LayoutEditor();
		if (bWordWrap) {
			SetWindowLongPtr(client, GWL_STYLE, GetWindowLongPtr(client, GWL_STYLE) & ~WS_HSCROLL);
			SetWindowPos(client, 0, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED);
			QueueUpdateStatus();
		}
		if (bShowStatus) {
			SendMessage(status, WM_SIZE, 0, 0);
			InvalidateRect(status, NULL, TRUE);
		}

		if (bShowToolbar)
			SendMessage(toolbar, WM_SIZE, 0, 0);

		break;
	case WM_CLOSE:
		if (!SaveIfDirty())
			break;
		DestroyWindow(hwndMain);
		break;
	case WM_QUERYENDSESSION:
		RecoveryBeforeShutdown();	//in case Windows ends Metapad X before the changes are saved
		bAskedToSave = FALSE;
		if (!SaveIfDirty())
			return FALSE;
		bAskedToSave = TRUE;
		SaveBookmarks();	//Windows may end Metapad X without closing its window
		return TRUE;
	case WM_ENDSESSION:
		// Windows can end without an answer to SaveIfDirty (Shut down anyway): then the copy stays, to be recovered.
		if (wParam && bAskedToSave)
			FreeRecovery();
		return 0;
	case WM_INITMENUPOPUP:
		if (HIWORD(lParam))		//the window menu
			break;
		hMenu = (HMENU)wParam;

		// The commands are wherever the menus have them, and on the context menu too: nothing happens to
		// a command that hMenu and its submenus don't have.
		EnableMenuItem(hMenu, ID_ZOOM_IN, MF_BYCOMMAND | (GetZoom() < ZOOM_MAX ? MF_ENABLED : MF_GRAYED));
		EnableMenuItem(hMenu, ID_ZOOM_OUT, MF_BYCOMMAND | (GetZoom() > ZOOM_MIN ? MF_ENABLED : MF_GRAYED));
		EnableMenuItem(hMenu, ID_ZOOM_RESET, MF_BYCOMMAND | (GetZoom() != 100 ? MF_ENABLED : MF_GRAYED));

		ena = IsClipboardFormatAvailable(_CF_TEXT) ? MF_ENABLED : MF_GRAYED;
		EnableMenuItem(hMenu, ID_MYEDIT_PASTE, MF_BYCOMMAND | ena);
		EnableMenuItem(hMenu, ID_PASTE_B64, MF_BYCOMMAND | ena);
		EnableMenuItem(hMenu, ID_PASTE_HEX, MF_BYCOMMAND | ena);
		EnableMenuItem(hMenu, ID_PASTE_MUL, MF_BYCOMMAND | ena);
		EnableMenuItem(hMenu, ID_COMMIT_WORDWRAP, MF_BYCOMMAND | (bWordWrap ? MF_ENABLED : MF_GRAYED));
		cr = GetSelection();
		ena = (cr.cpMin != cr.cpMax ? MF_ENABLED : MF_GRAYED);
		EnableMenuItem(hMenu, ID_MYEDIT_CUT, MF_BYCOMMAND | ena);
		EnableMenuItem(hMenu, ID_MYEDIT_COPY, MF_BYCOMMAND | ena);
		EnableMenuItem(hMenu, ID_MYEDIT_DELETE, MF_BYCOMMAND | ena);
		EnableMenuItem(hMenu, ID_COPY_B64, MF_BYCOMMAND | ena);
		EnableMenuItem(hMenu, ID_COPY_HEX, MF_BYCOMMAND | ena);
		EnableMenuItem(hMenu, ID_MYEDIT_UNDO, MF_BYCOMMAND | (SendMessage(client, EM_CANUNDO, 0, 0) ? MF_ENABLED : MF_GRAYED));
		EnableMenuItem(hMenu, ID_MYEDIT_REDO, MF_BYCOMMAND | (SendMessage(client, EM_CANREDO, 0, 0) ? MF_ENABLED : MF_GRAYED));
		ena = HasBookmarks() ? MF_ENABLED : MF_GRAYED;
		EnableMenuItem(hMenu, ID_BOOKMARK_NEXT, MF_BYCOMMAND | ena);
		EnableMenuItem(hMenu, ID_BOOKMARK_PREV, MF_BYCOMMAND | ena);
		EnableMenuItem(hMenu, ID_BOOKMARK_CLEAR, MF_BYCOMMAND | ena);

		ena = SCNUL(szFile)[0] ? MF_ENABLED : MF_GRAYED;
		EnableMenuItem(hMenu, ID_RELOAD_CURRENT, MF_BYCOMMAND | ena);
		EnableMenuItem(hMenu, ID_TAIL, MF_BYCOMMAND | ena);
		CheckMenuItem(hMenu, ID_TAIL, MF_BYCOMMAND | (IsTailing() ? MF_CHECKED : MF_UNCHECKED));
		EnableMenuItem(hMenu, ID_FILE_LOCATION, MF_BYCOMMAND | ena);
		EnableMenuItem(hMenu, ID_FILE_COPYPATH, MF_BYCOMMAND | ena);
		EnableMenuItem(hMenu, ID_READONLY, MF_BYCOMMAND | ena);
		EnableMenuItem(hMenu, ID_FAV_ADD, MF_BYCOMMAND | ena);
		EnableMenuItem(hMenu, ID_FAV_EDIT, MF_BYCOMMAND | (bHasFaves ? MF_ENABLED : MF_GRAYED));
		TailGrayCommands(hMenu);
		break;
	case WM_NOTIFY:
		switch (((LPNMHDR)lParam)->code) {
			case TTN_NEEDTEXT:
				lpttt = (LPTOOLTIPTEXT)lParam;
				switch (lpttt->hdr.idFrom) {
					/*
					case ID_NEW_INSTANCE: lpttt->lpszText = GetString(IDS_NEW_INSTANCE); break;
					*/
					case ID_MYFILE_NEW: lpttt->lpszText = (LPTSTR)GetString(IDS_TB_NEWFILE); break;
					case ID_MYFILE_OPEN: lpttt->lpszText = (LPTSTR)GetString(IDS_TB_OPENFILE); break;
					case ID_MYFILE_SAVE: lpttt->lpszText = (LPTSTR)GetString(IDS_TB_SAVEFILE); break;
					case ID_PRINT: lpttt->lpszText = (LPTSTR)GetString(IDS_TB_PRINT); break;
					case ID_FIND: lpttt->lpszText = (LPTSTR)GetString(IDS_TB_FIND); break;
					case ID_REPLACE: lpttt->lpszText = (LPTSTR)GetString(IDS_TB_REPLACE); break;
					case ID_MYEDIT_CUT: lpttt->lpszText = (LPTSTR)GetString(IDS_TB_CUT); break;
					case ID_MYEDIT_COPY: lpttt->lpszText = (LPTSTR)GetString(IDS_TB_COPY); break;
					case ID_MYEDIT_PASTE: lpttt->lpszText = (LPTSTR)GetString(IDS_TB_PASTE); break;
					case ID_MYEDIT_UNDO: lpttt->lpszText = (LPTSTR)GetString(IDS_TB_UNDO); break;
					case ID_MYEDIT_REDO: lpttt->lpszText = (LPTSTR)GetString(IDS_TB_REDO); break;
					case ID_VIEW_OPTIONS: lpttt->lpszText = (LPTSTR)GetString(IDS_TB_SETTINGS); break;
					case ID_RELOAD_CURRENT: lpttt->lpszText = (LPTSTR)GetString(IDS_TB_REFRESH); break;
					case ID_TAIL: lpttt->lpszText = (LPTSTR)GetString(IDS_TB_TAIL); break;
					case ID_EDIT_WORDWRAP: lpttt->lpszText = (LPTSTR)GetString(IDS_TB_WORDWRAP); break;
					case ID_FONT_PRIMARY: lpttt->lpszText = (LPTSTR)GetString(IDS_TB_PRIMARYFONT); break;
					case ID_ALWAYSONTOP: lpttt->lpszText = (LPTSTR)GetString(IDS_TB_ONTOP); break;
					case ID_FILE_LAUNCHVIEWER: lpttt->lpszText = (LPTSTR)GetString(IDS_TB_PRIMARYVIEWER); break;
					case ID_LAUNCH_SECONDARY_VIEWER: lpttt->lpszText = (LPTSTR)GetString(IDS_TB_SECONDARYVIEWER); break;
					case ID_ZOOM_IN: lpttt->lpszText = (LPTSTR)GetString(IDS_TB_ZOOMIN); break;
					case ID_ZOOM_OUT: lpttt->lpszText = (LPTSTR)GetString(IDS_TB_ZOOMOUT); break;
					case ID_ZOOM_RESET: lpttt->lpszText = (LPTSTR)GetString(IDS_TB_ZOOMRESET); break;
				}
				break;
			case NM_CUSTOMDRAW:
				if (((LPNMHDR)lParam)->hwndFrom == toolbar)
					return ThemeToolbarCustomDraw(lParam);
				break;
			case EN_LINK:
				pLink = (ENLINK *) lParam;
				if (pLink->msg != WM_SETCURSOR && pLink->msg != WM_LBUTTONUP && pLink->msg != WM_LBUTTONDBLCLK) break;
				if (!GetCursorPos(&pt) || !ScreenToClient(client, &pt)) break;
				i = pt.y;
				k = (LONG)SendMessage(client, EM_CHARFROMPOS, 0, (LPARAM)&pt);
				//printf("%d,%d  %08X %d ----- ",pt.x,pt.y,k,k);
				SendMessage(client, EM_POSFROMCHAR, (WPARAM)&pt, k);
				abort = (k >= (LONG)GetTextChars(NULL) || i-ScaleForEditorZoom(fontHt < 0 ? ScaleForDpi(15, GetDpiForSystem()) : fontHt)-2 > pt.y);
				//printf("%d, %d,  %08X %d   -> %d,%d\n",i, fontHt, abort,(LONG)GetTextChars(NULL),pt.x,pt.y);
				switch (pLink->msg) {
					case WM_SETCURSOR:
						if (abort || options.bLinkDoubleClick)
							hCur = LoadCursor(NULL, IDC_ARROW);
						else
							hCur = LoadCursor(hinstThis, MAKEINTRESOURCE(IDC_MYHAND));
						SetCursor(hCur);
						return (LRESULT)1;
/*
					case WM_RBUTTONDOWN:
						bLinkMenu = TRUE;
						break;
					case WM_RBUTTONUP:
						bLinkMenu = FALSE;
						break;
*/
					case WM_LBUTTONUP:
						if (options.bLinkDoubleClick) break;
					case WM_LBUTTONDBLCLK:
						if (abort) break;
						tr.chrg.cpMin = pLink->chrg.cpMin;
						tr.chrg.cpMax = pLink->chrg.cpMax;
						tr.lpstrText = (LPTSTR) HeapAlloc(globalHeap, HEAP_ZERO_MEMORY, (pLink->chrg.cpMax - pLink->chrg.cpMin + 1) * sizeof(TCHAR));

						SendMessage(client, EM_GETTEXTRANGE, 0, (LPARAM)&tr);
						ShellExecute(NULL, NULL, tr.lpstrText, NULL, NULL, SW_SHOWNORMAL);
						HeapFree(globalHeap, 0, (HGLOBAL)tr.lpstrText);
						break;
				}
			case EN_SELCHANGE:
				//Selection was changed (RICH)
				if (!bLoading)
					QueueUpdateStatus();
				break;
		}
		break;
	case WM_COMMAND:
		if (TailBlocksCommand(LOWORD(wParam))) {	//tail mode: the document is read-only
			MessageBeep(MB_OK);
			break;
		}
		switch (LOWORD(wParam)) {
			case ID_CLIENT:
				switch (HIWORD(wParam)) {
					case EN_CHANGE:
						*szStatusMessage = 0;
						bDirtyShadow = bDirtyStatus = TRUE;
						LinesTextChanged();
						QueueUpdateStatus();
						BookmarksTextChanged();
						RecoveryTextChanged();
						HighlightsTextChanged();
						break;
					case EN_STOPNOUNDO:
						ERROROUT(GetString(IDS_CANT_UNDO_WARNING));
						break;
					case EN_ERRSPACE:
					case EN_MAXTEXT:
						StringCchPrintf(szTmp, GTMPBUF_LEN, GetString(IDS_MEMORY_LIMIT), FormatNumber(GetTextChars(NULL), options.bDigitGrp, 0));
						ERROROUT(szTmp);
				}
				break;
			case ID_SAVE_AND_QUIT:
				if (!SaveCurrentFile())
					break;
				options.bQuickExit = TRUE;
			case ID_MYFILE_QUICK_EXIT:
				if (!options.bQuickExit || bLoading)
					break;
			case ID_MYFILE_EXIT:
				SendMessage(hwndMain, WM_CLOSE, 0, 0L);
				break;
			case ID_FIND_NEXT:
				if (SCNUL(szFindText)[0]) {
					SearchFile(szFindText, bMatchCase, TRUE, bWholeWord, pbFindTextSpec);
					SendMessage(client, EM_SCROLLCARET, 0, 0);
				}
				else {
					bDown = TRUE;
					SendMessage(hwndMain, WM_COMMAND, MAKEWPARAM(ID_FIND, 0), 0);
				}
				break;
			case ID_FIND_PREV_WORD:
			case ID_FIND_NEXT_WORD:
				if (SelectWord(&szFindText, TRUE, TRUE))
					FREE(pbFindTextSpec);	//the word is plain text: the last Find's wildcards aren't its
				if (SCNUL(szFindText)[0]) {
					SearchFile(szFindText, bMatchCase, (LOWORD(wParam) == ID_FIND_NEXT_WORD ? TRUE : FALSE), bWholeWord, pbFindTextSpec);
					SendMessage(client, EM_SCROLLCARET, 0, 0);
					if (!pbFindTextSpec)
						HighlightWord();
				}
				break;
			case ID_FIND_PREV:
				if (SCNUL(szFindText)[0]) {
					SearchFile(szFindText, bMatchCase, FALSE, bWholeWord, pbFindTextSpec);
					SendMessage(client, EM_SCROLLCARET, 0, 0);
				}
				else {
					bDown = FALSE;
					SendMessage(hwndMain, WM_COMMAND, MAKEWPARAM(ID_FIND, 0), 0);
				}
				break;
			case ID_FIND:
			case ID_REPLACE:
			case ID_INSERT_TEXT:
			case ID_PASTE_MUL:
				l = 0;
				abort = FALSE;
				*szTmp = 0;
				ZeroMemory(&wp, sizeof(WINDOWPLACEMENT));
				if (hdlgFind) {
					l = 1;
					if (frDlgId == LOWORD(wParam) && frDlgId != ID_PASTE_MUL) {
						SetFocus(hdlgFind);
						break;
					} else {
						switch (frDlgId){
							case ID_FIND:
							case ID_REPLACE:
								SendDlgItemMessage(hdlgFind, IDC_DROP_FIND, WM_GETTEXT, MAXFIND, (LPARAM)szTmp);
								break;
							case ID_INSERT_TEXT:
								SendDlgItemMessage(hdlgFind, IDC_DROP_INSERT, WM_GETTEXT, MAXINSERT, (LPARAM)szTmp);
								break;
						}
						SSTRCPY(szFindText, szTmp);
						wp.length = sizeof(WINDOWPLACEMENT);
						GetWindowPlacement(hdlgFind, &wp);
						SendMessage(hdlgFind, WM_CLOSE, 0, 0);
						SSTRCPY(szInsert, szFindText);
					}
				}

				wpOrigFindProc = NULL;
				frDlgId = LOWORD(wParam);
				ZeroMemory(&gfr, sizeof(FINDREPLACE));
				gfr.lStructSize = sizeof(FINDREPLACE);
				gfr.hwndOwner = hwndMain;
				gfr.lpstrFindWhat = gDummyBuf;
				gfr.wFindWhatLen = sizeof(TCHAR);
				gfr.lpstrReplaceWith = gDummyBuf2;
				gfr.wReplaceWithLen = sizeof(TCHAR);
				gfr.hInstance = hinstThis;
				gfr.Flags = FR_ENABLETEMPLATE | FR_ENABLEHOOK;
				gfr.lpfnHook = (LPFRHOOKPROC)FindProc;
				hb = CreateMappedBitmap(hinstThis, IDB_DROP_ARROW, 0, NULL, 0);
				switch (LOWORD(wParam)) {
					case ID_REPLACE:
						SSTRCPY(szReplaceText, ReplaceArray[0]);
					case ID_FIND:
						if (!l && SelectWord(&szFindText, TRUE, options.bFindAutoSelect))
							FREE(pbFindTextSpec);	//plain text, without the last Find's wildcards
						if (!SCNUL(szFindText)[0]) SSTRCPY(szFindText, FindArray[0]);
						if (bWholeWord) gfr.Flags |= FR_WHOLEWORD;
						if (bDown) gfr.Flags |= FR_DOWN;
						if (bMatchCase) gfr.Flags |= FR_MATCHCASE;
						cr = GetSelection();
						break;
					case ID_PASTE_MUL:
						SendMessage(hwnd, WM_COMMAND, ID_INT_GETCLIPBOARD, 0);
						SSTRCPY(szInsert, szTmp);
					case ID_INSERT_TEXT:
						if (!szInsert){
							if (!l) SelectWord(&szInsert, TRUE, options.bFindAutoSelect);
							if (!SCNUL(szInsert)[0]) SSTRCPY(szInsert, InsertArray[0]);
						}
						break;
				}
				if (abort) break;

				switch (LOWORD(wParam)) {
					case ID_INSERT_TEXT:
					case ID_PASTE_MUL:
						gfr.lpTemplateName = MAKEINTRESOURCE(IDD_INSERT);
						hdlgFind = FindText(&gfr);
						SendDlgItemMessage(hdlgFind, IDC_DROP_INSERT, CB_LIMITTEXT, (WPARAM)MAXINSERT, 0);
						SendDlgItemMessage(hdlgFind, IDC_NUM, EM_LIMITTEXT, (WPARAM)9, 0);
						SendDlgItemMessage(hdlgFind, IDC_CLOSE_AFTER_INSERT, BM_SETCHECK, (WPARAM) bCloseAfterInsert, 0);
						for (i = 0; i < NUMINSERTS; ++i)
							if (SCNUL(InsertArray[i])[0])
								SendDlgItemMessage(hdlgFind, IDC_DROP_INSERT, CB_ADDSTRING, 0, (LPARAM)InsertArray[i]);
						if (options.bCurrentFindFont) SendDlgItemMessage(hdlgFind, IDC_DROP_INSERT, WM_SETFONT, (WPARAM)hfontfind, 0);
						if (SCNUL(szInsert)[0]) {
							SendDlgItemMessage(hdlgFind, IDC_DROP_INSERT, WM_SETTEXT, 0, (LPARAM)szInsert);
							SendDlgItemMessage(hdlgFind, IDC_DROP_INSERT, CB_SETEDITSEL, 0, MAKELPARAM(0, -1));
						}
						SendDlgItemMessage(hdlgFind, IDC_NUM, WM_SETTEXT, 0, (LPARAM)_T("1"));
						break;
					case ID_REPLACE:
						gfr.lpTemplateName = MAKEINTRESOURCE(IDD_REPLACE);
						hdlgFind = ReplaceText(&gfr);
						if (SetWindowTheme) SetWindowTheme(GetDlgItem(hdlgFind, IDC_ESCAPE2),_T(""),_T(""));
						SendDlgItemMessage(hdlgFind, IDC_ESCAPE2, BM_SETIMAGE, IMAGE_BITMAP, (LPARAM)(HANDLE)hb);
						SendDlgItemMessage(hdlgFind, IDC_DROP_REPLACE, CB_LIMITTEXT, (WPARAM)MAXFIND, 0);
						for (i = 0; i < NUMFINDS; ++i)
							if (SCNUL(ReplaceArray[i])[0])
								SendDlgItemMessage(hdlgFind, IDC_DROP_REPLACE, CB_ADDSTRING, 0, (LPARAM)ReplaceArray[i]);
						if (options.bCurrentFindFont) SendDlgItemMessage(hdlgFind, IDC_DROP_REPLACE, WM_SETFONT, (WPARAM)hfontfind, 0);
						if (LineFromChar(cr.cpMin) == LineFromChar(cr.cpMax))
							SendDlgItemMessage(hdlgFind, IDC_RADIO_WHOLE, BM_SETCHECK, (WPARAM)BST_CHECKED, 0);
						else
							SendDlgItemMessage(hdlgFind, IDC_RADIO_SELECTION, BM_SETCHECK, (WPARAM)BST_CHECKED, 0);
						if (SCNUL(szReplaceText)[0]) {
							SendDlgItemMessage(hdlgFind, IDC_DROP_REPLACE, WM_SETTEXT, 0, (LPARAM)szReplaceText);
							SendDlgItemMessage(hdlgFind, IDC_DROP_REPLACE, CB_SETEDITSEL, 0, MAKELPARAM(0, -1));
						}
						SendDlgItemMessage(hdlgFind, IDC_CLOSE_AFTER_REPLACE, BM_SETCHECK, (WPARAM) bCloseAfterReplace, 0);
						break;
					case ID_FIND:
						gfr.lpTemplateName = MAKEINTRESOURCE(IDD_FIND);
						hdlgFind = FindText(&gfr);
						SendDlgItemMessage(hdlgFind, IDC_CLOSE_AFTER_FIND, BM_SETCHECK, (WPARAM) bCloseAfterFind, 0);
						break;
				}
				
				if (SetWindowTheme) SetWindowTheme(GetDlgItem(hdlgFind, IDC_ESCAPE),_T(""),_T(""));
				SendDlgItemMessage(hdlgFind, IDC_ESCAPE, BM_SETIMAGE, IMAGE_BITMAP, (LPARAM)(HANDLE)hb);
				switch (LOWORD(wParam)) {
					case ID_REPLACE:
					case ID_FIND:
						SendDlgItemMessage(hdlgFind, IDC_DROP_FIND, CB_LIMITTEXT, (WPARAM)MAXFIND, 0);
						for (i = 0; i < NUMFINDS; ++i)
							if (SCNUL(FindArray[i])[0])
								SendDlgItemMessage(hdlgFind, IDC_DROP_FIND, CB_ADDSTRING, 0, (WPARAM)FindArray[i]);
						if (options.bCurrentFindFont) SendDlgItemMessage(hdlgFind, IDC_DROP_FIND, WM_SETFONT, (WPARAM)hfontfind, 0);
						if (SCNUL(szFindText)[0]) {
							SendDlgItemMessage(hdlgFind, IDC_DROP_FIND, WM_SETTEXT, 0, (LPARAM)szFindText);
							SendDlgItemMessage(hdlgFind, IDC_DROP_FIND, CB_SETEDITSEL, 0, MAKELPARAM(0, -1));
						}
						break;
				}

				wp2.length = sizeof(WINDOWPLACEMENT);
				GetWindowPlacement(hdlgFind, &wp2);
				if (wp.showCmd){
					i = WIDTH(wp2.rcNormalPosition);
					wp2.rcNormalPosition.left = wp.rcNormalPosition.left;
					wp2.rcNormalPosition.right = i + wp2.rcNormalPosition.left;
					i = HEIGHT(wp2.rcNormalPosition);
					wp2.rcNormalPosition.top = wp.rcNormalPosition.top;
					wp2.rcNormalPosition.bottom = i + wp2.rcNormalPosition.top;
					SetWindowPlacement(hdlgFind, &wp2);
				} else {
					wp.length = sizeof(WINDOWPLACEMENT);
					GetWindowPlacement(hwnd, &wp);
					i = WIDTH(wp2.rcNormalPosition);
					wp2.rcNormalPosition.right = wp.rcNormalPosition.right - 32;
					wp2.rcNormalPosition.left = wp2.rcNormalPosition.right - i;
					i = HEIGHT(wp2.rcNormalPosition);
					wp2.rcNormalPosition.top = wp.rcNormalPosition.top + 85;
					wp2.rcNormalPosition.bottom = i + wp2.rcNormalPosition.top;
				}
				SetWindowPlacement(hdlgFind, &wp2);
				gfr.Flags = FR_ENABLETEMPLATE;
				wpOrigFindProc = (WNDPROC)SetWindowLongPtr(hdlgFind, GWLP_WNDPROC, (LONG_PTR)FindProc);
				break;
			case ID_MYEDIT_DELETE:
				SendMessage(client, WM_CLEAR, 0, 0);
				QueueUpdateStatus();
				break;
			case ID_MYEDIT_REDO:
				RestoreClientView(0, FALSE, FALSE, TRUE);
				SendMessage(client, EM_REDO, 0, 0);
				RestoreClientView(1, FALSE, FALSE, TRUE);
				RestoreClientView(0, TRUE, FALSE, TRUE);
				if (!IsSelectionVisible())
					RestoreClientView(1, TRUE, FALSE, TRUE);
				QueueUpdateStatus();
				break;
			case ID_MYEDIT_UNDO:
				RestoreClientView(0, FALSE, FALSE, TRUE);
				SendMessage(client, EM_UNDO, 0, 0);
				RestoreClientView(1, FALSE, FALSE, TRUE);
				RestoreClientView(0, TRUE, FALSE, TRUE);
				if (!IsSelectionVisible())
					RestoreClientView(1, TRUE, FALSE, TRUE);
				QueueUpdateStatus();
				break;
			case ID_CLEAR_CLIPBRD:
				if (!OpenClipboardWhenFree(NULL)) {
					ERROROUT(GetString(IDS_CLIPBOARD_OPEN_ERROR));
					break;
				}
				if (!EmptyClipboard())
					ReportLastError();
				CloseClipboard();
				UpdateStatus(TRUE);
				break;
			case ID_MYEDIT_CUT:
			case ID_MYEDIT_COPY:
			case ID_COPY_B64:
			case ID_COPY_HEX:
				l = base = 0;
				enc = (nFormat >> 31 ? FC_ENC_CODEPAGE : (WORD)nFormat);
				switch(LOWORD(wParam)){
					case ID_MYEDIT_CUT:
						SendMessage(client, WM_CUT, 0, 0); break;
					case ID_COPY_B64: if (!base) base = 64;
					case ID_COPY_HEX: if (!base) base = 16;
					default:
						SendMessage(client, WM_COPY, 0, 0); break;
				}
				if (!OpenClipboardWhenFree(NULL)) {
					//This happens if another program has the clipboard open. [https://docs.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-openclipboard]
					ERROROUT(GetString(IDS_CLIPBOARD_OPEN_ERROR));
					break;
				}
				if ( hMem = GetClipboardData(_CF_TEXT) ) {
					if (!(szOld = (LPCTSTR)GlobalLock(hMem)))
						ERROROUT(GetString(IDS_GLOBALLOCK_ERROR));
					else {
						sl = 0;
						sz = (LPTSTR)szOld;
						ExportLineFmtLE(&sz, &sl, (nFormat >> 16) & 0xfff, (DWORD)-1, &b);
						if (base && enc == FC_ENC_BIN) ExportBinary(sz, sl);
						if (base && sl) sl = EncodeText((LPBYTE*)&sz, sl, nFormat, &b, NULL);
						switch (base){
							case 16: if (!l) l = sl * 2;
							case 64: if (!l) l = ((sl + 2) / 3) * 4;
								if (enc == FC_ENC_UTF16 || enc == FC_ENC_UTF16BE)
									ReverseBytes((LPBYTE)sz, sl);
							default: if (!l) l = sl; break;
						}
						if (!(hMem2 = GlobalAlloc(GMEM_MOVEABLE | GMEM_DDESHARE, sizeof(TCHAR) * (l+1))) || !(szNew = (LPTSTR)GlobalLock(hMem2)))
							ERROROUT(GetString(IDS_GLOBALLOCK_ERROR));
						else {
							if (base) EncodeBase(base, (LPBYTE)sz, szNew, sl, NULL);
							else {
								StringCchCopy(szNew, l + 1, sz);
								if (enc == FC_ENC_BIN) ExportBinary(szNew, sl);
							}
#ifdef UNICODE
							sl = EncodeText((LPBYTE*)&sz, sl, FC_ENC_ANSI, &b, NULL);
#endif
							SetLastError(NO_ERROR);
							if ((!GlobalUnlock(hMem) && (l = GetLastError())) || (!GlobalUnlock(hMem2) && (l = GetLastError()))) {
								ERROROUT(GetString(IDS_CLIPBOARD_UNLOCK_ERROR));
								ReportError(l);
							}
							if (!EmptyClipboard() || !SetClipboardData(_CF_TEXT, hMem2))
								ReportLastError();
#ifdef UNICODE
							if ((hMem2 = GlobalAlloc(GMEM_MOVEABLE | GMEM_DDESHARE, sl+1)) && (szNew = (LPTSTR)GlobalLock(hMem2))) {
								memcpy_s(szNew, sl+1, sz, sl+1);
								SetLastError(NO_ERROR);
								if ((!GlobalUnlock(hMem2) && (l = GetLastError()))) {
									ERROROUT(GetString(IDS_CLIPBOARD_UNLOCK_ERROR));
									ReportError(l);
								}
								SetClipboardData(CF_TEXT, hMem2);
							}
#endif
						}
						if (b) FREE(sz);
					}
				}
				CloseClipboard();
				QueueUpdateStatus();
				break;
			case ID_MYEDIT_PASTE: 
			case ID_PASTE_B64:
			case ID_PASTE_HEX:
			case ID_INT_GETCLIPBOARD:
				base = 0;
				enc = ((sl = nFormat) >> 31 ? FC_ENC_CODEPAGE : (WORD)nFormat);
				if (!OpenClipboardWhenFree(NULL)) {
					ERROROUT(GetString(IDS_CLIPBOARD_OPEN_ERROR));
					break;
				}
				if ( hMem = GetClipboardData(_CF_TEXT) ) {
					if (!(sz = (LPTSTR)(szOld = (LPCTSTR)GlobalLock(hMem)))) {
						ERROROUT(GetString(IDS_GLOBALLOCK_ERROR));
					} else {
						uni = (enc == FC_ENC_UTF16 || enc == FC_ENC_UTF16BE);
						l = lstrlen(szOld);
						switch(LOWORD(wParam)){
							case ID_PASTE_B64: if (!base) { base = 64; szNew = uni ? _T("\\W") : _T("\\S"); }
							case ID_PASTE_HEX: if (!base) { base = 16; szNew = uni ? _T("\\U") : _T("\\X"); }
								sz = (LPTSTR)HeapAlloc(globalHeap, 0, (l+3) * sizeof(TCHAR));
								StringCchCopy(sz, l + 3, szNew);
								StringCchCat(sz, l + 3, szOld);
								if (!ParseForEscapeSeqs(sz, NULL, GetString(IDS_ESCAPE_CTX_CLIPBRD))) { FREE(sz); }
								else {
									b = TRUE;
									ExportBinary(sz, l=lstrlen(sz));
									if (!uni) l = EncodeText((LPBYTE*)&sz, l, FC_ENC_ANSI, &b, NULL);
								}
								break;
						}
						if (sz) {
							if (base && l && !uni) l = DecodeText((LPBYTE*)&sz, l, &sl, &b);
							GetLineFmt(sz, l, 0, &i, &j, &k, &nPos, &uni);
							if (uni) ImportBinary(sz, l);
							ImportLineFmt(&sz, &l, (nFormat >> 16) & 0xfff, i, j, k, nPos, &b);
							if (LOWORD(wParam) == ID_INT_GETCLIPBOARD)
								StringCchCopy(szTmp, MAXINSERT, sz);
							else
								SendMessage(client, EM_REPLACESEL, (WPARAM)TRUE, (LPARAM)sz);
						}
						GlobalUnlock(hMem);
						if (b) FREE(sz);
					}
				}
				CloseClipboard();
				QueueUpdateStatus();
				break;
			case ID_HOME:
				cr = GetSelection();
				szOld = GetShadowRow(-1, -1, &len, &cr2);	//Home goes to the start of the row, as in Notepad
				for (l = 0; l < len; l++) {
					if (szOld[l] != _T('\t') && szOld[l] != _T(' '))
						break;
				}
				if (!options.bSmartHome || (LONG)l == cr.cpMin - cr2.cpMin) {
					SendMessage(client, WM_KEYDOWN, (WPARAM)VK_HOME, 0);
					SendMessage(client, WM_KEYUP, (WPARAM)VK_HOME, 0);
					break;
				}
				cr2.cpMax = (cr2.cpMin += l);
				SetSelection(cr2);
				SendMessage(client, EM_SCROLLCARET, 0, 0);
				break;
			case ID_MYEDIT_SELECTALL:
				cr.cpMin = 0;
				cr.cpMax = -1;
				SetSelection(cr);
				UpdateStatus(FALSE);
				break;
			case ID_SCROLLTO_SELA:
				cr = cr2 = GetSelection();
				cr2.cpMax = cr2.cpMin;
				SetSelection(cr2);
				SendMessage(client, EM_SCROLLCARET, 0, 0);
				SendMessage(client, EM_SCROLL, SB_PAGEDOWN, 0);
				SendMessage(client, EM_SCROLLCARET, 0, 0);
				SendMessage(client, EM_SCROLL, SB_LINEUP, 0);
				SetSelection(cr);
				break;
			case ID_SCROLLTO_SELE:
				SendMessage(client, EM_SCROLLCARET, 0, 0);
				SendMessage(client, EM_SCROLL, SB_PAGEUP, 0);
				SendMessage(client, EM_SCROLLCARET, 0, 0);
				SendMessage(client, EM_SCROLL, SB_LINEDOWN, 0);
				break;
			case ID_SHOWHYPERLINKS:
				if (SendMessage(client, EM_CANUNDO, 0, 0)) {
					if (options.bUndoBufferPrompt && MessageBox(hwnd, GetString(IDS_UNDO_HYPERLINKS_WARNING), GetString(STR_METAPAD), MB_ICONEXCLAMATION | MB_OKCANCEL) == IDCANCEL)
						break;
				}
				hCur = SetCursor(LoadCursor(NULL, IDC_WAIT));
				bHyperlinks = !GetCheckedState(GetMenu(hwndMain), ID_SHOWHYPERLINKS, TRUE);
				SendMessage(client, EM_AUTOURLDETECT, (WPARAM)bHyperlinks, 0);

				SendMessage(client, WM_SETREDRAW, (WPARAM)FALSE, 0);
				SendMessage(client, EM_EXGETSEL, 0, (LPARAM)&cr);
				UpdateWindowText();
				SendMessage(client, EM_EXSETSEL, 0, (LPARAM)&cr);
				SendMessage(client, WM_SETREDRAW, (WPARAM)TRUE, 0);
				SetCursor(hCur);
				break;
			case ID_SMARTSELECT:
				bSmartSelect = !GetCheckedState(GetMenu(hwndMain), ID_SMARTSELECT, TRUE);
				break;
			case ID_ALWAYSONTOP:
				bAlwaysOnTop = !GetCheckedState(GetMenu(hwndMain), ID_ALWAYSONTOP, TRUE);
				SetWindowPos(hwnd, (bAlwaysOnTop ? HWND_TOPMOST : HWND_NOTOPMOST), 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE);
				UpdateStatus(TRUE);
				break;
			case ID_TRANSPARENT:
				if (SetLWA) {
					bTransparent = !GetCheckedState(GetMenu(hwndMain), ID_TRANSPARENT, TRUE);
					if (bTransparent) {
						SetWindowLongPtr(hwnd, GWL_EXSTYLE, GetWindowLongPtr(hwnd, GWL_EXSTYLE) | WS_EX_LAYERED);
						SetLWA(hwnd, 0, (BYTE)((255 * (100 - options.nTransparentPct)) / 100), LWA_ALPHA);
					}
					else {
						SetWindowLongPtr(hwnd, GWL_EXSTYLE, GetWindowLongPtr(hwnd, GWL_EXSTYLE) & ~WS_EX_LAYERED);
						RedrawWindow(hwnd, NULL, NULL, RDW_UPDATENOW | RDW_ALLCHILDREN | RDW_ERASE | RDW_INVALIDATE | RDW_FRAME);
					}
				}
				break;
			case ID_SHOWTOOLBAR:
				if (!IsWindow(toolbar))
					CreateToolbar();

				bShowToolbar = !GetCheckedState(GetMenu(hwndMain), ID_SHOWTOOLBAR, TRUE);
				if (bShowToolbar) {
					UpdateStatus(TRUE);
					ShowWindow(toolbar, SW_SHOW);
				} else
					ShowWindow(toolbar, SW_HIDE);

				SendMessage(toolbar, WM_SIZE, 0, 0);
				LayoutEditor();
				break;
			case ID_SHOWSTATUS:
				if (!IsWindow(status))
					CreateStatusbar();

				bShowStatus = !GetCheckedState(GetMenu(hwndMain), ID_SHOWSTATUS, TRUE);
				if (bShowStatus) {
					UpdateStatus(TRUE);
					ShowWindow(status, SW_SHOW);
				} else
					ShowWindow(status, SW_HIDE);

				LayoutEditor();
				SendMessage(status, WM_SIZE, 0, 0);
				break;
			case ID_SHOWLINENUMBERS:
				bLineNumbers = !GetCheckedState(GetMenu(hwndMain), ID_SHOWLINENUMBERS, TRUE);
				LayoutEditor();
				break;
			case ID_READONLY:
				if (!options.bReadOnlyMenu || !SCNUL(szFile)[0]) break;
				bReadOnly = !GetCheckedState(GetMenu(hwndMain), ID_READONLY, FALSE);
				if (bReadOnly)
					ena = SetFileAttributes(szFile, GetFileAttributes(szFile) | FILE_ATTRIBUTE_READONLY);
				else
					ena = SetFileAttributes(szFile, ((GetFileAttributes(szFile) & ~FILE_ATTRIBUTE_READONLY) == 0 ? FILE_ATTRIBUTE_NORMAL : GetFileAttributes(szFile) & ~FILE_ATTRIBUTE_READONLY));
				if (!ena) {
					if (GetLastError() == ERROR_ACCESS_DENIED)
						ERROROUT(GetString(IDS_CHANGE_READONLY_ERROR));
					else ReportLastError();
					bReadOnly = !bReadOnly;
					break;
				}
				SwitchReadOnly(bReadOnly);
				UpdateCaption();
				break;
			case ID_FONT_PRIMARY:
				bPrimaryFont = !GetCheckedState(GetMenu(hwndMain), ID_FONT_PRIMARY, TRUE);
				if (!SetClientFont(bPrimaryFont)) {
					GetCheckedState(GetMenu(hwndMain), ID_FONT_PRIMARY, TRUE);
					bPrimaryFont = !bPrimaryFont;
				}
				break;
			case ID_VIEW_OPTIONS:
				for (l = 0; l < ARRLEN(settingsPages); l++) {
					ZeroMemory(&pages[l], sizeof(pages[l]));
					pages[l].dwSize = sizeof(PROPSHEETPAGE);
					pages[l].dwFlags = PSP_DEFAULT | PSP_USETITLE;
					pages[l].hInstance = hinstThis;
					pages[l].pszTemplate = MAKEINTRESOURCE(settingsPages[l].idd);
					// A copy: a language plugin's strings share one buffer.
					StringCchCopy(szPageTitles[l], ARRLEN(szPageTitles[l]), GetString(settingsPages[l].idd));
					pages[l].pszTitle = szPageTitles[l];
					pages[l].pfnDlgProc = settingsPages[l].proc;
				}

				ZeroMemory(&psh, sizeof(psh));
				psh.dwSize = sizeof(PROPSHEETHEADER);
				psh.dwFlags = PSH_USECALLBACK | PSH_NOAPPLYNOW | PSH_PROPSHEETPAGE;
				psh.hwndParent = hwndMain;
				psh.nPages = ARRLEN(settingsPages);
				psh.pszCaption = GetString(IDS_SETTINGS_TITLE);
				psh.ppsp = (LPCPROPSHEETPAGE) pages;
				psh.pfnCallback = SheetInitProc;
				tmpOptions = options;
				LoadOptions();
				i = (LONG)PropertySheet(&psh);
#ifdef UNICODE
				if (i < 0 && GetLastError() == ERROR_CALL_NOT_IMPLEMENTED) {	//Win95 compat
					EncodeText((LPBYTE*)&psh.pszCaption, -1, FC_ENC_ANSI, NULL, NULL);
					for (l = 0; l < psh.nPages; l++)
						EncodeText((LPBYTE*)&pages[l].pszTitle, -1, FC_ENC_ANSI, NULL, NULL);
					i = (LONG)PropertySheetA((PROPSHEETHEADERA*)&psh);
				}
#endif
				if (i > 0) {
					SaveOptions();
					if (options.bLaunchClose && options.nLaunchSave == 2)
						MessageBox(hwndMain, GetString(IDS_LAUNCH_WARNING), GetString(STR_METAPAD), MB_ICONEXCLAMATION);
					if (options.bReadOnlyMenu != tmpOptions.bReadOnlyMenu)
						FixReadOnlyMenu();
					if (options.bRecentOnOwn != tmpOptions.bRecentOnOwn) {
						FixMRUMenus();
						PopulateMRUList();
					}
					if ((memcmp((LPVOID)(LPVOID)(bPrimaryFont ? &tmpOptions.PrimaryFont : &tmpOptions.SecondaryFont), (LPVOID)(bPrimaryFont ? &options.PrimaryFont : &options.SecondaryFont), sizeof(LOGFONT)) != 0) ||
						(tmpOptions.nTabStops != options.nTabStops) ||
						((bPrimaryFont && tmpOptions.nPrimaryFont != options.nPrimaryFont) || (!bPrimaryFont && tmpOptions.nSecondaryFont != options.nSecondaryFont)) ||
						(tmpOptions.bSystemColours != options.bSystemColours) ||
						(tmpOptions.bSystemColours2 != options.bSystemColours2) ||
						(memcmp((LPVOID)&tmpOptions.BackColour, (LPVOID)&options.BackColour, sizeof(COLORREF)) != 0) ||
						(memcmp((LPVOID)&tmpOptions.FontColour, (LPVOID)&options.FontColour, sizeof(COLORREF)) != 0) ||
						(memcmp((LPVOID)&tmpOptions.BackColour2, (LPVOID)&options.BackColour2, sizeof(COLORREF)) != 0) ||
						(memcmp((LPVOID)&tmpOptions.FontColour2, (LPVOID)&options.FontColour2, sizeof(COLORREF)) != 0))
						if (!SetClientFont(bPrimaryFont)) {
							options.nTabStops = tmpOptions.nTabStops;
							if (bPrimaryFont) {
								options.nPrimaryFont = tmpOptions.nPrimaryFont;
								options.PrimaryFont = tmpOptions.PrimaryFont;
							} else {
								options.nSecondaryFont = tmpOptions.nSecondaryFont;
								options.SecondaryFont = tmpOptions.SecondaryFont;
							}
						}

					if (SCNUL(szFile)[0]) {
						FREE(szCaptionFile);
						UpdateCaption();
					}
					SetEditorMargins();
					if (tmpOptions.nAppTheme != options.nAppTheme && UpdateTheme())
						ApplyTheme();
					if (tmpOptions.bKeepRecovery != options.bKeepRecovery)
						RecoveryOptionChanged();
					if (bTransparent) {
						SetLWA(hwnd, 0, (BYTE)((255 * (100 - options.nTransparentPct)) / 100), LWA_ALPHA);
					}
					if (tmpOptions.bAlwaysShowScrollbars != options.bAlwaysShowScrollbars)
						ERROROUT(GetString(IDS_RESTART_SCROLLBARS));
					if (tmpOptions.bFaves != options.bFaves || lstrcmp(SCNUL(tmpOptions.szLangPlugin), SCNUL(options.szLangPlugin))) {
						FindAndLoadLanguagePlugin();
						CreateMainMenu(hwnd);
						FREE(szCaptionFile);
					}
					PopulateMRUList();
					UpdateStatus(TRUE);
				} else if (i < 0)
					ReportLastError();
				break;
			case ID_HELP_ABOUT:
				DialogBox(hinstThis, MAKEINTRESOURCE(IDD_ABOUT), hwndMain, (DLGPROC)AboutDialogProc);
				break;
			case ID_ABOUT_PLUGIN:
				DialogBox(hinstThis, MAKEINTRESOURCE(IDD_ABOUT_PLUGIN), hwndMain, (DLGPROC)AboutPluginDialogProc);
				break;
			case ID_MYFILE_OPEN:
				//SetCurrentDirectory(SCNUL(szDir));
				if (!SaveIfDirty())
					break;
				LoadOptions();
				b = TRUE;
			case ID_INSERT_FILE:
				BrowseFile(hwndMain, _T("txt"), SCNUL(szDir), SCNUL(szCustomFilter), TRUE, b, !b, NULL);
				break;
			case ID_MYFILE_NEW:
				if (!SaveIfDirty())
					break;
				SaveBookmarks();
				MakeNewFile();
				break;
			case ID_EDIT_SELECTWORD:
				cr = GetSelection();
				cr.cpMin = cr.cpMax;
				SetSelection(cr);
				SelectWord(NULL, bSmartSelect, TRUE);
				break;
			case ID_BOOKMARK_TOGGLE:
				ToggleBookmark();
				break;
			case ID_BOOKMARK_NEXT:
			case ID_BOOKMARK_PREV:
				GoToBookmark(LOWORD(wParam) == ID_BOOKMARK_NEXT);
				break;
			case ID_BOOKMARK_CLEAR:
				ClearBookmarks();
				break;
			case ID_ZOOM_IN:
				ZoomBy(1);
				break;
			case ID_ZOOM_OUT:
				ZoomBy(-1);
				break;
			case ID_ZOOM_RESET:
				SetZoom(100);
				break;
			case ID_GOTOLINE:
				DialogBox(hinstThis, MAKEINTRESOURCE(IDD_GOTO), hwndMain, (DLGPROC)GotoDialogProc);
				break;
			case ID_EDIT_WORDWRAP:
				hCur = SetCursor(LoadCursor(NULL, IDC_WAIT));
				RestoreClientView(0, FALSE, TRUE, TRUE);
				bWordWrap = !GetCheckedState(GetMenu(hwndMain), ID_EDIT_WORDWRAP, TRUE);
				SendMessage(client, EM_SETTARGETDEVICE, (WPARAM)0, (LPARAM)(LONG) !bWordWrap);

				SendMessage(client, WM_HSCROLL, (WPARAM)SB_LEFT, 0);
				SendMessage(client, EM_SCROLLCARET, 0, 0);

				if (bWordWrap)
					SetWindowLongPtr(client, GWL_STYLE, GetWindowLongPtr(client, GWL_STYLE) & ~WS_HSCROLL);
				else if (options.bAlwaysShowScrollbars)
					SetWindowLongPtr(client, GWL_STYLE, GetWindowLongPtr(client, GWL_STYLE) | WS_HSCROLL);

				SetWindowPos(client, 0, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED);
				RestoreClientView(0, TRUE, TRUE, TRUE);
				SetCursor(hCur);
				UpdateStatus(TRUE);
				break;
			case ID_FILE_LAUNCHVIEWER:
				LaunchInViewer(TRUE, FALSE);
				break;
			case ID_LAUNCH_SECONDARY_VIEWER:
				LaunchInViewer(TRUE, TRUE);
				break;
			case ID_MYFILE_SAVE:
				SaveCurrentFile();
				break;
			case ID_MYFILE_SAVEAS:
				SaveCurrentFileAs();
				break;
			/*
			case ID_RUN_HELP:
				{
					TCHAR* pch;
					TCHAR buf[200];

					GetModuleFileName(hinst, buf, MAXFN);

					pch = _tcsrchr(buf, _T('\\'));
					++pch;
					*pch = _T('\0');

					StringCchCat(buf, ARRLEN(buf), _T("metapad.chm"));

					ShellExecute(NULL, NULL, buf, NULL, SCNUL(szDir), SW_SHOWNORMAL);
				}
				break;
			*/
			case ID_INDENT:
			case ID_UNINDENT:
			case ID_STRIPCHAR:
			case ID_STRIP_TRAILING_WS:
			case ID_QUOTE:
				SendMessage(client, EM_EXGETSEL, 0, (LPARAM)&cr);
				i = LineFromChar(cr.cpMin);
				j = LineFromChar(cr.cpMax);
				if (i < j || LOWORD(wParam) != ID_INDENT) {
					szOld = GetShadowBuffer(&l);
					cr = WholeLines(szOld, (LONG)l, cr);
					if (cr.cpMax == cr.cpMin)
						i=j;
					else if(cr.cpMax > cr.cpMin)
						SetSelection(cr);
				}
				sz = _T("\r");
			case ID_UNTABIFY:
			case ID_TABIFY:
				switch (LOWORD(wParam)){
					case ID_QUOTE:
					case ID_INDENT:
					case ID_UNTABIFY:
					case ID_TABIFY:
						StringCchCopy(szTmp, GTMPBUF_LEN, _T("\t \r\n"));
						szTmp[1] = _T('\0');
						if (options.bInsertSpaces || LOWORD(wParam) == ID_UNTABIFY || LOWORD(wParam) == ID_TABIFY) {
#if UNICODE
							wmemset(szTmp+4, _T(' '), options.nTabStops);
#else
							memset(szTmp+4, _T(' '), options.nTabStops);
#endif
							if (i >= j && LOWORD(wParam) == ID_INDENT)
								szTmp[4 + options.nTabStops - (GetColNum(cr.cpMin, i, NULL, NULL, NULL)-1) % options.nTabStops] = _T('\0');
							else
								szTmp[4 + options.nTabStops] = _T('\0');
						}
						else
							StringCchCopy(szTmp+4, GTMPBUF_LEN-4, _T("\t"));
						break;
				}
				switch (LOWORD(wParam)){
					case ID_INDENT:
						if (i >= j) {
							SendMessage(client, EM_REPLACESEL, (WPARAM)TRUE, (LPARAM)(szTmp+4));
							return FALSE;
						}
						break;
					case ID_QUOTE:
						StringCchCopy(szTmp+4, GTMPBUF_LEN-4, SCNUL(options.szQuote));
						break;
				}
				switch (LOWORD(wParam)){
					case ID_INDENT:
					case ID_QUOTE:
						szTmp += 2;
						*(++szTmp) = _T('\r');
						break;
					case ID_UNTABIFY:
					case ID_TABIFY:
						sz = szTmp+4;
						break;
				}
				switch (LOWORD(wParam)){
					case ID_INDENT:
						ReplaceAll(hwnd, 1, 0, &sz, &szTmp, NULL, NULL, NULL, TRUE, TRUE, FALSE, 0, 0, FALSE, sz, NULL);
						break;
					case ID_QUOTE:
						if (!ParseForEscapeSeqs(szTmp, &pbReplaceTextSpec, GetString(IDS_ESCAPE_CTX_QUOTE))) break;
						ReplaceAll(hwnd, 1, 0, &sz, &szTmp, NULL, &pbReplaceTextSpec, NULL, TRUE, TRUE, FALSE, 0, 0, FALSE, sz, NULL);
						break;
				/* TODO: (Un)Tabify impl. is very naive and breaks alignment! */
					case ID_UNTABIFY:
						ReplaceAll(hwnd, 1, 0, &szTmp, &sz, NULL, NULL, NULL, TRUE, TRUE, FALSE, 0, 0, FALSE, NULL, NULL);
						break;
					case ID_TABIFY:
						ReplaceAll(hwnd, 1, 0, &sz, &szTmp, NULL, NULL, NULL, TRUE, TRUE, FALSE, 0, 0, FALSE, NULL, NULL);
						break;
					case ID_UNINDENT:
						if (options.nTabStops < 2) {
							static LPCTSTR usf[] = {_T("\r\t"), _T("\r ")};
							static LPCTSTR usr[] = {_T("\r "), _T("\r")};
							ReplaceAll(hwnd, 2, 0, usf, usr, NULL, NULL, NULL, TRUE, TRUE, FALSE, 0, 0, FALSE, sz, NULL);
						} else {
							static LPCTSTR usf[] = {_T("\r  \t"), _T("\r   "), _T("\r\t")};
							static LPCTSTR usr[] = {_T("\r   \t"), _T("\r "), _T("\r")};
							static LPBYTE usfs[] = {(LPBYTE)"\0\0\4\0", (LPBYTE)"\0\0\4\1", NULL};
							static LPBYTE usrs[] = {(LPBYTE)"\0\0\0\4\0", (LPBYTE)"\0\1", NULL};
							ReplaceAll(hwnd, 3, 0, usf, usr, usfs, usrs, NULL, TRUE, TRUE, FALSE, 0, options.nTabStops+1, TRUE, sz, NULL);
						}
						break;
					case ID_STRIPCHAR: {
						static LPCTSTR usf[] = {_T("\r\r"), _T("\r\r"), _T("\r ")};
						static LPCTSTR usr[] = {_T("\r \r"), _T("\r \r"), _T("\r")};
						static LPBYTE usfs[] = {NULL, NULL, (LPBYTE)"\0\1"};
						ReplaceAll(hwnd, 3, 0, usf, usr, usfs, NULL, NULL, TRUE, TRUE, FALSE, 0, 0, FALSE, sz, NULL);
						}
						break;
					case ID_STRIP_TRAILING_WS: {
						static LPCTSTR usf[] = {_T(" \r"), _T("\t\r")};
						static LPCTSTR usr[] = {_T("\r"), _T("\r")};
						ReplaceAll(hwnd, 2, 2, usf, usr, NULL, NULL, NULL, TRUE, TRUE, FALSE, 0, 0, FALSE, NULL, sz);
						}
						break;
				}
				InvalidateRect(client, NULL, TRUE);
				QueueUpdateStatus();
				break;
			case ID_LINES_DUPLICATE:
			case ID_LINES_DELETE:
			case ID_LINES_UP:
			case ID_LINES_DOWN:
			case ID_LINES_SORT:
			case ID_LINES_UNIQUE:
				EditLines(LOWORD(wParam));
				break;
			case ID_GOTO_CLOSING:
			case ID_GOTO_OPENING:
				GoToBracket(LOWORD(wParam) == ID_GOTO_CLOSING);
				break;
			case ID_INSERT_MODE:
				bInsertMode = !bInsertMode;
				SendMessage(client, WM_KEYDOWN, (WPARAM)VK_INSERT, (LPARAM)0x510001);
				SendMessage(client, WM_KEYUP, (WPARAM)VK_INSERT, (LPARAM)0xC0510001);
				UpdateStatus(TRUE);
				break;
			case ID_DATE_TIME_LONG:
			case ID_DATE_TIME: 
			case ID_DATE_TIME_CUSTOM:
			case ID_DATE_TIME_CUSTOM2:
				if (bLoading) {
					szTmp[0] = _T('\r');
					szTmp[1] = _T('\n');
					szTmp[2] = _T('\0');
				}
				else {
					szTmp[0] = _T('\0');
				}
				if (LOWORD(wParam) == ID_DATE_TIME_CUSTOM || LOWORD(wParam) == ID_DATE_TIME_CUSTOM2) {
					sz = (LOWORD(wParam) == ID_DATE_TIME_CUSTOM ? options.szCustomDate : options.szCustomDate2);
					GetTimeFormat(LOCALE_USER_DEFAULT, 0, NULL, SCNUL(sz), (bLoading ? szTmp + 2 : szTmp), 100);
					GetDateFormat(LOCALE_USER_DEFAULT, 0, NULL, szTmp, szTmp, 100);
				} else {
					if (options.bInsertTime) {
						GetTimeFormat(LOCALE_USER_DEFAULT, TIME_NOSECONDS, NULL, NULL, (bLoading ? szTmp + 2 : szTmp), 100);
						StringCchCat(szTmp, 0x100, _T(" "));	//the time, then the date, before szTmp+0x100
					}
					GetDateFormat(LOCALE_USER_DEFAULT, (LOWORD(wParam) == ID_DATE_TIME_LONG ? DATE_LONGDATE : 0), NULL, NULL, szTmp+0x100, 100);
					StringCchCat(szTmp, 0x100, szTmp+0x100);
				}
				if (bLoading)
					StringCchCat(szTmp, 0x100, _T("\r\n"));
				SendMessage(client, EM_REPLACESEL, (WPARAM)TRUE, (LPARAM)szTmp);
				InvalidateRect(client, NULL, TRUE);

				if (bLoading)
					UpdateSavedInfo();
				QueueUpdateStatus();
				break;
			case ID_PAGESETUP:
				ZeroMemory(&psd, sizeof(PAGESETUPDLG));
				psd.lStructSize = sizeof(PAGESETUPDLG);
				psd.Flags |= /*PSD_INTHOUSANDTHSOFINCHES | */PSD_DISABLEORIENTATION | PSD_DISABLEPAPER | PSD_DISABLEPRINTER | PSD_ENABLEPAGESETUPTEMPLATE | PSD_MARGINS | PSD_ENABLEPAGESETUPHOOK;
				psd.hwndOwner = hwndMain;
				psd.hInstance = hinstThis;
				psd.rtMargin = options.rMargins;
				psd.lpfnPageSetupHook = (LPPAGESETUPHOOK)PageSetupProc;
				psd.lpPageSetupTemplateName = MAKEINTRESOURCE(IDD_PAGE_SETUP);

				if (!GetLocaleInfo(LOCALE_USER_DEFAULT, LOCALE_IMEASURE, szTmp, 8))
					ReportLastError();
				b = (lstrcmp(szTmp, _T("0")) == 0);

				if (b) {
					psd.rtMargin.bottom = (long)(psd.rtMargin.bottom * 2.54);
					psd.rtMargin.top = (long)(psd.rtMargin.top * 2.54);
					psd.rtMargin.left = (long)(psd.rtMargin.left * 2.54);
					psd.rtMargin.right = (long)(psd.rtMargin.right * 2.54);
				}

				if (PageSetupDlg(&psd)) {
					if (b) {
						psd.rtMargin.bottom = (long)(psd.rtMargin.bottom * 0.3937);
						psd.rtMargin.top = (long)(psd.rtMargin.top * 0.3937);
						psd.rtMargin.left = (long)(psd.rtMargin.left * 0.3937);
						psd.rtMargin.right = (long)(psd.rtMargin.right * 0.3937);
					}
					options.rMargins = psd.rtMargin;
					SaveOptions();
				}
				break;
			case ID_PRINT:
				b = FALSE;
				if (options.bPrintWithSecondaryFont && bPrimaryFont) {
					SendMessage(hwnd, WM_COMMAND, MAKEWPARAM(ID_FONT_PRIMARY, 0), 0);
					b = TRUE;
				}
				PrintContents();
				if (b)
					SendMessage(hwnd, WM_COMMAND, MAKEWPARAM(ID_FONT_PRIMARY, 0), 0);
				break;
			case ID_STRIP_CR:
			case ID_STRIP_CR_SPACE:
			case ID_MAKE_LOWER:
			case ID_MAKE_UPPER:
			case ID_MAKE_INVERSE:
			case ID_MAKE_SENTENCE:
			case ID_MAKE_TITLE:
			case ID_MAKE_OEM:
			case ID_MAKE_ANSI:
				hCur = SetCursor(LoadCursor(NULL, IDC_WAIT));
				szOld = GetShadowSelection(&l, NULL);
				if (!l) {
					ERROROUT(GetString(IDS_NO_SELECTED_TEXT));
					break;
				}
				k = (LONG)l + 1;
				szNew = (LPTSTR) HeapAlloc(globalHeap, HEAP_ZERO_MEMORY, k * sizeof(TCHAR));
				switch (LOWORD(wParam)) {
				case ID_STRIP_CR_SPACE:
				case ID_STRIP_CR:
					for (i = 0, j = 0; i < k; ++i) {
						if (szOld[i] != _T('\r')) {
							szNew[j++] = szOld[i];
						}
						else if (szOld[i+1] == _T('\r')) {
							szNew[j++] = szOld[i++];
							szNew[j++] = szOld[i];
						}
						else if (LOWORD(wParam) == ID_STRIP_CR_SPACE){
							szNew[j++] = _T(' ');
						}
					}
					cr.cpMax -= i - j;
					break;
				case ID_MAKE_LOWER:
					StringCchCopy(szNew, k, szOld);
					CharLowerBuff(szNew, k);
					break;
				case ID_MAKE_UPPER:
					StringCchCopy(szNew, k, szOld);
					CharUpperBuff(szNew, k);
					break;
				case ID_MAKE_INVERSE:
					StringCchCopy(szNew, k, szOld);
					for (i = 0; i < k; i++) {
						if (IsCharAlpha(szNew[i])) {
							if (IsCharUpper(szNew[i])) {
								CharLowerBuff(szNew + i, 1);
								//szNew[i] = (TCHAR)_tolower(szNew[i]);
							}
							else if (IsCharLower(szNew[i])) {
								CharUpperBuff(szNew + i, 1);
								//szNew[i] = (TCHAR)_toupper(szNew[i]);
							}
						}
					}
					break;
				case ID_MAKE_TITLE:
				case ID_MAKE_SENTENCE:
					b = TRUE;
					StringCchCopy(szNew, k, szOld);
					for (i = 0; i < k; i++) {
						if (IsCharAlpha(szNew[i])) {
							if (b) {
								b = FALSE;
								if (IsCharLower(szNew[i])) {
									CharUpperBuff(szNew + i, 1);
									//szNew[i] = (TCHAR)_toupper(szNew[i]);
								}
							}
							else {
								if (IsCharUpper(szNew[i])) {
									CharLowerBuff(szNew + i, 1);
									//szNew[i] = (TCHAR)_tolower(szNew[i]);
								}
							}
						}
						else {
							if (LOWORD(wParam) == ID_MAKE_TITLE && szNew[i] != _T('\'')) {
								b = TRUE;
							} else if (szNew[i] == _T('.')
								|| szNew[i] == _T('?')
								|| szNew[i] == _T('!')
								|| szNew[i] == _T('\r')) {
								b = TRUE;
							}

						}
					}
					break;
				case ID_MAKE_OEM:
					CharToOemBuff(szOld, (LPSTR)szNew, k);
#ifdef UNICODE
					StringCchCopy((LPTSTR)szOld, k, szNew);
					MultiByteToWideChar(CP_ACP, 0, (LPSTR)szOld, k, szNew, k);
#endif
					break;
				case ID_MAKE_ANSI:
#ifdef UNICODE
					StringCchCopy(szNew, k, szOld);
					WideCharToMultiByte(CP_ACP, 0, szNew, k, (LPSTR)szOld, k, NULL, NULL);
#endif
					OemToCharBuffA((LPSTR)szOld, (LPSTR)szNew, k);
#ifdef UNICODE
					//OemToCharBuffW corrupts newlines, use original ANSI function instead and re-convert to unicode here
					StringCchCopy((LPTSTR)szOld, k, szNew);
					MultiByteToWideChar(CP_ACP, 0, (LPSTR)szOld, k, szNew, k);
#endif
					break;
				}
				if (lstrcmp(szOld, szNew) != 0)
					SendMessage(client, EM_REPLACESEL, (WPARAM)TRUE, (LPARAM)szNew);
				SetSelection(cr);
				InvalidateRect(client, NULL, TRUE);
				FREE(szNew);
				SetCursor(hCur);
				break;
			case ID_NEW_INSTANCE:
				GetModuleFileName(hinstThis, szTmp, MAXFN);
				//ShellExecute(NULL, NULL, szTmp, NULL, SCNUL(szDir), SW_SHOWNORMAL);
				ExecuteProgram(szTmp, _T("/n"));
				break;
			case ID_FILE_LOCATION:
				OpenFileLocation();
				break;
			case ID_FILE_COPYPATH:
				CopyFilePath();
				break;
			case ID_LAUNCH_ASSOCIATED_VIEWER:
				LaunchInViewer(FALSE, FALSE);
				break;
			case ID_ENC_CUSTOM:
				DialogBox(hinstThis, MAKEINTRESOURCE(IDD_CP), hwndMain, (DLGPROC)CPDialogProc);
				break;
			case ID_LFMT_DOS:
			case ID_LFMT_UNIX:
			case ID_LFMT_MAC:
			case ID_LFMT_MIXED:
			case ID_ENC_ANSI:
			case ID_ENC_UTF8:
			case ID_ENC_UTF16:
			case ID_ENC_UTF16BE:
			case ID_ENC_BIN:
				SetFileFormat(LOWORD(wParam) % 1000 + FC_BASE, 1);
				break;
			case ID_RELOAD_CURRENT:
				if (!*SCNUL(szFile) || !SaveIfDirty()) break;
				ReloadFile();
				break;
			case ID_TAIL:
				ToggleTail();
				break;
/*#ifdef USE_RICH_EDIT
//This is now done automatically in UpdateStatus(). (v3.7+)
			case ID_SHOWFILESIZE:
				hCur = SetCursor(LoadCursor(NULL, IDC_WAIT));

				StringCchPrintf(szStatusMessage, ARRLEN(szStatusMessage), GetString(IDS_BYTE_LENGTH), CalculateFileSize());
				UpdateStatus(TRUE);
				if (!bShowStatus)
					SendMessage(hwnd, WM_COMMAND, MAKEWPARAM(ID_SHOWSTATUS, 0), 0);
				SetCursor(hCur);
				break;
#endif*/
			case ID_MRU_1:
			case ID_MRU_2:
			case ID_MRU_3:
			case ID_MRU_4:
			case ID_MRU_5:
			case ID_MRU_6:
			case ID_MRU_7:
			case ID_MRU_8:
			case ID_MRU_9:
			case ID_MRU_10:
			case ID_MRU_11:
			case ID_MRU_12:
			case ID_MRU_13:
			case ID_MRU_14:
			case ID_MRU_15:
			case ID_MRU_16:
				LoadFileFromMenu(LOWORD(wParam), TRUE);
				break;
			case ID_SET_MACRO_1:
			case ID_SET_MACRO_2:
			case ID_SET_MACRO_3:
			case ID_SET_MACRO_4:
			case ID_SET_MACRO_5:
			case ID_SET_MACRO_6:
			case ID_SET_MACRO_7:
			case ID_SET_MACRO_8:
			case ID_SET_MACRO_9:
			case ID_SET_MACRO_10:
				i = LOWORD(wParam) - ID_SET_MACRO_1;
				key = NULL;
				sz = (LPTSTR)GetShadowSelection(&l, NULL);
				StringCchCopy(szTmp, MAXMACRO, sz);
				if (l > MAXMACRO - 1) {
					ERROROUT(GetString(IDS_MACRO_LENGTH_ERROR));
					break;
				}
				if (!EncodeWithEscapeSeqs(szTmp)) {
					ERROROUT(GetString(IDS_MACRO_LENGTH_ERROR));
					break;
				}
				SSTRCPY(options.MacroArray[i], szTmp);
				StringCchPrintf(szTmp, GTMPBUF_LEN, GetString(IDSS_MACROARRAY), i);
				if (!g_bIniMode)
					RegCreateKeyEx(HKEY_CURRENT_USER, GetString(STR_REGKEY), 0, NULL, 0, KEY_ALL_ACCESS, NULL, &key, NULL);
				if (!SaveOption(key, szTmp, REG_SZ, (LPBYTE)options.MacroArray[i], MAXMACRO))
					ReportLastError();
				if (!g_bIniMode)
					RegCloseKey(key);
				break;
			case ID_MACRO_1:
			case ID_MACRO_2:
			case ID_MACRO_3:
			case ID_MACRO_4:
			case ID_MACRO_5:
			case ID_MACRO_6:
			case ID_MACRO_7:
			case ID_MACRO_8:
			case ID_MACRO_9:
			case ID_MACRO_10:
				sz = options.MacroArray[LOWORD(wParam) - ID_MACRO_1];
				if (!*SCNUL(sz)) break;
				StringCchCopy(szTmp, GTMPBUF_LEN, sz);
				if (!ParseForEscapeSeqs(szTmp, NULL, GetString(IDS_ESCAPE_CTX_MACRO))) break;
				SendMessage(client, EM_REPLACESEL, (WPARAM)TRUE, (LPARAM)szTmp);
				InvalidateRect(client, NULL, TRUE);
				break;
			case ID_COMMIT_WORDWRAP:
				if (bWordWrap) {
					hCur = SetCursor(LoadCursor(NULL, IDC_WAIT));
					l = GetWindowTextLength(client);
					nPos = (LONG)SendMessage(client, EM_GETLINECOUNT, 0, 0);
					sz = szNew = (LPTSTR) HeapAlloc(globalHeap, 0, (l + nPos + 1) * sizeof(TCHAR));
					for (i = 0; i < nPos; i++) {
						szOld = GetShadowRow(i, -1, &sl, NULL);	//each row becomes a line
						StringCchCopyN(sz, szNew + l + nPos + 1 - sz, szOld, sl);
						sz += sl;
						if (i < nPos - 1) {
							*sz++ = _T('\r');
						}
					}
					*sz = _T('\0');
					RestoreClientView(0, FALSE, FALSE, TRUE);
					cr.cpMin = 0;
					cr.cpMax = -1;
					SendMessage(client, WM_SETREDRAW, (WPARAM)FALSE, 0);
					SetSelection(cr);
					SendMessage(client, EM_REPLACESEL, (WPARAM)TRUE, (LPARAM)szNew);
					FREE(szNew);
					cr.cpMax = 0;
					SetSelection(cr);
					SendMessage(client, WM_SETREDRAW, (WPARAM)TRUE, 0);
					RestoreClientView(0, TRUE, FALSE, TRUE);
					InvalidateRect(client, NULL, TRUE);
					SetCursor(hCur);
				}
				break;
			case ID_SHIFT_DELETE:
				cr = GetSelection();
				SendMessage(hwnd, WM_COMMAND, MAKEWPARAM(cr.cpMin != cr.cpMax ? ID_MYEDIT_CUT : ID_LINES_DELETE, 0), 0);
				break;
			case ID_SHIFT_ENTER:
			case ID_CONTROL_SHIFT_ENTER:
				GetKeyboardState(keys);
				keys[VK_SHIFT] &= 0x7F;
				SetKeyboardState(keys);
				SendMessage(client, WM_KEYDOWN, (WPARAM)VK_RETURN, 0);
				keys[VK_SHIFT] |= 0x80;
				SetKeyboardState(keys);
				break;
			case ID_CONTEXTMENU:
				SendMessage(client, WM_CONTEXTMENU, (WPARAM)client, (LPARAM)-1);	//as from the keyboard: at the caret
				break;
			case ID_SCROLLUP:
				PostMessage(client, WM_VSCROLL, (WPARAM)SB_LINEUP, 0);
				break;
			case ID_SCROLLDOWN:
				PostMessage(client, WM_VSCROLL, (WPARAM)SB_LINEDOWN, 0);
				break;
			case ID_SCROLLLEFT:
				PostMessage(client, WM_HSCROLL, (WPARAM)SB_PAGELEFT, 0);
//				SendMessage(client, WM_SYSKEYUP, (WPARAM)VK_MENU, (LPARAM)0);
				break;
			case ID_SCROLLRIGHT:
				PostMessage(client, WM_HSCROLL, (WPARAM)SB_PAGERIGHT, 0);
//				SendMessage(client, WM_CHAR, (WPARAM)VK_MENU, (LPARAM)0);
				break;
			case ID_FAV_ADD:
				DialogBox(hinstThis, MAKEINTRESOURCE(IDD_FAV_NAME), hwndMain, (DLGPROC)AddFavDialogProc);
				break;
			case ID_FAV_EDIT:
				GetModuleFileName(hinstThis, szTmp, MAXFN);
				//ShellExecute(NULL, NULL, szTmp, SCNUL(szFav), SCNUL(szDir), SW_SHOWNORMAL);
				ExecuteProgram(szTmp, szFav);
				break;
			case ID_FAV_RELOAD:
				PopulateFavourites();
				break;
		}
		if (ID_FAV_RANGE_BASE < LOWORD(wParam) && LOWORD(wParam) <= ID_FAV_RANGE_MAX) {
			LoadFileFromMenu(LOWORD(wParam), FALSE);
			return FALSE;
		}
		break;
	case WM_TIMER:
		switch (LOWORD(wParam)) {
			case IDT_UPDATE:
				if (bLoading) break;
				UpdateStatus(FALSE);
				break;
			case IDT_RECOVERY:
				RecoveryTimer();
				break;
			case IDT_FILE_CHANGED:
				OfferReload();
				break;
			case IDT_TAIL:
				TailTimer();
				break;
			case IDT_HIGHLIGHT:
				RefreshHighlights();
				break;
		}
		break;
	default:
		return DefWindowProc(hwndMain, Msg, wParam, lParam);
	}
	return FALSE;
}

/**
 * Loads the file named on the command line, then goes to the line and column of /g or the end of /e.
 * It runs on the window's thread once the window shows, as File > Open does: the status bar, the
 * bookmarks, and the text cache are not safe to share with another thread.
 * Returns FALSE if the file did not load (it could not be read, or the person canceled).
 */
static BOOL LoadStartFile(const CHARRANGE* lineCol) {
	if (!LoadFile(SCNUL(szFile), TRUE, TRUE, FALSE, 0, NULL))
		return FALSE;
	GotoLine(lineCol->cpMin, lineCol->cpMax);
	return TRUE;
}

/**
 * Reports whether metapad runs from an MSIX package (the Microsoft Store edition).
 * Packaged apps install to a read-only folder, so nothing may be written next to the .exe.
 */
static BOOL IsRunningPackaged(void)
{
	UINT32 len = 0;
	return GetCurrentPackageFullName(&len, NULL) != APPMODEL_ERROR_NO_PACKAGE;
}

/**
 * The first time Metapad X runs with registry settings, copies the original metapad's settings
 * (HKCU\SOFTWARE\metapad) to its own key, so people who used metapad keep their preferences.
 * Does nothing once Metapad X has a key of its own, or in portable (INI) mode.
 */
static void ImportLegacySettings(void)
{
	HKEY hkeyOld, hkeyNew;
	DWORD disp, type, cb;
	LOGFONT lf;

	if (g_bIniMode || RegOpenKeyEx(HKEY_CURRENT_USER, REGKEY_LEGACY, 0, KEY_READ, &hkeyOld) != ERROR_SUCCESS)
		return;
	if (RegCreateKeyEx(HKEY_CURRENT_USER, GetString(STR_REGKEY), 0, NULL, 0, KEY_ALL_ACCESS, NULL, &hkeyNew, &disp) == ERROR_SUCCESS) {
		if (disp == REG_CREATED_NEW_KEY && RegCopyTree(hkeyOld, NULL, hkeyNew) == ERROR_SUCCESS) {
			// metapad 3.7 saved the secondary font under "PrimaryFont" (a mix-up in its string table,
			// fixed here), while metapad 3.6 and earlier saved an ANSI LOGFONT there. Keep only a
			// value the size of this build's LOGFONT, under the right name.
			cb = sizeof(lf);
			if (RegQueryValueEx(hkeyNew, GetString(IDSS_SECONDARYFONT), NULL, NULL, NULL, NULL) == ERROR_FILE_NOT_FOUND &&
				RegQueryValueEx(hkeyNew, _T("PrimaryFont"), NULL, &type, (LPBYTE)&lf, &cb) == ERROR_SUCCESS &&
				type == REG_BINARY && cb == sizeof(lf))
				RegSetValueEx(hkeyNew, GetString(IDSS_SECONDARYFONT), 0, REG_BINARY, (const BYTE*)&lf, sizeof(lf));
			RegDeleteValue(hkeyNew, _T("PrimaryFont"));

			// The original metapad was not DPI aware, so it saved its window placement in pixels at
			// 96 DPI, as Windows showed it to such apps. Scale it to the pixels this build works in.
			{
				static const WORD placement[] = { IDSS_WLEFT, IDSS_WTOP, IDSS_WWIDTH, IDSS_WHEIGHT };
				int i, n;
				for (i = 0; i < (int)ARRAYSIZE(placement); i++) {
					cb = sizeof(n);
					if (RegQueryValueEx(hkeyNew, GetString(placement[i]), NULL, &type, (LPBYTE)&n, &cb) == ERROR_SUCCESS && type == REG_DWORD && cb == sizeof(n)) {
						n = ScaleForDpi(n, GetDpiForSystem());
						RegSetValueEx(hkeyNew, GetString(placement[i]), 0, REG_DWORD, (const BYTE*)&n, sizeof(n));
					}
				}
			}
		}
		RegCloseKey(hkeyNew);
	}
	RegCloseKey(hkeyOld);
}

int WINAPI _tWinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPTSTR szCmdLine, int nCmdShow)
{
	WNDCLASS wc;
	MSG msg;
	HACCEL accel = NULL;
	int left, top, width, height;
	int nCmdLen;
	size_t cchFile;	//szFile's room when it holds the command line's file name
	HMODULE hmod;
	CHARRANGE crLineCol = {-1, -1};
	BOOL bSkipLanguagePlugin = FALSE;
	BOOL bRecover = FALSE;	//command line /r: open the text in a recovery file
	BOOL bNewWindow = FALSE;	//command line /n: a window for a new document (File > New Window)
	BOOL bLoadStartFile = FALSE;	//the command line names a file to load
	BOOL bTailStart = FALSE;	//command line /t: tail the file (tail.c)
	LPTSTR szRecovery = NULL;	//the recovery file
	TCHAR *bufFn = gTmpBuf, *pch;
	TCHAR chOption;
#ifdef _DEBUG
	int _x=0;
	__stktop = (size_t)&_x;
#endif

	globalHeap = GetProcessHeap();
	hinstThis = hInstance;
	if (!hPrevInstance) {
		wc.hbrBackground = (HBRUSH)(COLOR_WINDOW);
		wc.style = /*CS_BYTEALIGNWINDOW CS_VREDRAW | CS_HREDRAW;*/ 0;
		wc.lpfnWndProc = MainWndProc;
		wc.cbClsExtra = 0;
		wc.cbWndExtra = 0;
		wc.hInstance = hInstance;
		wc.hIcon = LoadIcon(hInstance, MAKEINTRESOURCE(IDI_PAD));
		wc.hCursor = LoadCursor(NULL, IDC_ARROW);
		wc.lpszMenuName = /*MAKEINTRESOURCE(IDR_MENU)*/0;
		wc.lpszClassName = GetString(STR_METAPAD);
		if (!RegisterClass(&wc)) {
			ReportLastError();
			return FALSE;
		}
	}

	bLoading = bStarted = FALSE;
	ZeroMemory(&options, sizeof(options));
	hwnd = client = status = toolbar = hdlgCancel = hdlgFind = NULL;
	hfontmain = hfontfind = NULL;
	szFile = szCaptionFile = szFav = szDir = szMetapadIni = szFindText = szReplaceText = szInsert = szCustomFilter = NULL;
	pbFindTextSpec = NULL;
	pbReplaceTextSpec = NULL;
	frDlgId = -1;
	szShadow = NULL;
	shadowLen = shadowAlloc = shadowRngEnd = 0;
	shadowLine = -1;
	bDirtyShadow = bDirtyStatus = TRUE;
	nFormat = 0;
	g_bIniMode = FALSE;
	g_bPackaged = IsRunningPackaged();
	{
		INITCOMMONCONTROLSEX icc = { sizeof(icc), ICC_WIN95_CLASSES | ICC_LINK_CLASS };	//ICC_LINK_CLASS: SysLink, in the About box
		InitCommonControlsEx(&icc);
	}
	gbNT = TRUE;	//Windows 10 and later (LoadFile turns it off if a long path fails)
	updateThrottle = updateTime = 0;
	savedFormat = 0;
	savedChars = 0;
	fontHt = -3;
	ZeroMemory(FindArray, sizeof(FindArray));
	ZeroMemory(ReplaceArray, sizeof(ReplaceArray));
	ZeroMemory(InsertArray, sizeof(InsertArray));
	*szStatusMessage = 0;
	randVal = GetTickCount();

	GetModuleFileName(hinstThis, bufFn, MAXFN);
	SSTRCPYA(szMetapadIni, bufFn, lstrlen(GetString(STR_INI_FILE)) + 1);	//room for the INI name in place of the .exe name

	pch = lstrrchr(szMetapadIni, _T('\\'));
	++pch;
	*pch = _T('\0');
	StringCchCat(szMetapadIni, lstrlen(bufFn) + lstrlen(GetString(STR_INI_FILE)) + 1, GetString(STR_INI_FILE));
	
	if (szCmdLine && *szCmdLine) {
		nCmdLen = lstrlen(szCmdLine);
		while(szCmdLine[0] == _T(' ')) { szCmdLine++; nCmdLen--; }
		while(szCmdLine[nCmdLen - 1] == _T(' ')) nCmdLen--;
		if (nCmdLen > 1 && szCmdLine[0] == _T('/')) {
			chOption = (TCHAR)CharLower((LPTSTR)szCmdLine[1]);
			szCmdLine += 2; nCmdLen -= 2;
			switch (chOption){
			case _T('s'):
				bSkipLanguagePlugin = TRUE;
				break;
			case _T('v'):
				g_bDisablePluginVersionChecking = TRUE;
				break;
			case _T('i'):
				if (!g_bPackaged) g_bIniMode = TRUE;	//no portable (INI) mode in the Store edition
				break;
			case _T('m'):
				if (g_bPackaged) break;	//migrating settings to an INI file needs a writable program folder
				ImportLegacySettings();
				LoadOptions();
				if( options.bSaveWindowPlacement || options.bStickyWindow ) {
					int left, top, width, height, nShow;
					LoadWindowPlacement(&left, &top, &width, &height, &nShow);
					SaveOption(NULL, GetString(IDSS_WSTATE), REG_DWORD, (LPBYTE)&nShow, sizeof(int));
					SaveOption(NULL, GetString(IDSS_WLEFT), REG_DWORD, (LPBYTE)&left, sizeof(int));
					SaveOption(NULL, GetString(IDSS_WTOP), REG_DWORD, (LPBYTE)&top, sizeof(int));
					SaveOption(NULL, GetString(IDSS_WWIDTH), REG_DWORD, (LPBYTE)&width, sizeof(int));
					SaveOption(NULL, GetString(IDSS_WHEIGHT), REG_DWORD, (LPBYTE)&height, sizeof(int));
				}
				g_bIniMode = TRUE;
				SaveOptions();
				MSGOUT(GetString(IDS_MIGRATED));
				return FALSE;
			default:
				szCmdLine -= 2; nCmdLen += 2;
			}
		}
	}
	
	if (!g_bIniMode && !g_bPackaged) {
		WIN32_FIND_DATA FindFileData;
		HANDLE handle;

		if ((handle = FindFirstFile(SCNUL(szMetapadIni), &FindFileData)) != INVALID_HANDLE_VALUE) {
			FindClose(handle);
			g_bIniMode = TRUE;
		}
	}
	GetCurrentDirectory(MAXFN, bufFn);
	SSTRCPY(szDir, bufFn);
	ImportLegacySettings();
	LoadOptions();
	
//	options.nStatusFontWidth = LOWORD(GetDialogBaseUnits());
	bWordWrap = FALSE;
	bPrimaryFont = TRUE;
	bSmartSelect = TRUE;
	bHyperlinks = TRUE;
	bShowStatus = TRUE;
	bShowToolbar = TRUE;
	bAlwaysOnTop = FALSE;
	bCloseAfterFind = bCloseAfterReplace = bCloseAfterInsert = FALSE;
	bEscapeSequences = FALSE;
	bTransparent = FALSE;
	bDirtyFile = FALSE;
	bDown = TRUE;
	bWholeWord = FALSE;
	bInsertMode = TRUE;

	LoadMenusAndData();
	FixFilterString(szCustomFilter);
	if (options.bSaveWindowPlacement || options.bStickyWindow)
		LoadWindowPlacement(&left, &top, &width, &height, &nCmdShow);
	else {
		left = top = width = height = CW_USEDEFAULT;
		nCmdShow = SW_SHOWNORMAL;
	}
	
	if (!(hwnd = CreateWindowEx(
		WS_EX_ACCEPTFILES,
		GetString(STR_METAPAD),
		GetString(STR_CAPTION_FILE),
		WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
		left, top, width, height,
		NULL,
		NULL,
		hInstance,
		NULL))) {
		ReportLastError();
		return FALSE;
	}
	// The class icon is loaded once, at the system DPI: the window's own icons follow its DPI.
	SetMainWindowIcon();
	UpdateTheme();
	ThemeWindowFrame(hwnd);
	hmod = GetModuleHandleA("user32.dll");
	SetLWA = (SLWA)(GetProcAddress(hmod, "SetLayeredWindowAttributes"));
	if (SetLWA)
		SetLWA(hwnd, 0, 255, LWA_ALPHA);
	hmod = GetModuleHandleA("uxtheme.dll");
	SetWindowTheme = (SWT)(GetProcAddress(hmod, "SetWindowTheme"));
	accel = LoadAccelerators(hinstThis, MAKEINTRESOURCE(IDR_ACCELERATOR));
	if (!accel) {
		ReportLastError();
		return FALSE;
	}
	if (!bSkipLanguagePlugin)
		FindAndLoadLanguagePlugin();
	if (!CreateMainMenu(hwnd))
		return FALSE;

	// System32 only: a portable copy may run from a folder (e.g. Downloads) that also holds
	// a planted DLL of the same name.
	if ((hmodRichEdit = LoadLibraryEx(STR_RICHDLL, NULL, LOAD_LIBRARY_SEARCH_SYSTEM32)) == NULL) {
		ReportLastError();
		ERROROUT(GetString(IDS_RICHED_MISSING_ERROR));
		return FALSE;
	}
	CreateClient(hwnd, NULL, bWordWrap);
	CreateGutter();
	ThemeEditorFrame(client);
	if (!client) {
		ReportLastError();
		return FALSE;
	}
	SetClientFont(bPrimaryFont);
	//uFindReplaceMsg = RegisterWindowMessage(FINDMSGSTRING);
	if (bShowStatus)
		CreateStatusbar();
	if (bShowToolbar)
		CreateToolbar();
	InitCommonControls();
	MakeNewFile();
	if (szCmdLine && *szCmdLine) {
		FREE(szFile);
		cchFile = nCmdLen + 1;
		szFile = (LPTSTR)HeapAlloc(globalHeap, 0, cchFile * sizeof(TCHAR));
		while(szCmdLine[0] == _T(' ')) { szCmdLine++; nCmdLen--; }
		while(szCmdLine[nCmdLen - 1] == _T(' ')) nCmdLen--;
		if (nCmdLen > 1 && szCmdLine[0] == _T('/')) {
			chOption = (TCHAR)CharLower((LPTSTR)szCmdLine[1]);
			szCmdLine += 2; nCmdLen -= 2;
			while(szCmdLine[0] == _T(' ')) { szCmdLine++; nCmdLen--; }
			switch (chOption){
			case _T('p'):
				if (szCmdLine[0] == _T('\"') && szCmdLine[nCmdLen - 1] == _T('\"'))
					StringCchCopyN(szFile, cchFile, szCmdLine + 1, MAX(nCmdLen - 2, 0));
				else
					StringCchCopyN(szFile, cchFile, szCmdLine, nCmdLen);
				if (!LoadFile(szFile, FALSE, FALSE, FALSE, 0, NULL))
					return FALSE;
				UpdateCaption();
				PrintContents();
				CleanUp();
				return TRUE;
			case _T('g'): {
				TCHAR szNum[12];	//the digits of a LONG
				int nRlen, nClen;

				ZeroMemory(szNum, sizeof(szNum));
				for (nRlen = 0; _istdigit(szCmdLine[nRlen]); nRlen++)
					if (nRlen < (int)ARRLEN(szNum) - 1) szNum[nRlen] = szCmdLine[nRlen];
				crLineCol.cpMin = _ttol(szNum);

				ZeroMemory(szNum, sizeof(szNum));
				for (nClen = 0; _istdigit(szCmdLine[nClen + nRlen + 1]); nClen++)
					if (nClen < (int)ARRLEN(szNum) - 1) szNum[nClen] = szCmdLine[nRlen + nClen + 1];
				crLineCol.cpMax = _ttol(szNum);

				if (szCmdLine[2 + nClen + nRlen] == _T('\"') && szCmdLine[nCmdLen - 1] == _T('\"'))
					StringCchCopyN(szFile, cchFile, szCmdLine + nClen + nRlen + 3, MAX(nCmdLen - nClen - nRlen - 4, 0));	//between the quotes
				else
					StringCchCopyN(szFile, cchFile, szCmdLine + nClen + nRlen + 2, MAX(nCmdLen - nClen - nRlen - 2, 0));
				break;
			}
			case _T('e'):
				if (szCmdLine[0] == _T('\"') && szCmdLine[nCmdLen - 1] == _T('\"'))
					StringCchCopyN(szFile, cchFile, szCmdLine + 1, MAX(nCmdLen - 2, 0));
				else
					StringCchCopyN(szFile, cchFile, szCmdLine, nCmdLen);

				crLineCol.cpMax = crLineCol.cpMin = 0x7fffffff;
				break;
			case _T('t'):	//tail: as /e, and the document follows the file's end
				if (szCmdLine[0] == _T('\"') && szCmdLine[nCmdLen - 1] == _T('\"'))
					StringCchCopyN(szFile, cchFile, szCmdLine + 1, MAX(nCmdLen - 2, 0));
				else
					StringCchCopyN(szFile, cchFile, szCmdLine, nCmdLen);
				bTailStart = TRUE;
				break;
			case _T('r'):	//recover the text in a recovery file (recovery.c)
				if (szCmdLine[0] == _T('\"') && szCmdLine[nCmdLen - 1] == _T('\"'))
					StringCchCopyN(szFile, cchFile, szCmdLine + 1, MAX(nCmdLen - 2, 0));
				else
					StringCchCopyN(szFile, cchFile, szCmdLine, nCmdLen);
				bRecover = TRUE;
				break;
			case _T('n'):
				bNewWindow = TRUE;
				break;
			default:
				ERROROUT(GetString(IDS_COMMAND_LINE_OPTIONS));
				CleanUp();
				return TRUE;
			}
		}
		else {
			//ERROROUT(szCmdLine);
			if (szCmdLine[0] == _T('\"')) {
				LPCTSTR pchQuote = lstrchr(szCmdLine+1, _T('\"'));
				//Up to the closing quote; with none, the rest of the line
				StringCchCopyN(szFile, cchFile, szCmdLine + 1, pchQuote ? (size_t)(pchQuote - szCmdLine - 1) : cchFile);
			}
			else {
				StringCchCopyN(szFile, cchFile, szCmdLine, nCmdLen);
			}
		}

		if (bRecover) {
			szRecovery = szFile;	//recovered once the window has started
			szFile = NULL;
		} else if (bNewWindow) {
			FREE(szFile);
		} else {
			bufFn[0] = _T('\0');
			GetFullPathName(szFile, MAXFN, bufFn, NULL);
			if (bufFn[0])
				SSTRCPY(szFile, bufFn);
			UpdateCaption();
			bLoadStartFile = TRUE;	//once the window shows
		}
	}

	ShowWindow(hwnd, nCmdShow);
	bStarted = TRUE;
	if (szRecovery) {	//now that UpdateStatus runs, it marks the recovered text unsaved, and the copy is kept
		if (!RecoverFrom(szRecovery))
			PostMessage(hwnd, WM_CLOSE, 0, 0);	//another Metapad X has taken it
	} else if (!bLoadStartFile && !bNewWindow)
		OpenUnsavedText();
	FREE(szRecovery);

	//SetWindowLongPtr(hwnd, GWL_EXSTYLE, GetWindowLongPtr(hwnd, GWL_EXSTYLE) | WS_CLIPCHILDREN);	//prevent flicker at expense of CPU time (no effect on Aero?)
	UpdateStatus(TRUE);

	SetEditorMargins();
	SyncEditorZoom();
	SetFocus(client);

	if (bLoadStartFile) {
		UpdateWindow(hwnd);	//show the window before a large file keeps this thread busy
		EnableWindow(hwnd, FALSE);	//no typing until it has loaded, even while a message box is open
		if (LoadStartFile(&crLineCol)) {
			EnableWindow(hwnd, TRUE);
			SetFocus(client);
			if (bTailStart)
				StartTail();
		} else
			DestroyWindow(hwnd);	//it could not be read, or the person canceled: close, as metapad meant to
	}

	TellRecovered();

	while (GetMessage(&msg, NULL, 0,0)) {
		if (HighlightsBeforeInput(&msg)) continue;
		if (hdlgFind && (msg.message == WM_KEYDOWN || msg.message == WM_SYSCOMMAND) && GetActiveWindow() == hdlgFind && FindProc(hdlgFind, msg.message, msg.wParam, msg.lParam)) continue;
		if (!(hdlgFind && IsDialogMessage(hdlgFind, &msg)) && !TranslateAccelerator(hwnd, accel, &msg)) {
			TranslateMessage(&msg);
			DispatchMessage(&msg);
		}
	}
	return (int)msg.wParam;
}
