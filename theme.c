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
 * @file theme.c
 * @brief Light and dark mode (Settings > Appearance > Theme: Follow Windows, Light, or Dark).
 *
 * In dark mode the title bar is dark (DWMWA_USE_IMMERSIVE_DARK_MODE), and the toolbar, status
 * bar, gutter, and editor are drawn in dark colours. The editor keeps colours the user chose
 * (Settings > Appearance, "Use system colors" cleared). In light mode everything has the system
 * colours, as before. High contrast always gets the system colours.
 *
 * Windows draws the menu bar, menus, scroll bars, and dialogs, and has no documented way to
 * make them dark, so they stay light.
 */

#include "pch.h"

// From dwmapi.h, which can't be included: it brings uxtheme.h, whose SetWindowTheme clashes with
// metapad's (globals.h).
EXTERN_C DECLSPEC_IMPORT HRESULT STDAPICALLTYPE DwmSetWindowAttribute(HWND hwnd, DWORD dwAttribute, LPCVOID pvAttribute, DWORD cbAttribute);

#ifndef DWMWA_USE_IMMERSIVE_DARK_MODE
#define DWMWA_USE_IMMERSIVE_DARK_MODE 20
#endif

static BOOL bDark = FALSE;

/** Whether Windows is set to dark mode for apps (Settings > Personalization > Colors). */
static BOOL WindowsAppsAreDark(void)
{
	DWORD value = 1, size = sizeof(value);

	if (RegGetValue(HKEY_CURRENT_USER, _T("Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize"),
			_T("AppsUseLightTheme"), RRF_RT_REG_DWORD, NULL, &value, &size) != ERROR_SUCCESS)
		return FALSE;
	return value == 0;
}

static BOOL HighContrastIsOn(void)
{
	HIGHCONTRAST hc;

	ZeroMemory(&hc, sizeof(hc));
	hc.cbSize = sizeof(hc);
	return SystemParametersInfo(SPI_GETHIGHCONTRAST, sizeof(hc), &hc, 0) && (hc.dwFlags & HCF_HIGHCONTRASTON);
}

/**
 * Works out light or dark from the setting and Windows.
 *
 * @return TRUE if that changed: call ApplyTheme.
 */
BOOL UpdateTheme(void)
{
	BOOL dark;

	if (HighContrastIsOn())
		dark = FALSE;
	else if (options.nAppTheme == APPTHEME_DARK)
		dark = TRUE;
	else if (options.nAppTheme == APPTHEME_LIGHT)
		dark = FALSE;
	else
		dark = WindowsAppsAreDark();
	if (dark == bDark)
		return FALSE;
	bDark = dark;
	return TRUE;
}

BOOL IsDarkTheme(void)
{
	return bDark;
}

COLORREF ThemeColor(int color)
{
	if (!bDark) {
		switch (color) {
		case TC_EDITOR:				return GetSysColor(COLOR_WINDOW);
		case TC_EDITOR_TEXT:		return GetSysColor(COLOR_WINDOWTEXT);
		case TC_CHROME_TEXT:
		case TC_GUTTER_TEXT_CARET:	return GetSysColor(COLOR_BTNTEXT);
		case TC_CHROME_TEXT_DISABLED:
		case TC_GUTTER_TEXT:		return GetSysColor(COLOR_GRAYTEXT);
		case TC_CHROME_LINE:		return GetSysColor(COLOR_BTNSHADOW);
		case TC_CHROME_HOT:
		case TC_CHROME_PRESSED:
		case TC_CHROME_CHECKED:		return GetSysColor(COLOR_HIGHLIGHT);
		case TC_BOOKMARK:			return HighContrastIsOn() ? GetSysColor(COLOR_HIGHLIGHT) : RGB(0x00, 0x5F, 0xB8);	//Fluent's accent blue
		default:					return GetSysColor(COLOR_BTNFACE);	//TC_CHROME, TC_GUTTER
		}
	}
	switch (color) {
	case TC_EDITOR:					return RGB(30, 30, 30);
	case TC_EDITOR_TEXT:			return RGB(220, 220, 220);
	case TC_CHROME_TEXT:			return RGB(230, 230, 230);
	case TC_CHROME_TEXT_DISABLED:	return RGB(110, 110, 110);
	case TC_CHROME_HOT:				return RGB(55, 55, 55);
	case TC_CHROME_PRESSED:			return RGB(45, 45, 45);
	case TC_CHROME_CHECKED:			return RGB(65, 65, 65);
	case TC_CHROME_LINE:			return RGB(70, 70, 70);
	case TC_GUTTER_TEXT:			return RGB(120, 120, 120);
	case TC_GUTTER_TEXT_CARET:		return RGB(220, 220, 220);
	case TC_BOOKMARK:				return RGB(0x60, 0xCD, 0xFF);	//Fluent's accent blue, for dark backgrounds
	default:						return RGB(32, 32, 32);	//TC_CHROME, TC_GUTTER
	}
}

void FillThemeColor(HDC dc, const RECT* rc, int color)
{
	COLORREF old = SetBkColor(dc, ThemeColor(color));

	ExtTextOut(dc, 0, 0, ETO_OPAQUE, rc, NULL, 0, NULL);
	SetBkColor(dc, old);
}

/**
 * The editor's colours for the primary or the secondary font: the ones the user chose, or else
 * the theme's.
 *
 * @return TRUE if they are the system's colours, which the editor follows by itself.
 */
BOOL GetEditorColors(BOOL bPrimary, COLORREF* back, COLORREF* text)
{
	if (!(bPrimary ? options.bSystemColours : options.bSystemColours2)) {
		*back = bPrimary ? options.BackColour : options.BackColour2;
		*text = bPrimary ? options.FontColour : options.FontColour2;
		return FALSE;
	}
	*back = ThemeColor(TC_EDITOR);
	*text = ThemeColor(TC_EDITOR_TEXT);
	return !bDark;
}

/** Gives a top-level window the theme's title bar. */
void ThemeWindowFrame(HWND hwndFrame)
{
	BOOL dark = bDark;

	DwmSetWindowAttribute(hwndFrame, DWMWA_USE_IMMERSIVE_DARK_MODE, &dark, sizeof(dark));
}

/**
 * The toolbar's NM_CUSTOMDRAW: in dark mode, a dark background, dark button highlights, and
 * button text in the theme's colours. The glyphs come in the theme's colours from CreateToolbar.
 */
LRESULT ThemeToolbarCustomDraw(LPARAM lParam)
{
	LPNMTBCUSTOMDRAW cd = (LPNMTBCUSTOMDRAW)lParam;
	const LRESULT buttonOnly = TBCDRF_NOBACKGROUND | TBCDRF_NOEDGES | TBCDRF_NOOFFSET | TBCDRF_NOETCHEDEFFECT | TBCDRF_USECDCOLORS;
	RECT rc;

	if (!bDark)
		return CDRF_DODEFAULT;
	switch (cd->nmcd.dwDrawStage) {
	case CDDS_PREPAINT:
		GetClientRect(cd->nmcd.hdr.hwndFrom, &rc);
		FillThemeColor(cd->nmcd.hdc, &rc, TC_CHROME);
		return CDRF_NOTIFYITEMDRAW;
	case CDDS_ITEMPREPAINT:
		if (cd->nmcd.uItemState & CDIS_SELECTED)
			FillThemeColor(cd->nmcd.hdc, &cd->nmcd.rc, TC_CHROME_PRESSED);
		else if (cd->nmcd.uItemState & CDIS_CHECKED)
			FillThemeColor(cd->nmcd.hdc, &cd->nmcd.rc, TC_CHROME_CHECKED);
		else if (cd->nmcd.uItemState & CDIS_HOT)
			FillThemeColor(cd->nmcd.hdc, &cd->nmcd.rc, TC_CHROME_HOT);
		cd->clrText = ThemeColor((cd->nmcd.uItemState & CDIS_DISABLED) ? TC_CHROME_TEXT_DISABLED : TC_CHROME_TEXT);
		return buttonOnly;
	}
	return CDRF_DODEFAULT;
}

/** The status bar's parts in dark mode: their text, and a line between them. */
static void PaintStatusbar(HWND hwndStatus, HDC dc, int width, int height)
{
	RECT rc, rcText;
	TCHAR sz[256];
	LRESULT info;
	HFONT fontOld;
	int i, parts, pad = ScaleForDpi(4, DpiForWindow(hwndStatus)), inset = ScaleForDpi(3, DpiForWindow(hwndStatus));

	SetRect(&rc, 0, 0, width, height);
	FillThemeColor(dc, &rc, TC_CHROME);
	fontOld = (HFONT)SelectObject(dc, (HFONT)SendMessage(hwndStatus, WM_GETFONT, 0, 0));
	SetBkMode(dc, TRANSPARENT);
	SetTextColor(dc, ThemeColor(TC_CHROME_TEXT));
	parts = (int)SendMessage(hwndStatus, SB_GETPARTS, 0, 0);
	for (i = 0; i < parts; i++) {
		if (!SendMessage(hwndStatus, SB_GETRECT, (WPARAM)i, (LPARAM)&rc))
			continue;
		info = SendMessage(hwndStatus, SB_GETTEXTLENGTH, (WPARAM)i, 0);
		if (LOWORD(info) > 0 && LOWORD(info) < ARRLEN(sz)) {
			SendMessage(hwndStatus, SB_GETTEXT, (WPARAM)i, (LPARAM)sz);
			rcText = rc;
			rcText.left += pad;
			rcText.right -= pad;
			DrawText(dc, sz, -1, &rcText, DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX | DT_END_ELLIPSIS);
		}
		if (!(HIWORD(info) & SBT_NOBORDERS) && i < parts - 1) {
			SetRect(&rcText, rc.right - 1, rc.top + inset, rc.right, rc.bottom - inset);
			FillThemeColor(dc, &rcText, TC_CHROME_LINE);
		}
	}
	SelectObject(dc, fontOld);
}

/** The status bar's border (it has WS_EX_DLGMODALFRAME), in dark mode. */
static void PaintStatusbarFrame(HWND hwndStatus)
{
	RECT rcWindow, rcClient;
	POINT origin = {0, 0};
	HDC dc = GetWindowDC(hwndStatus);

	if (!dc)
		return;
	GetWindowRect(hwndStatus, &rcWindow);
	ClientToScreen(hwndStatus, &origin);
	GetClientRect(hwndStatus, &rcClient);
	OffsetRect(&rcClient, origin.x - rcWindow.left, origin.y - rcWindow.top);
	OffsetRect(&rcWindow, -rcWindow.left, -rcWindow.top);
	ExcludeClipRect(dc, rcClient.left, rcClient.top, rcClient.right, rcClient.bottom);
	FillThemeColor(dc, &rcWindow, TC_CHROME);
	ReleaseDC(hwndStatus, dc);
}

static LRESULT CALLBACK StatusbarProc(HWND hwndStatus, UINT uMsg, WPARAM wParam, LPARAM lParam, UINT_PTR id, DWORD_PTR data)
{
	UNREFERENCED_PARAMETER(data);
	switch (uMsg) {
	case WM_ERASEBKGND:
		if (bDark)
			return 1;	//WM_PAINT draws all of it
		break;
	case WM_PAINT:
		if (bDark) {
			PAINTSTRUCT ps;
			RECT rc;
			HDC dc = BeginPaint(hwndStatus, &ps), dcMem = NULL;
			HBITMAP bmp = NULL, bmpOld;

			GetClientRect(hwndStatus, &rc);
			if (rc.right > 0 && rc.bottom > 0 && (dcMem = CreateCompatibleDC(dc)) != NULL && (bmp = CreateCompatibleBitmap(dc, rc.right, rc.bottom)) != NULL) {
				bmpOld = (HBITMAP)SelectObject(dcMem, bmp);
				PaintStatusbar(hwndStatus, dcMem, rc.right, rc.bottom);
				BitBlt(dc, 0, 0, rc.right, rc.bottom, dcMem, 0, 0, SRCCOPY);
				SelectObject(dcMem, bmpOld);
			} else
				PaintStatusbar(hwndStatus, dc, rc.right, rc.bottom);
			if (bmp) DeleteObject(bmp);
			if (dcMem) DeleteDC(dcMem);
			EndPaint(hwndStatus, &ps);
			return 0;
		}
		break;
	case WM_NCPAINT:
		if (bDark) {
			PaintStatusbarFrame(hwndStatus);
			return 0;
		}
		break;
	case WM_NCDESTROY:
		RemoveWindowSubclass(hwndStatus, StatusbarProc, id);
		break;
	}
	return DefSubclassProc(hwndStatus, uMsg, wParam, lParam);
}

/** The editor's sunken border (WS_EX_CLIENTEDGE), drawn after Windows draws it light: a line in dark mode. */
static void PaintEditorFrame(HWND hwndEdit)
{
	RECT rc;
	HDC dc = GetWindowDC(hwndEdit);
	int edge = GetSystemMetricsForDpi(SM_CXEDGE, DpiForWindow(hwndEdit)), i;

	if (!dc)
		return;
	GetWindowRect(hwndEdit, &rc);
	OffsetRect(&rc, -rc.left, -rc.top);
	for (i = 0; i < edge; i++) {
		HBRUSH brush = CreateSolidBrush(ThemeColor(i ? TC_EDITOR : TC_CHROME_LINE));

		FrameRect(dc, &rc, brush);
		DeleteObject(brush);
		InflateRect(&rc, -1, -1);
	}
	ReleaseDC(hwndEdit, dc);
}

static LRESULT CALLBACK EditorFrameProc(HWND hwndEdit, UINT uMsg, WPARAM wParam, LPARAM lParam, UINT_PTR id, DWORD_PTR data)
{
	LRESULT lRes;

	UNREFERENCED_PARAMETER(data);
	switch (uMsg) {
	case WM_NCPAINT:
		lRes = DefSubclassProc(hwndEdit, uMsg, wParam, lParam);
		if (bDark && (GetWindowLongPtr(hwndEdit, GWL_EXSTYLE) & WS_EX_CLIENTEDGE))
			PaintEditorFrame(hwndEdit);
		return lRes;
	case WM_NCDESTROY:
		RemoveWindowSubclass(hwndEdit, EditorFrameProc, id);
		break;
	}
	return DefSubclassProc(hwndEdit, uMsg, wParam, lParam);
}

/** Lets the editor's border take the theme. */
void ThemeEditorFrame(HWND hwndEdit)
{
	SetWindowSubclass(hwndEdit, EditorFrameProc, 0, 0);
}

/** Lets the status bar draw itself in the theme. */
void ThemeStatusbar(HWND hwndStatus)
{
	SetWindowSubclass(hwndStatus, StatusbarProc, 0, 0);
}

/**
 * Applies the theme UpdateTheme worked out to the window, the editor, the toolbar, the status
 * bar, and the gutter.
 */
void ApplyTheme(void)
{
	ThemeWindowFrame(hwnd);
	if (client)
		SetEditorColors();
	RefreshChrome();	//the toolbar's glyphs, in the theme's colours
	RedrawWindow(hwnd, NULL, NULL, RDW_INVALIDATE | RDW_ERASE | RDW_FRAME | RDW_ALLCHILDREN);
}
