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
 * @file chrome.c
 * @brief The toolbar, the status bar and the window caption, and the editor's margins and zoom
 * for the window's DPI.
 */

#include "pch.h"

#ifndef TBSTYLE_FLAT
#define TBSTYLE_FLAT 0x0800
#endif


/**
 * Get status bar height.
 *
 * @return Statusbar's height if bShowStatus, 0 otherwise.
 */
int GetStatusHeight(void){
	return (bShowStatus ? nStatusHeight : 0);
}

/**
 * Get toolbar height.
 *
 * @return Toolbar's height if bShowToolbar, 0 otherwise.
 */
int GetToolbarHeight(void){
	return (bShowToolbar ? nToolbarHeight : 0);
}

/*
 * Toolbar images: glyphs of the Windows icon font (Segoe Fluent Icons, or Segoe MDL2 Assets on
 * Windows 10, which share these code points), drawn for the window's DPI so they stay sharp at
 * any scale. See CreateGlyphImageList.
 */
enum {
	TBG_NEW, TBG_OPEN, TBG_SAVE, TBG_RELOAD, TBG_TAIL, TBG_VIEWER, TBG_VIEWER2, TBG_PRINT,
	TBG_FIND, TBG_REPLACE, TBG_CUT, TBG_COPY, TBG_PASTE, TBG_UNDO, TBG_REDO,
	TBG_WORDWRAP, TBG_FONT, TBG_ONTOP, TBG_ZOOMOUT, TBG_ZOOMIN, TBG_OPTIONS, TBG_COUNT
};
static const WCHAR ToolbarGlyphs[TBG_COUNT] = {
	0xE8A5,	// Document: New
	0xE8E5,	// OpenFile: Open
	0xE74E,	// Save
	0xE72C,	// Refresh: Reload
	0xE896,	// Download, an arrow down to a line: Tail (follow the end of the file)
	0xE8A7,	// OpenInNewWindow: primary viewer
	0xE7AC,	// OpenWith: secondary viewer
	0xE749,	// Print
	0xE721,	// Search: Find
	0xE8AB,	// Switch: Replace
	0xE8C6,	// Cut
	0xE8C8,	// Copy
	0xE77F,	// Paste
	0xE7A7,	// Undo
	0xE7A6,	// Redo
	0xE751,	// ReturnKey: Word wrap
	0xE8D2,	// Font: primary/secondary font
	0xE718,	// Pin: Always on top
	0xE71F,	// ZoomOut
	0xE8A3,	// ZoomIn
	0xE713,	// Setting: Options
};
static HIMAGELIST himlToolbar = NULL, himlToolbarDisabled = NULL;
static HFONT hfontToolbar = NULL;	//the font of the toolbar's one text button, for the window's DPI

void CreateToolbar(void)
{
	// Flat: the buttons have no borders until the pointer is over them, and lines separate the groups.
	// List: a button's text is beside its image. The one button with text, Restore Default Zoom
	// ("100%"), has no image: the icon font has no glyph for a zoom of 100%, and its plain
	// magnifier looks like Find's.
	DWORD dwStyle = WS_CHILD | WS_CLIPSIBLINGS | TBSTYLE_TOOLTIPS | TBSTYLE_FLAT | TBSTYLE_LIST;
	UINT dpi = DpiForWindow(hwnd);
	int i, cxGlyph = ScaleForDpi(16, dpi);
	TCHAR szZoomReset[16] = {0};	//the button's text, with the double null that TB_ADDSTRING ends at
	HFONT hfont;
	RECT rect;

	TBBUTTON tbButtons [] = {
	{TBG_NEW, ID_MYFILE_NEW, TBSTATE_ENABLED, BTNS_BUTTON},
	{TBG_OPEN, ID_MYFILE_OPEN, TBSTATE_ENABLED, BTNS_BUTTON},
	{TBG_SAVE, ID_MYFILE_SAVE, TBSTATE_ENABLED, BTNS_BUTTON},
	{TBG_RELOAD, ID_RELOAD_CURRENT, TBSTATE_ENABLED, BTNS_BUTTON},
	{TBG_TAIL, ID_TAIL, TBSTATE_ENABLED, BTNS_CHECK},
	{0, 0, TBSTATE_ENABLED, BTNS_SEP},
	{TBG_VIEWER, ID_FILE_LAUNCHVIEWER, TBSTATE_ENABLED, BTNS_BUTTON},
	{TBG_VIEWER2, ID_LAUNCH_SECONDARY_VIEWER, TBSTATE_ENABLED, BTNS_BUTTON},
	{0, 0, TBSTATE_ENABLED, BTNS_SEP},
	{TBG_PRINT, ID_PRINT, TBSTATE_ENABLED, BTNS_BUTTON},
	{0, 0, TBSTATE_ENABLED, BTNS_SEP},
	{TBG_FIND, ID_FIND, TBSTATE_ENABLED, BTNS_BUTTON},
	{TBG_REPLACE, ID_REPLACE, TBSTATE_ENABLED, BTNS_BUTTON},
	{0, 0, TBSTATE_ENABLED, BTNS_SEP},
	{TBG_CUT, ID_MYEDIT_CUT, TBSTATE_ENABLED, BTNS_BUTTON},
	{TBG_COPY, ID_MYEDIT_COPY, TBSTATE_ENABLED, BTNS_BUTTON},
	{TBG_PASTE, ID_MYEDIT_PASTE, TBSTATE_ENABLED, BTNS_BUTTON},
	{0, 0, TBSTATE_ENABLED, BTNS_SEP},
	{TBG_UNDO, ID_MYEDIT_UNDO, TBSTATE_ENABLED, BTNS_BUTTON},
	{TBG_REDO, ID_MYEDIT_REDO, TBSTATE_ENABLED, BTNS_BUTTON},
	{0, 0, TBSTATE_ENABLED, BTNS_SEP},
	{TBG_WORDWRAP, ID_EDIT_WORDWRAP, TBSTATE_ENABLED, BTNS_CHECK},
	{TBG_FONT, ID_FONT_PRIMARY, TBSTATE_ENABLED, BTNS_BUTTON},
	{TBG_ONTOP, ID_ALWAYSONTOP, TBSTATE_ENABLED, BTNS_BUTTON},
	{0, 0, TBSTATE_ENABLED, BTNS_SEP},
	{TBG_ZOOMOUT, ID_ZOOM_OUT, TBSTATE_ENABLED, BTNS_BUTTON},
	{TBG_ZOOMIN, ID_ZOOM_IN, TBSTATE_ENABLED, BTNS_BUTTON},
	{I_IMAGENONE, ID_ZOOM_RESET, TBSTATE_ENABLED, BTNS_BUTTON | BTNS_SHOWTEXT | BTNS_AUTOSIZE},
	{0, 0, TBSTATE_ENABLED, BTNS_SEP},
	{TBG_OPTIONS, ID_VIEW_OPTIONS, TBSTATE_ENABLED, BTNS_BUTTON},
	};

	for (i = 0; i < (int)ARRAYSIZE(tbButtons); i++) {
		if (tbButtons[i].fsStyle & BTNS_SEP)
			tbButtons[i].iBitmap = ScaleForDpi(8, dpi);	//separator width
		// No text: with mixed buttons a button's text is also its tooltip, and string 0 is
		// the zoom button's. These take their tooltips from TTN_NEEDTEXT.
		tbButtons[i].iString = (tbButtons[i].fsStyle & BTNS_SHOWTEXT) ? 0 : -1;
	}
	StringCchPrintf(szZoomReset, ARRLEN(szZoomReset) - 1, GetString(IDS_ZOOM_PERCENT), 100);

	// The toolbar does not own its image lists. The one these replace belonged to a toolbar that is gone.
	if (himlToolbar) ImageList_Destroy(himlToolbar);
	if (himlToolbarDisabled) ImageList_Destroy(himlToolbarDisabled);
	himlToolbar = CreateGlyphImageList(ToolbarGlyphs, TBG_COUNT, cxGlyph, ThemeColor(TC_CHROME_TEXT));
	himlToolbarDisabled = CreateGlyphImageList(ToolbarGlyphs, TBG_COUNT, cxGlyph, ThemeColor(TC_CHROME_TEXT_DISABLED));

	toolbar = CreateWindowEx(0, TOOLBARCLASSNAME, NULL, dwStyle, 0, 0, 0, 0,
		hwnd, (HMENU)ID_TOOLBAR, hinstThis, NULL);
	if (!toolbar) {
		ReportLastError();
		return;
	}
	SendMessage(toolbar, TB_BUTTONSTRUCTSIZE, (WPARAM)sizeof(TBBUTTON), 0);
	SendMessage(toolbar, TB_SETEXTENDEDSTYLE, 0, (LPARAM)TBSTYLE_EX_MIXEDBUTTONS);	//only BTNS_SHOWTEXT buttons show their text
	if ((hfont = CreateStatusFontForDpi(dpi)) != NULL) {
		SendMessage(toolbar, WM_SETFONT, (WPARAM)hfont, FALSE);
		if (hfontToolbar) DeleteObject(hfontToolbar);	//the old toolbar's, which is gone
		hfontToolbar = hfont;
	}
	SendMessage(toolbar, TB_ADDSTRING, 0, (LPARAM)szZoomReset);	//string 0
	SendMessage(toolbar, TB_SETIMAGELIST, 0, (LPARAM)himlToolbar);
	SendMessage(toolbar, TB_SETDISABLEDIMAGELIST, 0, (LPARAM)himlToolbarDisabled);
	SendMessage(toolbar, TB_SETPADDING, 0, MAKELPARAM(ScaleForDpi(7, dpi), ScaleForDpi(6, dpi)));
	SendMessage(toolbar, TB_SETINDENT, (WPARAM)ScaleForDpi(4, dpi), 0);	//the left margin
	SendMessage(toolbar, TB_ADDBUTTONS, (WPARAM)ARRAYSIZE(tbButtons), (LPARAM)tbButtons);
	SendMessage(toolbar, TB_AUTOSIZE, 0, 0);
	if (bShowToolbar)
		ShowWindow(toolbar, SW_SHOW);

	GetWindowRect(toolbar, &rect);
	nToolbarHeight = rect.bottom - rect.top;
}

static HFONT hfontStatus = NULL;	//the status bar's font, for the window's DPI
static int nStatusCharWidth = 0;	//width of a digit in hfontStatus: the unit of the status bar's pane widths
static int nZoomPaneWidth = 0;		//the zoom pane's width: room for the widest zoom, so it doesn't move as the zoom changes

/** The zoom pane's text: the zoom in percent. */
static void FormatZoomPane(LPTSTR sz, size_t cch, int nPercent)
{
	StringCchCopy(sz, cch, _T(" "));
	StringCchPrintf(sz + 1, cch - 1, GetString(IDS_ZOOM_PERCENT), nPercent);
}

/**
 * Gives the status bar the system's status bar font, for the window's DPI, and measures it.
 */
void SetStatusbarFont(void)
{
	UINT dpi = DpiForWindow(hwnd);
	HFONT hfont, hfontOld;
	RECT rect;
	SIZE sz;
	HDC dc;
	TCHAR szZoom[16];

	if ((hfont = CreateStatusFontForDpi(dpi)) == NULL) return;
	SendMessage(status, WM_SETFONT, (WPARAM)hfont, FALSE);
	if (hfontStatus) DeleteObject(hfontStatus);
	hfontStatus = hfont;

	SendMessage(status, WM_SIZE, 0, 0);	//the status bar takes its height from its font
	GetWindowRect(status, &rect);
	nStatusHeight = rect.bottom - rect.top - ScaleForDpi(5, dpi);

	dc = GetDC(status);
	hfontOld = (HFONT)SelectObject(dc, hfontStatus);
	nStatusCharWidth = GetTextExtentPoint32(dc, _T("0"), 1, &sz) ? sz.cx : ScaleForDpi(6, dpi);
	FormatZoomPane(szZoom, ARRLEN(szZoom), ZOOM_MAX);
	nZoomPaneWidth = (GetTextExtentPoint32(dc, szZoom, lstrlen(szZoom), &sz) ? sz.cx : 5 * nStatusCharWidth) + 2 * nStatusCharWidth;
	SelectObject(dc, hfontOld);
	ReleaseDC(status, dc);

	nFormat &= ~(1 << 30);	//measure the encoding pane again
	InvalidateRect(status, NULL, TRUE);
}

void CreateStatusbar(void)
{
	int nPaneSizes[NUMSTATPANES] = {0};

	status = CreateWindowEx(
		WS_EX_DLGMODALFRAME,
		STATUSCLASSNAME,
		_T(""),
		WS_VISIBLE | WS_CHILD | WS_CLIPSIBLINGS | SBT_NOBORDERS | SBARS_SIZEGRIP,
		0, 0, 0, 0,
		hwnd,
		(HMENU) ID_STATUSBAR,
		hinstThis,
		NULL);

	ThemeStatusbar(status);
	SetStatusbarFont();
	SendMessage(status, SB_SETPARTS, NUMSTATPANES, (DWORD_PTR)(LPINT)nPaneSizes);
}

/**
 * Sets the editor's left margin: the selection margin, in pixels at 96 DPI, for the window's DPI.
 */
void SetEditorMargins(void)
{
	SendMessage(client, EM_SETMARGINS, (WPARAM)EC_LEFTMARGIN, MAKELPARAM(ScaleForDpi(options.nSelectionMarginWidth, DpiForWindow(hwnd)), 0));
}

static int nZoom = 100;	//the user's zoom, in percent (ZOOM_MIN to ZOOM_MAX). Not saved: each window starts at 100%.

/**
 * Zooms the editor by the user's zoom, and by the window's DPI over the system DPI.
 *
 * The Rich Edit control turns point sizes into pixels at the system DPI (the DPI of the main
 * monitor when the user signed in), whatever monitor it is on. Zooming by the window's DPI over
 * that keeps the text the right size on a monitor whose DPI differs, without setting the text
 * again, which would empty the undo buffer.
 */
void SyncEditorZoom(void)
{
	int num, den, a, b, t;

	if (!client)
		return;
	num = nZoom * (int)DpiForWindow(hwnd);
	den = 100 * (int)GetDpiForSystem();
	for (a = num, b = den; b; t = a % b, a = b, b = t) ;	//greatest common divisor
	num /= a;
	den /= a;
	SendMessage(client, EM_SETZOOM, (WPARAM)(num == den ? 0 : num), (LPARAM)(num == den ? 0 : den));
}

/**
 * Zooms the editor again if it lost its zoom: the Rich Edit control sets its zoom back to none
 * when all of its text is replaced (a file loaded, the font changed).
 */
void KeepEditorZoom(void)
{
	int num = 0, den = 0;

	if (!client)
		return;
	SendMessage(client, EM_GETZOOM, (WPARAM)&num, (LPARAM)&den);
	if (num <= 0 || den <= 0) num = den = 1;	//0/0: no zoom
	if ((LONGLONG)num * 100 * GetDpiForSystem() != (LONGLONG)den * nZoom * DpiForWindow(hwnd))
		SyncEditorZoom();
}

/** The user's zoom, in percent. */
int GetZoom(void)
{
	return nZoom;
}

/** Sets the user's zoom, in percent, within ZOOM_MIN and ZOOM_MAX. */
void SetZoom(int nPercent)
{
	nPercent = MAX(ZOOM_MIN, MIN(nPercent, ZOOM_MAX));
	if (nPercent == nZoom)
		return;
	nZoom = nPercent;
	SyncEditorZoom();
	UpdateStatus(TRUE);
}

/** Zooms in (nSteps > 0) or out (nSteps < 0) by ZOOM_STEP for each step. */
void ZoomBy(int nSteps)
{
	SetZoom((nZoom / ZOOM_STEP + nSteps) * ZOOM_STEP);
}

/** A height in the editor's font, in pixels, at the size the editor draws it (see SyncEditorZoom). */
int ScaleForEditorZoom(int n)
{
	int num = 0, den = 0;

	if (client)
		SendMessage(client, EM_GETZOOM, (WPARAM)&num, (LPARAM)&den);
	return (num > 0 && den > 0) ? MulDiv(n, num, den) : n;	//0/0: no zoom
}

/**
 * Sets the main window's icons at the sizes for its DPI. Called when the window is created and
 * when its DPI changes.
 */
void SetMainWindowIcon(void)
{
	if (hwnd) SetWindowIconsForDpi(hwnd, hinstThis, MAKEINTRESOURCEW(IDI_PAD), DpiForWindow(hwnd));
}

/**
 * Rebuilds what depends on the window's DPI, the system colours or the system fonts: toolbar
 * glyphs, status bar font, editor margin and zoom. Then lays out the window again.
 */
void RefreshChrome(void)
{
	RECT rect;

	if (toolbar && IsWindow(toolbar)) {
		DestroyWindow(toolbar);
		toolbar = NULL;
		CreateToolbar();
	}
	if (status && IsWindow(status))
		SetStatusbarFont();
	if (client) {
		SetEditorMargins();
		SyncEditorZoom();
	}
	GetClientRect(hwnd, &rect);
	SendMessage(hwnd, WM_SIZE, SIZE_RESTORED, MAKELPARAM(rect.right, rect.bottom));
	UpdateStatus(TRUE);
}

/**
 * Frees the window icons, toolbar images and status bar font, detaching them first from the
 * windows, which may outlive this call while the main window is destroyed.
 */
void FreeChrome(void)
{
	if (toolbar && IsWindow(toolbar)) {
		SendMessage(toolbar, TB_SETIMAGELIST, 0, 0);
		SendMessage(toolbar, TB_SETDISABLEDIMAGELIST, 0, 0);
		SendMessage(toolbar, WM_SETFONT, 0, FALSE);
	}
	if (status && IsWindow(status))
		SendMessage(status, WM_SETFONT, 0, FALSE);
	if (himlToolbar) ImageList_Destroy(himlToolbar);
	if (himlToolbarDisabled) ImageList_Destroy(himlToolbarDisabled);
	if (hfontToolbar) DeleteObject(hfontToolbar);
	if (hfontStatus) DeleteObject(hfontStatus);
	himlToolbar = himlToolbarDisabled = NULL;
	hfontToolbar = hfontStatus = NULL;
	if (hwnd && IsWindow(hwnd))
		FreeWindowIcons(hwnd);
	FreeDpiResources();
}

void UpdateWindowText(void) {
	LPCTSTR szBuffer = GetShadowBuffer(NULL);
	bLoading = TRUE;
	RestoreClientView(0, FALSE, TRUE, TRUE);
	SetTabStops();
	SetWindowText(client, szBuffer);
	bLoading = FALSE;
	SendMessage(client, EM_EMPTYUNDOBUFFER, 0, 0);
	UpdateStatus(TRUE);
	RestoreClientView(0, TRUE, TRUE, TRUE);
	InvalidateRect(client, NULL, TRUE);
}

/**
 * Updates window title to reflect current working file's name and state.
 */
void UpdateCaption(void) {
	USHORT u;
	LPTSTR sz = NULL;
	size_t cch;	//the room for the caption after szCaptionFile's first 8 characters
	if (!szCaptionFile) {
		if (szFile && *szFile){
			GetReadableFilename(szFile, &sz);
			SSTRCPYAO(szCaptionFile, sz, 32, 8);
			FREE(sz);
			cch = lstrlen(szCaptionFile+8) + 32;
			if (!options.bCaptionDir && (sz = lstrrchr(szCaptionFile+8, _T('\\'))))
				StringCchCopy(szCaptionFile+8, cch, sz+1);
		} else {
			SSTRCPYAO(szCaptionFile, GetString(IDS_NEW_FILE), 32, 8);
			cch = lstrlen(szCaptionFile+8) + 32;
		}
		szCaptionFile[5] = szCaptionFile[7] = _T(' ');
		szCaptionFile[6] = _T('*');
		u = (USHORT)lstrlen(szCaptionFile+8);
		*((LPWORD)szCaptionFile+1) = u;
		StringCchCat(szCaptionFile+8, cch, GetString(STR_CAPTION_FILE));
		*((LPWORD)szCaptionFile) = (USHORT)lstrlen(szCaptionFile+8) - u - 1;
		StringCchCat(szCaptionFile+8, cch, GetString(IDS_READONLY_INDICATOR));
		szCaptionFile[u + 8 + *((LPWORD)szCaptionFile)] = _T('\0');
	}
	u = *((LPWORD)szCaptionFile+1) + 8;
	szCaptionFile[u] = _T(' ');
	if (bReadOnly) 
		szCaptionFile[u + *((LPWORD)szCaptionFile)] = _T(' ');
	SetWindowText(hwnd, szCaptionFile + (bDirtyFile ? 5 : 8));
	szCaptionFile[u] = _T('\0');
	szCaptionFile[u + *((LPWORD)szCaptionFile)] = _T('\0');
}

void QueueUpdateStatus(){
	if (!tmrUpdate)
		tmrUpdate = SetTimer(hwnd, IDT_UPDATE, 16, NULL);
	else if (updateThrottle - GetTickCount() < THROTTLEMAX)
		updateThrottle += MIN(updateTime/2, 96);
}

void UpdateStatus(BOOL refresh) {
	static TCHAR szPane[48];
	TCHAR szLines[24];
	static CHARRANGE oldcr = {0}, ecr = {0};
	static int nPaneSizes[NUMSTATPANES] = {0};
	int txtScale;
	static BYTE chkhash[32];
	int tpsz[NUMSTATPANES] = {0};
	DWORD i, j, st, bytes, chars;
	LONG lLine = -1, lLines, lCol;
	BOOL full = TRUE, statup = FALSE, oldDirty = bDirtyFile;
	CHARRANGE cr;
	LPCTSTR szBuf;
	HDC dc;
	HFONT hfontOld;
	SIZE sz;

	if (!bStarted) return;
	bDirtyStatus |= refresh;
	KillTimer(hwnd, IDT_UPDATE);
	tmrUpdate = 0;
	st = GetTickCount();
	if (st < updateThrottle && (i = updateThrottle - st) < THROTTLEMAX*4) {
		//printf("\n++++%d", (updateThrottle - st));
		full = FALSE;
	}
	txtScale = nStatusCharWidth ? nStatusCharWidth : 6;
	//printf("\n....%d", updateTime);

	if (full) {
		if (bDirtyStatus){
			if (status && bShowStatus){
				//printf("F");
				if (!((nFormat >> 30) & 1)) {
					StringCchCopy(szPane, ARRLEN(szPane), _T("  "));
					if (nFormat >> 31)
						StringCchPrintf(szPane+2, ARRLEN(szPane)-2, GetString(FC_ENC_CODEPAGE), (WORD)nFormat);
					else
						StringCchCopy(szPane+2, ARRLEN(szPane)-2, GetString((WORD)nFormat));
					StringCchCat(szPane+3, ARRLEN(szPane)-3, _T(" "));
					StringCchCat(szPane+4, ARRLEN(szPane)-4, GetString((nFormat >> 16) & 0xfff));
					dc = GetDC(status);
					hfontOld = (HFONT)SelectObject(dc, hfontStatus);
					GetTextExtentPoint32(dc, szPane, lstrlen(szPane), &sz);
					nPaneSizes[SBPANE_TYPE] = sz.cx + txtScale * 2;
					SelectObject(dc, hfontOld);
					ReleaseDC(status, dc);
					SendMessage(status, SB_SETTEXT, (WPARAM) SBPANE_TYPE, (LPARAM)(LPTSTR)szPane);
					nFormat |= (1<<30);
				}
				if (!bLoading) {
					StringCchPrintf(szPane, ARRLEN(szPane), GetString(IDS_STATFMT_BYTES), FormatNumber(bytes = CalcTextSize(NULL, NULL, 0, nFormat, TRUE, &chars), options.bDigitGrp, 0));
					nPaneSizes[SBPANE_SIZE] = txtScale * (lstrlen(szPane) - 1);
					SendMessage(status, SB_SETTEXT, (WPARAM) SBPANE_SIZE, (LPARAM)(LPTSTR)szPane);
					szBuf = GetShadowBuffer(&i);
					StringCchPrintf(szPane, ARRLEN(szPane), GetString(IDS_STATFMT_WORDS), FormatNumber(szBuf ? CountWords(szBuf, i) : 0, options.bDigitGrp, 0));
					nPaneSizes[SBPANE_WORDS] = txtScale * (lstrlen(szPane) - 1);
					SendMessage(status, SB_SETTEXT, (WPARAM) SBPANE_WORDS, (LPARAM)(LPTSTR)szPane);
				}
				statup = TRUE;
			} else
				chars = GetTextChars(NULL);

			if (!bLoading) {
				bDirtyFile = TRUE;
				if (chars == savedChars && (!chars || savedFormat == (nFormat & 0x8fffffff))) {
					if (!chars) bDirtyFile = FALSE;
					else {
						j = 32 / sizeof(TCHAR);
						szBuf = GetShadowRange(0, j, -1, &i, NULL);
						if (!memcmp(szBuf, savedHead, i * sizeof(TCHAR))) {
							szBuf = GetShadowRange(chars < j ? 0 : chars-j, chars, -1, &i, NULL);
							if (!memcmp(szBuf, savedFoot, i * sizeof(TCHAR))) {
								if ((chars *= sizeof(TCHAR)) <= 64) bDirtyFile = FALSE;
								else {
									szBuf = GetShadowBuffer(&i);
									EvaHash(((LPBYTE)szBuf)+32, chars-64, chkhash);
									if (!memcmp(savedHash, chkhash, 32))
										bDirtyFile = FALSE;
								}
							}
						}
					}
				}
			}

			if (!szCaptionFile || oldDirty != bDirtyFile)
				UpdateCaption();

			if (toolbar && bShowToolbar) {
				SendMessage(toolbar, TB_CHECKBUTTON, (WPARAM)ID_EDIT_WORDWRAP, MAKELONG(bWordWrap, 0));
				SendMessage(toolbar, TB_CHECKBUTTON, (WPARAM)ID_FONT_PRIMARY, MAKELONG(bPrimaryFont, 0));
				SendMessage(toolbar, TB_CHECKBUTTON, (WPARAM)ID_ALWAYSONTOP, MAKELONG(bAlwaysOnTop, 0));
				SendMessage(toolbar, TB_ENABLEBUTTON, (WPARAM)ID_RELOAD_CURRENT, MAKELONG(SCNUL(szFile)[0] != _T('\0'), 0));
				SendMessage(toolbar, TB_ENABLEBUTTON, (WPARAM)ID_TAIL, MAKELONG(SCNUL(szFile)[0] != _T('\0'), 0));
				SendMessage(toolbar, TB_CHECKBUTTON, (WPARAM)ID_TAIL, MAKELONG(IsTailing(), 0));
				SendMessage(toolbar, TB_ENABLEBUTTON, (WPARAM)ID_MYEDIT_UNDO, MAKELONG(!IsTailing() && SendMessage(client, EM_CANUNDO, 0, 0), 0));
				SendMessage(toolbar, TB_ENABLEBUTTON, (WPARAM)ID_MYEDIT_REDO, MAKELONG(!IsTailing() && SendMessage(client, EM_CANREDO, 0, 0), 0));
				SendMessage(toolbar, TB_ENABLEBUTTON, (WPARAM)ID_REPLACE, MAKELONG(!IsTailing(), 0));
				SendMessage(toolbar, TB_ENABLEBUTTON, (WPARAM)ID_ZOOM_IN, MAKELONG(nZoom < ZOOM_MAX, 0));
				SendMessage(toolbar, TB_ENABLEBUTTON, (WPARAM)ID_ZOOM_OUT, MAKELONG(nZoom > ZOOM_MIN, 0));
				SendMessage(toolbar, TB_ENABLEBUTTON, (WPARAM)ID_ZOOM_RESET, MAKELONG(nZoom != 100, 0));
			}
		}
	}
	if (bDirtyStatus) {
		//printf("D");
		if (bInsertMode) 	StringCchCopy(szPane, ARRLEN(szPane), GetString(IDS_STATFMT_INS));
		else 				StringCchCopy(szPane, ARRLEN(szPane), GetString(IDS_STATFMT_OVR));
		nPaneSizes[SBPANE_INS] = 4 * txtScale + ScaleForDpi(7, DpiForWindow(hwnd));
		SendMessage(status, SB_SETTEXT, (WPARAM) SBPANE_INS, (LPARAM)(LPTSTR)szPane);
		FormatZoomPane(szPane, ARRLEN(szPane), nZoom);
		nPaneSizes[SBPANE_ZOOM] = nZoomPaneWidth ? nZoomPaneWidth : 7 * txtScale;
		SendMessage(status, SB_SETTEXT, (WPARAM) SBPANE_ZOOM, (LPARAM)(LPTSTR)szPane);
		statup = TRUE;
	}

	if (!bLoading && ((status && bShowStatus) || (full && toolbar && bShowToolbar))){
		lCol = GetColNum(-1, -1, NULL, &lLine, &cr);
		if (full && toolbar && bShowToolbar) {
			SendMessage(toolbar, TB_ENABLEBUTTON, (WPARAM)ID_MYEDIT_CUT, MAKELONG((cr.cpMin != cr.cpMax && !IsTailing()), 0));
			SendMessage(toolbar, TB_ENABLEBUTTON, (WPARAM)ID_MYEDIT_COPY, MAKELONG((cr.cpMin != cr.cpMax), 0));
			SendMessage(toolbar, TB_ENABLEBUTTON, (WPARAM)ID_MYEDIT_PASTE, MAKELONG(IsClipboardFormatAvailable(_CF_TEXT) && !IsTailing(), 0));
		}
	}
	if (status && bShowStatus && (bDirtyStatus || cr.cpMin != oldcr.cpMin || cr.cpMax != oldcr.cpMax)) {
		if (!bLoading) {
			//printf("s");
			oldcr = full ? cr : ecr;
			// Lines end with a line ending: a line that word wrap puts on several rows is one line (lines.c).
			StringCchCopy(szLines, ARRLEN(szLines), FormatNumber(CountLines(), options.bDigitGrp, 0));
			StringCchPrintf(szPane, ARRLEN(szPane), GetString(IDS_STATFMT_LINES), szLines);
			SendMessage(status, SB_SETTEXT, (WPARAM) SBPANE_LINES, (LPARAM)(LPTSTR)szPane);
			nPaneSizes[SBPANE_LINES] = txtScale * (lstrlen(szPane) - 1);
			StringCchPrintf(szPane, ARRLEN(szPane), GetString(IDS_STATFMT_CARETLINE), FormatNumber(lLine+1, options.bDigitGrp, 0));
			SendMessage(status, SB_SETTEXT, (WPARAM) SBPANE_LINE, (LPARAM)(LPTSTR)szPane);
			// As wide as the last line's number needs, so the cell doesn't change width as the caret moves.
			nPaneSizes[SBPANE_LINE] = txtScale * (lstrlen(szPane) + MAX(lstrlen(szLines) - lstrlen(FormatNumber(lLine+1, options.bDigitGrp, 0)), 0));
			StringCchPrintf(szPane, ARRLEN(szPane), GetString(IDS_STATFMT_COL), lCol);
			SendMessage(status, SB_SETTEXT, (WPARAM) SBPANE_COL, (LPARAM)(LPTSTR)szPane);
			nPaneSizes[SBPANE_COL] = txtScale * lstrlen(szPane) + ScaleForDpi(2, DpiForWindow(hwnd));

			if (cr.cpMax > cr.cpMin) {
				TCHAR szSel[64];	//the selection's lines and characters
				DWORD nSelChars = 0, nSelLen;
				size_t cch;

				*szPane = 0;
				if (full) {
					StringCchPrintf(szPane, ARRLEN(szPane), GetString(IDS_STATFMT_BYTES), FormatNumber(CalcTextSize(NULL, &cr, 0, nFormat, FALSE, NULL), options.bDigitGrp, 0));
					szBuf = GetShadowRange(cr.cpMin, cr.cpMax, -1, &nSelLen, NULL);
					nSelChars = CountFileChars(szBuf, szBuf ? nSelLen : 0, (WORD)((nFormat >> 16) & 0xfff));
				}
				i = GetColNum(cr.cpMin, -1, NULL, &lLine, NULL);
				j = GetColNum(cr.cpMax, -1, NULL, &lLines, NULL);
				StringCchPrintf(szSel, ARRLEN(szSel), GetString(IDS_STATFMT_LINES), FormatNumber(lLines-lLine+1, options.bDigitGrp, 0));
				if (full) {	//in the lines' %s, so that a language plugin's IDS_STATFMT_SEL still fits
					cch = lstrlen(szSel);
					StringCchPrintf(szSel + cch, ARRLEN(szSel) - cch, GetString(IDS_STATFMT_CHARS), FormatNumber(nSelChars, options.bDigitGrp, 0));
				}
				StringCchPrintf(szStatusMessage, ARRLEN(szStatusMessage), GetString(IDS_STATFMT_SEL), FormatNumber(lLine+1, options.bDigitGrp, 0), i, FormatNumber(lLines+1, options.bDigitGrp, 1), j, szSel, szPane);
			} else
				*szStatusMessage = 0;
		}
		nPaneSizes[SBPANE_MESSAGE] = txtScale * (lstrlen(szStatusMessage) + 5);
		SendMessage(status, SB_SETTEXT, (WPARAM) SBPANE_MESSAGE | SBT_NOBORDERS, (LPARAM)szStatusMessage);
		statup = TRUE;
	}
	if (statup) {
		//printf("u");
		for (i = 0; i < NUMSTATPANES; i++)
			tpsz[i] = (i ? tpsz[i-1] : 0) + nPaneSizes[i];
		SendMessage(status, SB_SETPARTS, NUMSTATPANES, (DWORD_PTR)(LPINT)tpsz);
	}

	if (full){
		bDirtyStatus = FALSE;
		updateTime = (i = GetTickCount()) - st;
		updateThrottle = i + updateTime;
		//printf("\n%d", (int)(updateTime / 2));
	} else
		tmrUpdate = SetTimer(hwnd, IDT_UPDATE, 64, NULL);
}
