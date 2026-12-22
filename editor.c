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
 * @file editor.c
 * @brief The editor control: creating it, its window procedure, fonts, tab stops, selection and
 * going to a line.
 */

#include "pch.h"
#include <ole2.h>
#include <richole.h>
#include <tom.h>


void SwitchReadOnly(BOOL bNewVal){
	bReadOnly = bNewVal;
	if (GetCheckedState(GetMenu(hwnd), ID_READONLY, FALSE) != bNewVal)
		GetCheckedState(GetMenu(hwnd), ID_READONLY, TRUE);
}

void CreateClient(HWND hParent, LPCTSTR szText, BOOL bWrap)
{
	LRESULT lres;
	DWORD dwStyle =
					ES_AUTOHSCROLL |
					ES_AUTOVSCROLL |
					ES_NOHIDESEL |
					ES_MULTILINE |
					WS_HSCROLL |
					WS_VSCROLL |
					WS_CHILD |
					0;

	if (options.bAlwaysShowScrollbars) {
		dwStyle |= ES_DISABLENOSCROLL;
	}

	client = CreateWindowEx(
		WS_EX_CLIENTEDGE,
		MSFTEDIT_CLASS,
		szText,
		dwStyle,
		0, 0, 0, 0,
		hParent,
		(HMENU)ID_CLIENT,
		hinstThis,
		NULL);

	if (!client) ReportLastError();

	SendMessage(client, EM_SETTARGETDEVICE, (WPARAM)0, (LPARAM)(LONG) !bWrap);
	SendMessage(client, EM_AUTOURLDETECT, (WPARAM)bHyperlinks, 0);
	SendMessage(client, EM_SETEVENTMASK, 0, (LPARAM)(ENM_LINK | ENM_CHANGE | ENM_SELCHANGE));
	SendMessage(client, EM_EXLIMITTEXT, 0, (LPARAM)(DWORD)0x7fffffff);

	SendMessage(client, EM_SETTEXTMODE, (WPARAM)TM_ENCODING, 0);
	//SendMessage(client, EM_SETEDITSTYLE, (WPARAM)SES_USECRLF, (LPARAM)SES_USECRLF);	//obsolete, doesn't work
	SendMessage(client, EM_SETEDITSTYLE, (WPARAM)SES_XLTCRCRLFTOCR, (LPARAM)SES_XLTCRCRLFTOCR);
	lres = SendMessage(client, EM_GETLANGOPTIONS, 0, 0);	//Fix non-TTF font rendering without quirks that TM_PLAINTEXT causes (e.g. incorrect cursor position at EOF, can't set tab size, etc)
	lres &= ~IMF_AUTOFONT;									//Credit: archives.miloush.net/michkap/archive/2006/02/13/531110.html
	SendMessage(client, EM_SETLANGOPTIONS, 0, lres);

	if (!bWordWrap && options.bAlwaysShowScrollbars) { // Hack for initially drawing hscrollbar for Richedit
		SetWindowLongPtr(client, GWL_STYLE, GetWindowLongPtr(client, GWL_STYLE) | WS_HSCROLL);
		SetWindowPos(client, 0, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED);
	}

	wpOrigEditProc = (WNDPROC) SetWindowLongPtr(client, GWLP_WNDPROC, (LONG_PTR) GutterEditProc);	//EditProc, then the gutter follows
}

/**
 * Shows the editor's context menu and carries out the command chosen from it.
 * @param pt Where the menu goes, in screen coordinates.
 */
static void ShowContextMenu(POINT pt) {
	HMENU hmenu = LocalizeMenu(IDR_POPUP);
	HMENU hsub = GetSubMenu(hmenu, 0);
	UINT id;

	SendMessage(hwnd, WM_INITMENUPOPUP, (WPARAM)hsub, MAKELPARAM(0, FALSE));	//enabled as on the Edit menu
	id = TrackPopupMenuEx(hsub, TPM_RETURNCMD | TPM_TOPALIGN | TPM_LEFTALIGN | TPM_RIGHTBUTTON, pt.x, pt.y, hwnd, NULL);
	PostMessage(hwnd, WM_COMMAND, MAKEWPARAM(id, 0), 0);
	DestroyMenu(hmenu);
}

/**
 * Where the context menu goes when it is opened from the keyboard (Shift+F10 or the Menu key): below
 * the caret, or at the top left of the editor if the caret isn't in view.
 * @param hwndEdit The editor.
 * @return The point, in screen coordinates.
 */
static POINT ContextMenuPointForKeyboard(HWND hwndEdit) {
	GUITHREADINFO gti;
	RECT rc;
	POINT pt;

	GetClientRect(hwndEdit, &rc);
	pt.x = rc.left;
	pt.y = rc.top;
	gti.cbSize = sizeof(gti);
	if (GetGUIThreadInfo(GetCurrentThreadId(), &gti) && gti.hwndCaret == hwndEdit) {
		POINT caret;
		caret.x = gti.rcCaret.left;
		caret.y = gti.rcCaret.bottom;
		if (PtInRect(&rc, caret))
			pt = caret;
	}
	ClientToScreen(hwndEdit, &pt);
	return pt;
}

LRESULT APIENTRY EditProc(HWND hwndEdit, UINT uMsg, WPARAM wParam, LPARAM lParam) {
	CHARRANGE cr, cr2;
	LRESULT lRes;
	LPTSTR sz, szBuf;

	//printf("\n%X %X %X  ", uMsg, wParam, lParam);
	switch (uMsg) {
	case EM_REPLACESEL:
	case WM_CHAR:
	case WM_CUT:
	case WM_CLEAR:
	case WM_UNDO:
	case EM_UNDO:
	case EM_REDO:
	case EM_PASTESPECIAL:
		// In tail mode the document is read-only. Rich Edit's read-only style stops typing, but not
		// these messages, which Metapad X's own commands send (tail.c).
		if (TailBlocksEdits()) {
			MessageBeep(MB_OK);
			return 0;
		}
		break;
	}
	switch (uMsg) {
	case WM_VSCROLL:
	case WM_HSCROLL:
		if ((uMsg == WM_HSCROLL && (LOWORD(wParam) == SB_LINERIGHT || LOWORD(wParam) == SB_PAGERIGHT)) ||
		   (uMsg == WM_VSCROLL && (LOWORD(wParam) == SB_LINEDOWN || LOWORD(wParam) == SB_PAGEDOWN))) {
			SCROLLINFO si;
			UINT nSbType = (uMsg == WM_VSCROLL ? SB_VERT : SB_HORZ);

			SendMessage(hwndEdit, WM_SETREDRAW, (WPARAM)FALSE, 0);
			if (EnableScrollBar(hwndEdit, nSbType, ESB_ENABLE_BOTH)) {
				EnableScrollBar(hwndEdit, nSbType, ESB_DISABLE_BOTH);
				SendMessage(hwndEdit, WM_SETREDRAW, (WPARAM)TRUE, 0);
				return 0;
			}
			SendMessage(hwndEdit, WM_SETREDRAW, (WPARAM)TRUE, 0);

			si.cbSize = sizeof(si);
			si.fMask = SIF_PAGE|SIF_POS|SIF_RANGE;
			GetScrollInfo(hwndEdit, nSbType, &si);
			if (si.nPos >= si.nMax - (int)si.nPage + 1)
				return 0;

			CallWindowProc(wpOrigEditProc, hwndEdit, uMsg, wParam, lParam);

			if (LOWORD(wParam) == SB_PAGERIGHT) {
				GetScrollInfo(hwndEdit, nSbType, &si);
				SendMessage(hwndEdit, uMsg, MAKEWPARAM(SB_THUMBPOSITION, si.nPos), 0);
			}
		}
		else {
			CallWindowProc(wpOrigEditProc, hwndEdit, uMsg, wParam, lParam);
		}
		return 0;
	case WM_MOUSEWHEEL:
		if (GET_KEYSTATE_WPARAM(wParam) & MK_CONTROL) {
			// Ctrl+wheel (and a touchpad's pinch, which Windows sends as that) zooms: a step
			// for each notch. A fine wheel or touchpad sends parts of a notch, which add up.
			static int nDelta = 0;
			int delta = GET_WHEEL_DELTA_WPARAM(wParam);

			if ((delta > 0) != (nDelta > 0))
				nDelta = 0;	//turned the other way
			nDelta += delta;
			if (nDelta / WHEEL_DELTA) {
				ZoomBy(nDelta / WHEEL_DELTA);
				nDelta %= WHEEL_DELTA;
			}
			return 0;
		}
		{
			UINT i, nLines = 3;

			SystemParametersInfo(SPI_GETWHEELSCROLLLINES, 0, &nLines, 0);
			if (nLines > 1000) {
				PostMessage(hwndEdit, WM_VSCROLL, (short)HIWORD(wParam) > 0 ? SB_PAGEUP : SB_PAGEDOWN, 0);
			}
			else {
				for (i = 0; i < nLines; ++i) {
					PostMessage(hwndEdit, WM_VSCROLL, (short)HIWORD(wParam) > 0 ? SB_LINEUP : SB_LINEDOWN, 0);
				}
			}
		}
		return 0;
	case WM_PASTE:
		return 0;
	case WM_SETTEXT:
	case EM_SETTEXTEX:
	case EM_STREAMIN:
	case EM_SETCHARFORMAT:
	case WM_SETFONT:
		// Replacing all of the text sets the editor's zoom back to none (see KeepEditorZoom).
		lRes = CallWindowProc(wpOrigEditProc, hwndEdit, uMsg, wParam, lParam);
		KeepEditorZoom();
		return lRes;

	case WM_LBUTTONUP:
	case WM_LBUTTONDOWN:
			lRes = CallWindowProc(wpOrigEditProc, hwndEdit, uMsg, wParam, lParam);
			QueueUpdateStatus();
			return lRes;
	case WM_LBUTTONDBLCLK:
		{
			SendMessage(client, EM_EXGETSEL, 0, (LPARAM)&cr);
			CallWindowProc(wpOrigEditProc, hwndEdit, uMsg, wParam, lParam);
			SendMessage(client, EM_EXSETSEL, 0, (LPARAM)&cr);
			SelectWord(NULL, bSmartSelect, TRUE);
			return 0;
		}
/** @fixme Commented out code. */
//		if (!bSmartSelect) {
/*		}
		else {
			return CallWindowProc(wpOrigEditProc, hwndEdit, uMsg, wParam, lParam);
		}*/
	case WM_RBUTTONUP:
		{
			POINT pt;

/** dropped feature */
/*			if (bLinkMenu) {
				bLinkMenu = FALSE;
			}
*/
			cr = GetSelection();
			if (options.bContextCursor) {
				if (cr.cpMin == cr.cpMax) {
					BOOL bOld = options.bLinkDoubleClick;
					options.bLinkDoubleClick = TRUE;
					SendMessage(hwndEdit, WM_LBUTTONDOWN, wParam, lParam);
					SendMessage(hwndEdit, WM_LBUTTONUP, wParam, lParam);
					options.bLinkDoubleClick = bOld;
				}
			}
			GetCursorPos(&pt);
			ShowContextMenu(pt);
			return 0;
		}
	case WM_CONTEXTMENU:
		// Shift+F10 or the Menu key, which give the point (-1, -1); a right-click is handled above,
		// so the editor doesn't make this message for it. Another source's point is used as is.
		{
			POINT pt;
			pt.x = (short)LOWORD(lParam);	//signed: a monitor left of or above the primary one
			pt.y = (short)HIWORD(lParam);
			if (pt.x == -1 && pt.y == -1)
				pt = ContextMenuPointForKeyboard(hwndEdit);
			ShowContextMenu(pt);
			return 0;
		}
	case WM_KEYDOWN:
		// Rich Edit formatting hot keys: subscript (Ctrl+=) and superscript (Ctrl+Shift+=), which
		// the accelerators take for Zoom In before they get here, and all caps (Ctrl+Shift+A) and
		// bullets (Ctrl+Shift+L), which they don't take over. They would format the text on screen
		// only, since files are saved as plain text.
		if ((GetKeyState(VK_CONTROL) & 0x8000) && !(GetKeyState(VK_MENU) & 0x8000) &&
			(wParam == VK_OEM_PLUS || ((GetKeyState(VK_SHIFT) & 0x8000) && (wParam == 'A' || wParam == 'L'))))
			return 0;
		//fall through
	case WM_KEYUP:
			lRes = CallWindowProc(wpOrigEditProc, hwndEdit, uMsg, wParam, lParam);
			QueueUpdateStatus();
			return lRes;
	case WM_CHAR:
		if (options.bAutoIndent && (TCHAR)wParam == _T('\r')) {
			cr = GetSelection();
			cr.cpMin--; cr.cpMax--;
			sz = (szBuf = ((LPTSTR)GetShadowLine(-1, cr.cpMin, NULL, NULL, &cr2))) - 1;
			if (!*szBuf) break;
			while (*++sz == _T('\t') || *sz == _T(' ')) ;
			*sz = _T('\0');
			szBuf[MAX(0,cr.cpMin - cr2.cpMin)] = _T('\0');
			CallWindowProc(wpOrigEditProc, client, EM_REPLACESEL, (WPARAM)TRUE, (LPARAM)szBuf);
			return 0;
		}
		break;
/*	case EM_REPLACESEL:
// This seems to cause more refresh blinking rather than preventing it... 
		{
			LONG lStartLine, lEndLine;
			break;

			SendMessage(client, EM_EXGETSEL, 0, (LPARAM)&cr);
			lStartLine = SendMessage(client, EM_EXLINEFROMCHAR, 0, (LPARAM)cr.cpMin);
			lEndLine = SendMessage(client, EM_EXLINEFROMCHAR, 0, (LPARAM)cr.cpMax);

			if (cr.cpMin == cr.cpMax || lStartLine == lEndLine) break;

			SendMessage(hwndEdit, WM_SETREDRAW, (WPARAM)FALSE, 0);
			lRes = CallWindowProc(wpOrigEditProc, hwndEdit, uMsg, wParam, lParam);
			SendMessage(hwndEdit, WM_SETREDRAW, (WPARAM)TRUE, 0);
			SetWindowPos(client, 0, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED);

			return lRes;
		}*/
	case WM_IME_NOTIFY:
		//Selection was changed (LE)
		if (!bLoading)
			QueueUpdateStatus();
		break;
	}
	return CallWindowProc(wpOrigEditProc, hwndEdit, uMsg, wParam, lParam);
}

/** @return Whether target has a new text: the selection's, or the word's at the caret. */
BOOL SelectWord(LPTSTR* target, BOOL bSmart, BOOL bAutoSelect)
{
	LONG lLine, lLineLen;
	LPCTSTR szBuf;
	CHARRANGE cr, cr2;
	BOOL bTaken = FALSE;

	SendMessage(client, EM_EXGETSEL, 0, (LPARAM)&cr);
	lLine = LineFromChar(cr.cpMin);
	if (lLine == LineFromChar(cr.cpMax)) {
		if (!*(szBuf = GetShadowLine(lLine, -1, &lLineLen, NULL, &cr2))) return FALSE;
		cr.cpMin -= cr2.cpMin;
		cr.cpMax -= cr2.cpMin;
		if (cr.cpMin == cr.cpMax && bAutoSelect) {
			if (bSmart) {
				if (_istprint(szBuf[cr.cpMax]) && !_istspace(szBuf[cr.cpMax])) {
					cr.cpMax++;
				} else {
					while (cr.cpMin && (_istalnum(szBuf[cr.cpMin-1]) || szBuf[cr.cpMin-1] == _T('_')))
						cr.cpMin--;
				}
				if (_istalnum(szBuf[cr.cpMin]) || szBuf[cr.cpMin] == _T('_')) {
					while (cr.cpMin && (_istalnum(szBuf[cr.cpMin-1]) || szBuf[cr.cpMin-1] == _T('_')))
						cr.cpMin--;
					while (cr.cpMax < lLineLen && (_istalnum(szBuf[cr.cpMax]) || szBuf[cr.cpMax] == _T('_')))
						cr.cpMax++;
				}
			} else {
				if (_istprint(szBuf[cr.cpMax])) {
					while (cr.cpMin && (!_istspace(szBuf[cr.cpMin-1])))
						cr.cpMin--;
					while (cr.cpMax < lLineLen && (!_istspace(szBuf[cr.cpMax])))
						cr.cpMax++;
				} else {
					while (cr.cpMin && (_istspace(szBuf[cr.cpMin-1])))
						cr.cpMin--;
					while (cr.cpMin && (!_istspace(szBuf[cr.cpMin-1])))
						cr.cpMin--;
				}
				while (cr.cpMax < lLineLen && _istspace(szBuf[cr.cpMax]) && szBuf[cr.cpMax])
					cr.cpMax++;
			}
		}
		if (bAutoSelect || cr.cpMin != cr.cpMax) {
			if (target) {
				lLineLen = MIN(cr.cpMax - cr.cpMin, MAXFIND);
				FREE(*target);
				*target = (LPTSTR)HeapAlloc(globalHeap, 0, (lLineLen+1) * sizeof(TCHAR));
				StringCchCopyN(*target, lLineLen+1, szBuf + cr.cpMin, lLineLen);
				(*target)[lLineLen] = _T('\0');
				bTaken = TRUE;
			}
			cr.cpMin += cr2.cpMin;
			cr.cpMax += cr2.cpMin;
			SetSelection(cr);
		}
		UpdateStatus(FALSE);
	}
	return bTaken;
}

#ifdef STREAMING
DWORD CALLBACK EditStreamIn(DWORD dwCookie, LPBYTE pbBuff, LONG cb, LONG *pcb)
{
	LPTSTR szBuffer = (LPTSTR)dwCookie;
	LONG lBufferLength = lstrlen(szBuffer);
	static LONG nBytesDone = 0;

	StringCchPrintf(szStatusMessage, ARRLEN(szStatusMessage), _T("Loading file... %d            "), nBytesDone);
	UpdateStatus(TRUE);

	if (*pcb == 1) nBytesDone = 0;

	if (nBytesDone == lBufferLength) {
		*pcb = 0;
		return 0;
	}

	if (cb > lBufferLength - nBytesDone) {
		cb = lBufferLength - nBytesDone;
	}

	memcpy_s(pbBuff, cb, szBuffer + nBytesDone, cb * sizeof(TCHAR));
	nBytesDone += cb;
	*pcb = cb;
	return 0;
}
#endif

/**
 * Creates the editor font (and the font for the Find dialog's text boxes).
 *
 * The font is made for the system DPI, the DPI at which the Rich Edit control lays out text
 * (see SyncEditorZoom); the stored LOGFONT's height is in pixels at 96 DPI. Stock fonts are
 * already sized for the system DPI.
 */
void SetFont(HFONT* phfnt, BOOL bPrimary) {
	LOGFONT f, logfind;
	UINT sys = GetDpiForSystem();
	if (*phfnt) DeleteObject(*phfnt);
	if (hfontfind) DeleteObject(hfontfind);
	if ((bPrimary ? options.nPrimaryFont : options.nSecondaryFont) == 0) {
		*phfnt = GetStockObject(bPrimary ? SYSTEM_FIXED_FONT : ANSI_FIXED_FONT);
		hfontfind = *phfnt;
		fontHt = -3;
	} else {
		f = (bPrimary ? options.PrimaryFont : options.SecondaryFont);
		*phfnt = CreateFontForDpi(&f, sys);
		CopyMemory((PVOID)&logfind, (CONST VOID*)(&f), sizeof(LOGFONT));
		fontHt = ScaleForDpi(f.lfHeight, sys);
		if (fontHt < 0) fontHt = -fontHt;
		logfind.lfHeight = -MulDiv(10, (int)sys, 72);	//10 pt, as dialog text boxes are
		logfind.lfWidth = 0;
		hfontfind = CreateFontIndirect(&logfind);
	}
}

BOOL SetClientFont(BOOL bPrimary) {
	HDC clientDC;
	CHARFORMAT cf;
	TCHAR szFace[MAXFONT];
	TEXTMETRIC tm;
	CHARRANGE cr;
	BOOL bUseSystem;	//the system's colours, which the editor follows by itself
	COLORREF crBack, crText;

	bUseSystem = GetEditorColors(bPrimary, &crBack, &crText);
	//if (!bPrimary && options.bSecondarySystemColour) bUseSystem = TRUE;

	if (SendMessage(client, EM_CANUNDO, 0, 0)) {
		if (options.bUndoBufferPrompt && MessageBox(hwnd, GetString(IDS_FONT_UNDO_WARNING), GetString(STR_METAPAD), MB_ICONEXCLAMATION | MB_OKCANCEL) == IDCANCEL)
			return FALSE;
	}

	SendMessage(client, EM_EXGETSEL, 0, (LPARAM)&cr);
	SendMessage(client, WM_SETREDRAW, (WPARAM)FALSE, 0);
	SetFont(&hfontmain, bPrimary);
	cf.cbSize = sizeof (cf);
	cf.dwMask = CFM_COLOR | CFM_SIZE | CFM_FACE | CFM_BOLD | CFM_CHARSET | CFM_ITALIC;

	SendMessage(client, EM_GETCHARFORMAT, TRUE, (LPARAM)&cf);
	clientDC = GetDC(client);
	SelectObject (clientDC, hfontmain);
	if (!GetTextFace(clientDC, MAXFONT, szFace))
		ReportLastError();
	StringCchCopy(cf.szFaceName, ARRLEN(cf.szFaceName), szFace);

	if (bPrimary) {
		cf.bCharSet = options.PrimaryFont.lfCharSet;
		cf.bPitchAndFamily = options.PrimaryFont.lfPitchAndFamily;
	}
	else {
		cf.bCharSet = options.SecondaryFont.lfCharSet;
		cf.bPitchAndFamily = options.SecondaryFont.lfPitchAndFamily;
	}

	if (!GetTextMetrics(clientDC, &tm))
		ReportLastError();

	cf.yHeight = MulDiv(tm.tmHeight - tm.tmInternalLeading, 1440, (int)GetDpiForSystem());	//twips: the font is for the system DPI
	cf.dwEffects = 0;
	if (tm.tmWeight == FW_BOLD) {
		cf.dwEffects |= CFE_BOLD;
	}
	if (tm.tmItalic) {
		cf.dwEffects |= CFE_ITALIC;
	}
	if (bUseSystem)
		cf.dwEffects |= CFE_AUTOCOLOR;
	else
		cf.crTextColor = crText;

	bLoading = TRUE;
	SendMessage(client, EM_SETCHARFORMAT, SCF_ALL, (LPARAM)&cf);
	bLoading = FALSE;
	ReleaseDC(client, clientDC);
	UpdateWindowText();

	SendMessage(client, EM_SETBKGNDCOLOR, (WPARAM)bUseSystem, (LPARAM)crBack);
	SendMessage(client, EM_EXSETSEL, 0, (LPARAM)&cr);
	SendMessage(client, WM_SETREDRAW, (WPARAM)TRUE, 0);
	InvalidateRect(hwnd, NULL, TRUE);
	GutterFontChanged();
	return TRUE;
}

/**
 * The editor's Text Object Model document, or NULL. Release it when done.
 */
struct ITextDocument* GetEditorDocument(void)
{
	static const IID iidTextDocument = {0x8CC497C0, 0xA1DF, 0x11CE, {0x80, 0x98, 0x00, 0xAA, 0x00, 0x47, 0xBE, 0x5D}};
	IRichEditOle* reo = NULL;
	ITextDocument* doc = NULL;

	if (client && SendMessage(client, EM_GETOLEINTERFACE, 0, (LPARAM)&reo) && reo) {
		if (FAILED(reo->lpVtbl->QueryInterface(reo, &iidTextDocument, (void**)&doc)))
			doc = NULL;
		reo->lpVtbl->Release(reo);
	}
	return doc;
}

/**
 * Colours the editor for the font in use and the theme (see GetEditorColors), as SetClientFont
 * does, but without setting the font or adding to the undo buffer: a new colour is not an edit.
 */
void SetEditorColors(void)
{
	CHARFORMAT cf;
	COLORREF crBack, crText;
	BOOL bUseSystem = GetEditorColors(bPrimaryFont, &crBack, &crText);
	BOOL bOldLoading = bLoading;
	ITextDocument* doc = GetEditorDocument();

	ZeroMemory(&cf, sizeof(cf));
	cf.cbSize = sizeof(cf);
	cf.dwMask = CFM_COLOR;
	if (bUseSystem)
		cf.dwEffects = CFE_AUTOCOLOR;
	else
		cf.crTextColor = crText;
	if (doc)
		doc->lpVtbl->Undo(doc, tomSuspend, NULL);
	bLoading = TRUE;
	SendMessage(client, EM_SETCHARFORMAT, SCF_ALL, (LPARAM)&cf);
	bLoading = bOldLoading;
	if (doc) {
		doc->lpVtbl->Undo(doc, tomResume, NULL);
		doc->lpVtbl->Release(doc);
	}
	SendMessage(client, EM_SETBKGNDCOLOR, (WPARAM)bUseSystem, (LPARAM)crBack);
}

void SetTabStops(void) {
	INT nWidth, nTmp, ct;
	PARAFORMAT pf;
	HDC clientDC;
	BOOL bOldDirty = bDirtyFile;
	CHARRANGE cr, cr2;
	LPCTSTR ts;

	bDirtyFile = TRUE;
	SendMessage(client, EM_EXGETSEL, 0, (LPARAM)&cr);
	SendMessage(client, WM_SETREDRAW, (WPARAM)FALSE, 0);
	cr2.cpMin = 0;
	cr2.cpMax = -1;
	SendMessage(client, EM_EXSETSEL, 0, (LPARAM)&cr2);

	clientDC = GetDC(client);
	SelectObject (clientDC, hfontmain);
	if (!GetCharWidth32(clientDC, (UINT)VK_SPACE, (UINT)VK_SPACE, &nWidth) && !GetCharWidth(clientDC, (UINT)VK_SPACE, (UINT)VK_SPACE, &nWidth))
		ERROROUT(GetString(IDS_CHAR_WIDTH_ERROR));
	ReleaseDC(client, clientDC);

	ZeroMemory(&pf, sizeof(pf));
	pf.cbSize = sizeof(PARAFORMAT);
	SendMessage(client, EM_GETPARAFORMAT, 0, (LPARAM)&pf);
	pf.dwMask = PFM_TABSTOPS;
	pf.cTabCount = MAX_TAB_STOPS;
	nTmp = MulDiv(nWidth * options.nTabStops, 1440, (int)GetDpiForSystem());	//twips: the font is for the system DPI
	for (ct = 0; ct < pf.cTabCount; ct++)
		pf.rgxTabs[ct] = (ct+1) * nTmp;

	ts = GetShadowBuffer(NULL);
	BookmarksBeforeSetText();	//the bookmarks keep their lines through the empty text, which hasn't them
	SendMessage(client, WM_SETTEXT, 0, (LPARAM)_T(""));
	if (!SendMessage(client, EM_SETPARAFORMAT, 0, (LPARAM)(PARAFORMAT FAR *)&pf))
		ERROROUT(GetString(IDS_PARA_FORMAT_ERROR));
	SendMessage(client, WM_SETTEXT, 0, (LPARAM)_T(""));
	SendMessage(client, WM_SETTEXT, 0, (LPARAM)ts);
	BookmarksAfterSetText();

	SendMessage(client, EM_EXSETSEL, 0, (LPARAM)&cr);
	SendMessage(client, WM_SETREDRAW, (WPARAM)TRUE, 0);
	InvalidateRect(hwnd, NULL, TRUE);
	bDirtyFile = bOldDirty;
}

void GotoLine(LONG lLine, LONG lOffset) {
	DWORD l;
	CHARRANGE cr;
	if (lLine == -1 || lOffset == -1) return;
	l = CountLines();
	if (lLine > (LONG)l) lLine = l;
	else if (lLine < 1) lLine = 1;
	l = GetCharIndex(options.bShowGotoOffset ? lOffset : 1, lLine-1, -1, NULL, NULL, &cr);
	if (options.bShowGotoOffset)
		cr.cpMax = (cr.cpMin += l);
	SetSelection(cr);
	SendMessage(client, EM_SCROLLCARET, 0, 0);
	UpdateStatus(FALSE);
}
