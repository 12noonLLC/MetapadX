/****************************************************************************/
/*                                                                          */
/*   Metapad X                                                              */
/*                                                                          */
/*   Copyright (C) 2026 12noon LLC                                          */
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
 * @file gutter.c
 * @brief The gutter: a panel at the editor's left with the number of each line in view
 * (Options > Show Line Numbers) and a marker beside each bookmarked line (bookmarks.c), and the
 * layout of the editor beside it. It is shown while line numbers are on or there are bookmarks.
 *
 * The numbers count lines as the status bar and Go To Line do (lines.c): a line that word wrap
 * puts on several rows is one line, with its number on its first row and a dot on the others.
 * They are drawn in the editor's font, at the editor's zoom, level with the text. Clicking a
 * number selects its line; dragging selects lines; Shift+click selects from the line where the
 * selection starts.
 *
 * The Rich Edit control scrolls and redraws without telling its parent, so the gutter checks
 * the editor after each message the editor handles (GutterEditProc) and redraws when the
 * lines in view, the caret's line, the text's length or the zoom changed.
 */

#include "pch.h"

#define GUTTER_CLASS		_T("MetapadXGutter")
#define WM_GUTTER_LAYOUT	(WM_APP + 1)	//lay the editor out again: the gutter needs another width

/** What the editor shows, as far as the gutter is concerned. */
typedef struct {
	LONG firstRow;			//the first row in view
	LONG firstTop;			//its top, in the editor's coordinates: it moves when the editor scrolls by pixels
	LONG caretLine;			//the caret's line, whose number stands out
	LONG chars;				//the text's length: lines come and go with it
	int zoomNum, zoomDen;	//the editor's zoom: Ctrl+wheel, and the window's DPI (see SyncEditorZoom)
} EditorView;

static HWND gutter = NULL;
static int nGutterWidth = 0;		//as laid out; 0 while the gutter is hidden
static EditorView shown;			//what the numbers on screen were drawn for
static BOOL bEditorDraws = TRUE;	//FALSE while the editor does not draw (WM_SETREDRAW): it is being changed in bulk
static BOOL bEditorRelaid = FALSE;	//the editor's lines may all have moved: its size, font, wrapping or text changed
static HFONT hfontGutter = NULL;	//the editor's font at the editor's zoom
static HFONT hfontGutterFrom = NULL;	//the editor font that hfontGutter was made from
static int nFontZoomNum = 0, nFontZoomDen = 0;	//and the zoom
static LONG lDragAnchor = -1;		//while lines are selected by dragging over the gutter: the line the drag began on
static HIMAGELIST himlMark = NULL;	//the bookmark marker, at nMarkSize pixels in crMark
static int nMarkSize = 0;
static COLORREF crMark = 0;
static int nAsking = 0;				//while the gutter asks the editor about its text, or highlights are applied (IgnoreEditor): GutterEditProc doesn't follow these messages

static void GetEditorZoom(int* num, int* den)
{
	int n = 0, d = 0;

	nAsking++;
	SendMessage(client, EM_GETZOOM, (WPARAM)&n, (LPARAM)&d);
	nAsking--;
	if (n <= 0 || d <= 0) n = d = 1;	//0/0: no zoom
	*num = n;
	*den = d;
}

static void GetEditorView(EditorView* view)
{
	EditorView v;
	POINT pt = {0, 0};
	CHARRANGE cr;

	nAsking++;
	v.firstRow = (LONG)SendMessage(client, EM_GETFIRSTVISIBLELINE, 0, 0);
	SendMessage(client, EM_POSFROMCHAR, (WPARAM)&pt, SendMessage(client, EM_LINEINDEX, (WPARAM)v.firstRow, 0));
	v.firstTop = pt.y;
	SendMessage(client, EM_EXGETSEL, 0, (LPARAM)&cr);
	v.caretLine = LineFromChar(cr.cpMax);	//the status bar's line
	v.chars = (LONG)GetTextChars(NULL);
	GetEditorZoom(&v.zoomNum, &v.zoomDen);
	nAsking--;
	*view = v;
}

/**
 * The font for the numbers: the editor's, at the size the editor draws it. The editor font is
 * made for the system DPI, and the editor zooms it for the window's DPI and the user's zoom.
 */
static HFONT GutterFont(void)
{
	LOGFONT lf;
	int num, den;

	GetEditorZoom(&num, &den);
	if (hfontGutter && hfontGutterFrom == hfontmain && num == nFontZoomNum && den == nFontZoomDen)
		return hfontGutter;
	if (hfontGutter) DeleteObject(hfontGutter);
	hfontGutter = NULL;
	if (!hfontmain || !GetObject(hfontmain, sizeof(lf), &lf))
		return (HFONT)GetStockObject(DEFAULT_GUI_FONT);
	lf.lfHeight = MulDiv(lf.lfHeight, num, den);
	lf.lfWidth = MulDiv(lf.lfWidth, num, den);
	lf.lfWeight = FW_NORMAL;
	lf.lfItalic = lf.lfUnderline = lf.lfStrikeOut = FALSE;
	hfontGutter = CreateFontIndirect(&lf);
	hfontGutterFrom = hfontmain;
	nFontZoomNum = num;
	nFontZoomDen = den;
	return hfontGutter ? hfontGutter : (HFONT)GetStockObject(DEFAULT_GUI_FONT);
}

/** The bookmark marker's size, for a digit of the numbers' font: two thirds of a line's height. */
static int MarkSize(SIZE digit)
{
	return MAX(digit.cy * 2 / 3, 6);
}

/**
 * The gutter's width: while there are bookmarks, a column for their markers, with half a digit's
 * width either side; and with line numbers on, the digits of the line count (two at least), a
 * digit's width of margin before them, and half after.
 */
static int GutterWidthFor(LONG lines, SIZE digit)
{
	int digits, width = 0;

	if (HasBookmarks())
		width += MarkSize(digit) + digit.cx;
	if (bLineNumbers) {
		for (digits = 1; lines >= 10; lines /= 10)
			digits++;
		width += (MAX(digits, 2) + 1) * digit.cx + digit.cx / 2;
	}
	return width;
}

/** The bookmark marker, a Fluent glyph (CircleFill), at size pixels in the theme's colour. */
static HIMAGELIST MarkImage(int size)
{
	static const WCHAR glyph[] = {0xEA3B};
	COLORREF color = ThemeColor(TC_BOOKMARK);

	if (himlMark && size == nMarkSize && color == crMark)
		return himlMark;
	if (himlMark)
		ImageList_Destroy(himlMark);
	himlMark = CreateGlyphImageList(glyph, 1, size, color);
	nMarkSize = size;
	crMark = color;
	return himlMark;
}

/** The width the gutter needs now, or 0 if it is hidden. */
static int MeasureGutter(void)
{
	HDC dc;
	HFONT fontOld;
	SIZE digit = {0, 0};
	LONG lines;

	if ((!bLineNumbers && !HasBookmarks()) || !gutter || !client)
		return 0;
	dc = GetDC(gutter);
	fontOld = (HFONT)SelectObject(dc, GutterFont());
	GetTextExtentPoint32(dc, _T("0"), 1, &digit);
	SelectObject(dc, fontOld);
	ReleaseDC(gutter, dc);
	nAsking++;
	lines = CountLines();
	nAsking--;
	return GutterWidthFor(lines, digit);
}

static void GutterColors(COLORREF* back, COLORREF* text, COLORREF* caretText)
{
	*back = ThemeColor(TC_GUTTER);
	*text = ThemeColor(TC_GUTTER_TEXT);
	*caretText = ThemeColor(TC_GUTTER_TEXT_CARET);
}

/** The mark on a row that word wrap put the rest of a line on: a middle dot, where a number's last digit goes. */
static const WCHAR szWrapMark[] = L"\x00B7";

static void PaintGutter(HDC dc, int width, int height)
{
	RECT rc, rcEditor;
	POINT pt, origin = {0, 0};
	SIZE digit = {0, 0};
	TCHAR sz[16];
	COLORREF back, text, caretText;
	HFONT fontOld;
	HIMAGELIST himl = NULL;
	LONG row, rows, line, lines, cp, cpNext;
	int mark = 0;

	GutterColors(&back, &text, &caretText);
	SetRect(&rc, 0, 0, width, height);
	SetBkColor(dc, back);
	ExtTextOut(dc, 0, 0, ETO_OPAQUE, &rc, NULL, 0, NULL);	//fills rc with the background colour
	if (!client)
		return;

	GetEditorView(&shown);
	fontOld = (HFONT)SelectObject(dc, GutterFont());
	GetTextExtentPoint32(dc, _T("0"), 1, &digit);
	lines = CountLines();
	if (GutterWidthFor(lines, digit) != nGutterWidth)
		PostMessage(gutter, WM_GUTTER_LAYOUT, 0, 0);	//the line count gained or lost a digit
	if (HasBookmarks()) {
		mark = MarkSize(digit);
		himl = MarkImage(mark);
	}

	GetClientRect(client, &rcEditor);
	MapWindowPoints(client, gutter, &origin, 1);	//the editor's coordinates start inside its border
	SetBkMode(dc, TRANSPARENT);
	SetTextAlign(dc, TA_RIGHT | TA_TOP);
	rows = (LONG)SendMessage(client, EM_GETLINECOUNT, 0, 0);	//rows: with word wrap on, a line may take several
	cpNext = (LONG)SendMessage(client, EM_LINEINDEX, (WPARAM)shown.firstRow, 0);
	for (row = shown.firstRow; row < rows; row++) {
		if ((cp = cpNext) < 0)
			break;
		cpNext = (LONG)SendMessage(client, EM_LINEINDEX, (WPARAM)(row + 1), 0);
		pt.x = pt.y = 0;
		SendMessage(client, EM_POSFROMCHAR, (WPARAM)&pt, (LPARAM)cp);
		if (pt.y >= rcEditor.bottom)
			break;
		line = LineFromChar(cp);
		SetTextColor(dc, line == shown.caretLine ? caretText : text);
		if (LineStartChar(line) != cp) {	//word wrap put the rest of a line on this row
			if (bLineNumbers)
				TextOutW(dc, width - digit.cx / 2, origin.y + pt.y, szWrapMark, ARRLEN(szWrapMark) - 1);
			continue;
		}
		if (himl && IsBookmarkOnLine(cp, LineStartChar(line + 1)))
			ImageList_Draw(himl, 0, dc, digit.cx / 2, origin.y + pt.y + (digit.cy - mark) / 2, ILD_TRANSPARENT);
		if (bLineNumbers) {
			StringCchPrintf(sz, ARRLEN(sz), _T("%ld"), line + 1);
			TextOut(dc, width - digit.cx / 2, origin.y + pt.y, sz, lstrlen(sz));
		}
	}
	SelectObject(dc, fontOld);
}

/** The editor's line level with y, in the gutter's coordinates. */
static LONG LineAtGutterPoint(int y)
{
	POINT pt;
	POINTL ptl;
	LONG cp;

	LONG line;

	pt.x = 0;
	pt.y = y;
	MapWindowPoints(gutter, client, &pt, 1);
	ptl.x = 0;
	ptl.y = pt.y;
	nAsking++;
	cp = (LONG)SendMessage(client, EM_CHARFROMPOS, 0, (LPARAM)&ptl);
	line = LineFromChar(cp);
	nAsking--;
	return line;
}

/** Selects the lines from anchor to line, either way round, with the end of the last one. */
static void SelectLines(LONG anchor, LONG line)
{
	CHARRANGE cr;

	cr.cpMin = LineStartChar(MIN(anchor, line));
	cr.cpMax = LineStartChar(MAX(anchor, line) + 1);
	if (cr.cpMin < 0)
		return;
	if (cr.cpMax < 0)	//the last line: to the end of the text
		cr.cpMax = (LONG)GetTextChars(NULL);
	SendMessage(client, EM_EXSETSEL, 0, (LPARAM)&cr);
}

static LRESULT CALLBACK GutterProc(HWND hwndGutter, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
	CHARRANGE cr;
	LONG line;

	switch (uMsg) {
	case WM_ERASEBKGND:
		return 1;	//WM_PAINT draws all of it
	case WM_PAINT:
		{
			PAINTSTRUCT ps;
			RECT rc;
			HDC dc = BeginPaint(hwndGutter, &ps), dcMem = NULL;
			HBITMAP bmp = NULL, bmpOld;

			// Drawn off screen first, so that the numbers don't flicker as the editor scrolls.
			nAsking++;
			GetClientRect(hwndGutter, &rc);
			if (rc.right > 0 && rc.bottom > 0 && (dcMem = CreateCompatibleDC(dc)) != NULL && (bmp = CreateCompatibleBitmap(dc, rc.right, rc.bottom)) != NULL) {
				bmpOld = (HBITMAP)SelectObject(dcMem, bmp);
				PaintGutter(dcMem, rc.right, rc.bottom);
				BitBlt(dc, 0, 0, rc.right, rc.bottom, dcMem, 0, 0, SRCCOPY);
				SelectObject(dcMem, bmpOld);
			} else
				PaintGutter(dc, rc.right, rc.bottom);
			nAsking--;
			if (bmp) DeleteObject(bmp);
			if (dcMem) DeleteDC(dcMem);
			EndPaint(hwndGutter, &ps);
		}
		return 0;
	case WM_GUTTER_LAYOUT:
		LayoutEditor();
		return 0;
	case WM_LBUTTONDOWN:
		if (!client) break;
		line = LineAtGutterPoint((short)HIWORD(lParam));
		lDragAnchor = line;
		if (wParam & MK_SHIFT) {	//from the line where the selection starts
			SendMessage(client, EM_EXGETSEL, 0, (LPARAM)&cr);
			lDragAnchor = LineFromChar(cr.cpMin);
		}
		SetFocus(client);
		SelectLines(lDragAnchor, line);
		SetCapture(hwndGutter);
		return 0;
	case WM_MOUSEMOVE:
		if (lDragAnchor >= 0 && GetCapture() == hwndGutter)
			SelectLines(lDragAnchor, LineAtGutterPoint((short)HIWORD(lParam)));
		return 0;
	case WM_LBUTTONUP:
		if (GetCapture() == hwndGutter)
			ReleaseCapture();
		return 0;
	case WM_CAPTURECHANGED:
		lDragAnchor = -1;
		return 0;
	case WM_MOUSEWHEEL:
		if (client)
			return SendMessage(client, uMsg, wParam, lParam);
		break;
	case WM_NCDESTROY:
		if (hwndGutter == gutter) {
			gutter = NULL;
			nGutterWidth = 0;
		}
		break;
	}
	return DefWindowProc(hwndGutter, uMsg, wParam, lParam);
}

/**
 * Creates the gutter, hidden. LayoutEditor shows it when line numbers are on or there are bookmarks.
 */
void CreateGutter(void)
{
	WNDCLASSEX wc;

	ZeroMemory(&wc, sizeof(wc));
	wc.cbSize = sizeof(wc);
	wc.lpfnWndProc = GutterProc;
	wc.hInstance = hinstThis;
	wc.hCursor = LoadCursor(NULL, IDC_ARROW);
	wc.lpszClassName = GUTTER_CLASS;
	RegisterClassEx(&wc);	//fails harmlessly if the class is registered already
	gutter = CreateWindowEx(0, GUTTER_CLASS, NULL, WS_CHILD | WS_CLIPSIBLINGS, 0, 0, 0, 0,
		hwnd, (HMENU)ID_GUTTER, hinstThis, NULL);
	if (!gutter)
		ReportLastError();
}

/**
 * Places the editor, and the gutter at its left if line numbers are on or there are bookmarks,
 * between the toolbar and the status bar.
 */
void LayoutEditor(void)
{
	RECT rc;
	int top, height, width;

	if (!client)
		return;
	GetClientRect(hwnd, &rc);
	top = GetToolbarHeight();
	height = MAX(rc.bottom - top - GetStatusHeight(), 0);
	width = nGutterWidth = MeasureGutter();
	if (gutter)
		SetWindowPos(gutter, NULL, 0, top, width, height, SWP_NOZORDER | SWP_NOACTIVATE | (width ? SWP_SHOWWINDOW : SWP_HIDEWINDOW));
	SetWindowPos(client, NULL, width, top, MAX(rc.right - width, 0), height, SWP_NOZORDER | SWP_SHOWWINDOW);
	if (width)
		InvalidateRect(gutter, NULL, FALSE);
}

/**
 * The editor's font changed: the numbers take the new one, and the gutter perhaps another width.
 */
void GutterFontChanged(void)
{
	hfontGutterFrom = NULL;	//GutterFont makes a new font, even if the editor's new font has the old one's handle
	if (gutter)
		LayoutEditor();
}

void FreeGutter(void)
{
	if (gutter && IsWindow(gutter))
		DestroyWindow(gutter);
	gutter = NULL;
	nGutterWidth = 0;
	if (hfontGutter)
		DeleteObject(hfontGutter);
	hfontGutter = hfontGutterFrom = NULL;
	if (himlMark)
		ImageList_Destroy(himlMark);
	himlMark = NULL;
}

/**
 * Redraws the gutter if the editor no longer shows what the numbers were drawn for.
 */
static void GutterFollowEditor(void)
{
	EditorView now;

	if (bEditorRelaid) {
		bEditorRelaid = FALSE;
		InvalidateRect(gutter, NULL, FALSE);
		return;
	}
	GetEditorView(&now);
	if (now.firstRow != shown.firstRow || now.firstTop != shown.firstTop) {
		InvalidateRect(gutter, NULL, FALSE);
		UpdateWindow(gutter);	//scrolled: keep up with the editor, which moves its text at once
	} else if (now.caretLine != shown.caretLine || now.chars != shown.chars ||
			now.zoomNum != shown.zoomNum || now.zoomDen != shown.zoomDen)
		InvalidateRect(gutter, NULL, FALSE);
}

/**
 * While highlights are applied, Rich Edit may scroll the text and it is put back (highlight.c):
 * neither the gutter nor the highlights follow the editor meanwhile. Calls nest. The first
 * message to the editor afterward has them catch up, if anything did change.
 */
void IgnoreEditor(BOOL ignore)
{
	nAsking += ignore ? 1 : -1;
}

/**
 * The editor's window procedure: metapad's (EditProc), then the gutter catches up with what
 * the message did. Only after the outermost message: not those the editor sends itself while
 * handling one, nor those the gutter sends it to look (nAsking). Following those would have the
 * gutter compare the editor with what it is still reading, and draw itself again without end.
 */
LRESULT APIENTRY GutterEditProc(HWND hwndEdit, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
	static int depth = 0;
	LRESULT lRes;

	switch (uMsg) {
	case WM_SETREDRAW:
		bEditorDraws = (BOOL)wParam;
		bEditorRelaid = TRUE;	//drawing again after a change in bulk
		break;
	case WM_SIZE:
	case WM_SETTEXT:
	case WM_SETFONT:
	case EM_STREAMIN:
	case EM_SETTARGETDEVICE:
	case EM_SETCHARFORMAT:
	case EM_SETPARAFORMAT:
	case EM_SETZOOM:
		bEditorRelaid = TRUE;
		break;
	}
	if (uMsg == WM_SETTEXT)
		BookmarksBeforeSetText();
	depth++;
	lRes = EditProc(hwndEdit, uMsg, wParam, lParam);
	if (uMsg == WM_SETTEXT || uMsg == EM_SETTEXTEX || uMsg == EM_STREAMIN || uMsg == EM_REPLACESEL)
		LinesTextChanged();	//as EN_CHANGE does, but surely before BookmarksAfterSetText counts the new text's lines
	if (uMsg == WM_SETTEXT)
		BookmarksAfterSetText();
	if (depth == 1 && !nAsking && gutter && nGutterWidth && bEditorDraws)
		GutterFollowEditor();
	if (depth == 1 && !nAsking)
		HighlightsFollowEditor();
	depth--;
	return lRes;
}
