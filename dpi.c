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
 * @file dpi.c
 * @brief High-DPI helpers. See dpi.h.
 */

#include "pch.h"

#define BASE_DPI 96		// USER_DEFAULT_SCREEN_DPI: 100%
#define DIALOG_FONT_POINTS 9	// the size of Windows' message font (Segoe UI), which metapad's dialogs are laid out for
#define MAXDPIFONTS 8		// distinct DPIs with a cached dialog font: one per monitor scale in use

static struct {
	UINT dpi;
	HFONT font;
} dialogFonts[MAXDPIFONTS];

UINT DpiForWindow(HWND hwnd)
{
	UINT dpi = hwnd ? GetDpiForWindow(hwnd) : 0;
	if (!dpi) dpi = GetDpiForSystem();
	return dpi ? dpi : BASE_DPI;
}

int ScaleForDpi(int n, UINT dpi)
{
	return MulDiv(n, (int)dpi, BASE_DPI);
}

/*
 * ChooseFont converts between points and pixels at the system DPI. A stored height is in
 * pixels at 96 DPI, where 1 pixel is 3/4 point. Going through whole points keeps a size the
 * user chose (11 pt is stored as 15 px, 11.25 pt) from drifting each time the dialog opens.
 */
int FontHeightForChooseFont(int lfHeight96)
{
	UINT sys = GetDpiForSystem();
	if (lfHeight96 >= 0)	// a cell height, or 0 for the default size: scale it as it is
		return MulDiv(lfHeight96, (int)sys, BASE_DPI);
	return -MulDiv(MulDiv(-lfHeight96, 72, BASE_DPI), (int)sys, 72);
}

int FontHeightFromPoints(int nTenthsOfPoint)
{
	return -MulDiv(nTenthsOfPoint, BASE_DPI, 720);
}

HFONT CreateFontForDpi(const LOGFONT* plf96, UINT dpi)
{
	LOGFONT lf = *plf96;
	lf.lfHeight = ScaleForDpi(lf.lfHeight, dpi);
	lf.lfWidth = ScaleForDpi(lf.lfWidth, dpi);
	return CreateFontIndirect(&lf);
}

static BOOL GetMessageFontForDpi(LOGFONT* plf, UINT dpi)
{
	NONCLIENTMETRICS ncm;

	ZeroMemory(&ncm, sizeof(ncm));
	ncm.cbSize = sizeof(ncm);
	if (!SystemParametersInfoForDpi(SPI_GETNONCLIENTMETRICS, sizeof(ncm), &ncm, 0, dpi) || !ncm.lfMessageFont.lfFaceName[0])
		return FALSE;
	*plf = ncm.lfMessageFont;
	return TRUE;
}

HFONT GetDialogFontForDpi(UINT dpi)
{
	LOGFONT lf;
	HFONT font;
	int i;

	for (i = 0; i < MAXDPIFONTS && dialogFonts[i].font; i++) {
		if (dialogFonts[i].dpi == dpi)
			return dialogFonts[i].font;
	}
	if (i == MAXDPIFONTS)
		return (HFONT)GetStockObject(DEFAULT_GUI_FONT);
	// The face of Windows' message font (Segoe UI), the standard for dialogs, at its usual size for
	// this DPI. The size is fixed, for the dialogs' layouts are; DEFAULT_GUI_FONT's face if need be.
	if (!GetMessageFontForDpi(&lf, dpi) && !GetObject(GetStockObject(DEFAULT_GUI_FONT), sizeof(lf), &lf))
		return (HFONT)GetStockObject(DEFAULT_GUI_FONT);
	lf.lfHeight = -MulDiv(DIALOG_FONT_POINTS, (int)dpi, 72);
	lf.lfWidth = 0;
	if ((font = CreateFontIndirect(&lf)) == NULL)
		return (HFONT)GetStockObject(DEFAULT_GUI_FONT);
	dialogFonts[i].dpi = dpi;
	dialogFonts[i].font = font;
	return font;
}

/** Whether a font is one ApplyDialogFont sets (and so may replace). */
static BOOL IsDialogFont(HFONT font)
{
	int i;
	if (!font || font == (HFONT)GetStockObject(DEFAULT_GUI_FONT) || font == (HFONT)GetStockObject(SYSTEM_FONT))
		return TRUE;
	for (i = 0; i < MAXDPIFONTS && dialogFonts[i].font; i++) {
		if (dialogFonts[i].font == font)
			return TRUE;
	}
	return FALSE;
}

HFONT CreateStatusFontForDpi(UINT dpi)
{
	NONCLIENTMETRICS ncm;
	LOGFONT lf;

	ZeroMemory(&ncm, sizeof(ncm));
	ncm.cbSize = sizeof(ncm);
	if (SystemParametersInfoForDpi(SPI_GETNONCLIENTMETRICS, sizeof(ncm), &ncm, 0, dpi))
		return CreateFontIndirect(&ncm.lfStatusFont);
	if (GetObject(GetDialogFontForDpi(dpi), sizeof(lf), &lf))
		return CreateFontIndirect(&lf);
	return NULL;
}

/** Gives a control the dialog font, and stops the dialog manager from replacing it. */
static BOOL CALLBACK SetControlFont(HWND hwnd, LPARAM font)
{
	// On a DPI change the dialog manager would give every control the dialog's own font. Most
	// metapad dialogs have none in their templates, so that is the bold System font.
	SetDialogControlDpiChangeBehavior(hwnd, DCDC_DISABLE_FONT_UPDATE, DCDC_DISABLE_FONT_UPDATE);
	SendMessage(hwnd, WM_SETFONT, (WPARAM)font, TRUE);
	return TRUE;
}

/** After a DPI change: replaces the dialog font on the controls that have it. */
static BOOL CALLBACK UpdateControlFont(HWND hwnd, LPARAM font)
{
	if (IsDialogFont((HFONT)SendMessage(hwnd, WM_GETFONT, 0, 0)))
		SendMessage(hwnd, WM_SETFONT, (WPARAM)font, TRUE);
	return TRUE;
}

static LRESULT CALLBACK DialogDpiSubclassProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam, UINT_PTR uIdSubclass, DWORD_PTR dwRefData)
{
	LRESULT lRes;
	UNREFERENCED_PARAMETER(dwRefData);

	switch (uMsg) {
	case WM_DPICHANGED:			// a dialog
	case WM_DPICHANGED_AFTERPARENT:	// a property sheet page
		// Let the dialog manager resize the dialog and move its controls first.
		lRes = DefSubclassProc(hwnd, uMsg, wParam, lParam);
		EnumChildWindows(hwnd, UpdateControlFont, (LPARAM)GetDialogFontForDpi(DpiForWindow(hwnd)));
		return lRes;
	case WM_NCDESTROY:
		RemoveWindowSubclass(hwnd, DialogDpiSubclassProc, uIdSubclass);
		break;
	}
	return DefSubclassProc(hwnd, uMsg, wParam, lParam);
}

void ApplyDialogFont(HWND hwndDlg)
{
	EnumChildWindows(hwndDlg, SetControlFont, (LPARAM)GetDialogFontForDpi(DpiForWindow(hwndDlg)));
	SetWindowSubclass(hwndDlg, DialogDpiSubclassProc, 0, 0);	// again for the same dialog: no effect
}

static int CALLBACK FontFoundProc(const LOGFONT* plf, const TEXTMETRIC* ptm, DWORD dwType, LPARAM lParam)
{
	UNREFERENCED_PARAMETER(plf);
	UNREFERENCED_PARAMETER(ptm);
	UNREFERENCED_PARAMETER(dwType);
	*(BOOL*)lParam = TRUE;
	return 0;
}

static BOOL IsFontInstalled(LPCTSTR szFace)
{
	LOGFONT lf;
	BOOL bFound = FALSE;
	HDC dc = GetDC(NULL);

	ZeroMemory(&lf, sizeof(lf));
	lf.lfCharSet = DEFAULT_CHARSET;
	if (SUCCEEDED(StringCchCopy(lf.lfFaceName, LF_FACESIZE, szFace)))
		EnumFontFamiliesEx(dc, &lf, (FONTENUMPROC)FontFoundProc, (LPARAM)&bFound, 0);
	ReleaseDC(NULL, dc);
	return bFound;
}

/** The icon font: Segoe Fluent Icons (Windows 11), else Segoe MDL2 Assets (Windows 10). */
static LPCTSTR GlyphFontFace(void)
{
	static LPCTSTR szFace = NULL;
	if (!szFace)
		szFace = IsFontInstalled(_T("Segoe Fluent Icons")) ? _T("Segoe Fluent Icons") : _T("Segoe MDL2 Assets");
	return szFace;
}

HIMAGELIST CreateGlyphImageList(const WCHAR* glyphs, int count, int size, COLORREF color)
{
	BITMAPINFO bmi;
	LOGFONT lf;
	HIMAGELIST himl = NULL;
	HBITMAP hbm, hbmOld;
	HFONT hfont, hfontOld;
	DWORD* pBits = NULL;
	HDC dc;
	RECT rc;
	int i, n;
	BYTE r = GetRValue(color), g = GetGValue(color), b = GetBValue(color);

	if (count <= 0 || size <= 0) return NULL;
	if ((dc = CreateCompatibleDC(NULL)) == NULL) return NULL;

	// A top-down 32-bit DIB section: one row of size x size cells, all zero (transparent).
	ZeroMemory(&bmi, sizeof(bmi));
	bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
	bmi.bmiHeader.biWidth = size * count;
	bmi.bmiHeader.biHeight = -size;
	bmi.bmiHeader.biPlanes = 1;
	bmi.bmiHeader.biBitCount = 32;
	bmi.bmiHeader.biCompression = BI_RGB;
	hbm = CreateDIBSection(dc, &bmi, DIB_RGB_COLORS, (void**)&pBits, NULL, 0);
	if (!hbm || !pBits) {
		if (hbm) DeleteObject(hbm);
		DeleteDC(dc);
		return NULL;
	}
	hbmOld = (HBITMAP)SelectObject(dc, hbm);

	// The glyphs are designed on an em square: an em of `size` pixels fills a cell.
	ZeroMemory(&lf, sizeof(lf));
	lf.lfHeight = -size;
	lf.lfWeight = FW_NORMAL;
	lf.lfCharSet = DEFAULT_CHARSET;
	lf.lfQuality = ANTIALIASED_QUALITY;	// grayscale: the gray level is the coverage, read below
	StringCchCopy(lf.lfFaceName, LF_FACESIZE, GlyphFontFace());
	hfont = CreateFontIndirect(&lf);
	hfontOld = (HFONT)SelectObject(dc, hfont);

	// White on black, so each pixel's gray level is how much of it the glyph covers.
	SetBkMode(dc, TRANSPARENT);
	SetTextColor(dc, RGB(255, 255, 255));
	for (i = 0; i < count; i++) {
		SetRect(&rc, i * size, 0, (i + 1) * size, size);
		DrawTextW(dc, &glyphs[i], 1, &rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_NOCLIP);
	}
	GdiFlush();

	// Turn coverage into the color, with that coverage as alpha (premultiplied, as AlphaBlend wants).
	for (i = 0, n = size * size * count; i < n; i++) {
		DWORD px = pBits[i];
		BYTE a = (BYTE)max(max((px >> 16) & 0xff, (px >> 8) & 0xff), px & 0xff);
		pBits[i] = ((DWORD)a << 24) | ((DWORD)(r * a / 255) << 16) | ((DWORD)(g * a / 255) << 8) | (DWORD)(b * a / 255);
	}

	// Image lists take an image whose alpha is zero everywhere to have no alpha channel, and
	// draw it as an opaque square. So a glyph that draws nothing (one the font lacks) keeps
	// one pixel at the lowest alpha, which cannot be seen.
	for (i = 0; i < count; i++) {
		int x, y;
		BOOL blank = TRUE;
		for (y = 0; blank && y < size; y++)
			for (x = i * size; blank && x < (i + 1) * size; x++)
				if (pBits[y * size * count + x] >> 24) blank = FALSE;
		if (blank) pBits[i * size] = 0x01000000;
	}

	SelectObject(dc, hfontOld);
	if (hfont) DeleteObject(hfont);
	SelectObject(dc, hbmOld);
	DeleteDC(dc);

	if ((himl = ImageList_Create(size, size, ILC_COLOR32, count, 0)) != NULL) {
		if (ImageList_Add(himl, hbm, NULL) < 0) {
			ImageList_Destroy(himl);
			himl = NULL;
		}
	}
	DeleteObject(hbm);
	return himl;
}

typedef HRESULT (WINAPI *LIWSD)(HINSTANCE, PCWSTR, int, int, HICON*);

/*
 * An icon resource at size x size pixels. LoadIconWithScaleDown scales the icon's next larger
 * image down, smoothly; LoadImage takes the nearest image, which at 20 or 24 pixels is the
 * 16-pixel one, scaled up. LoadIconWithScaleDown is only in Common Controls 6, which the
 * app's manifest selects: it is looked up, so that a process without it (the unit tests'
 * host) uses LoadImage rather than failing to start.
 */
static HICON LoadIconForSize(HINSTANCE hinst, LPCWSTR pszIcon, int size)
{
	static LIWSD pfnLoadIconWithScaleDown = NULL;
	static BOOL bLookedUp = FALSE;
	HICON icon = NULL;

	if (!bLookedUp) {
		HMODULE hmod = GetModuleHandleW(L"comctl32.dll");
		if (hmod) {
			pfnLoadIconWithScaleDown = (LIWSD)(GetProcAddress(hmod, "LoadIconWithScaleDown"));
			bLookedUp = TRUE;
		}
	}
	if (pfnLoadIconWithScaleDown && SUCCEEDED(pfnLoadIconWithScaleDown(hinst, pszIcon, size, size, &icon)))
		return icon;
	return (HICON)LoadImageW(hinst, pszIcon, IMAGE_ICON, size, size, LR_DEFAULTCOLOR);
}

void SetWindowIconsForDpi(HWND hwnd, HINSTANCE hinst, LPCWSTR pszIcon, UINT dpi)
{
	static const struct {
		WPARAM which;
		int metric;
	} kinds[] = {
		{ ICON_BIG, SM_CXICON },	// Alt+Tab
		{ ICON_SMALL, SM_CXSMICON },	// the title bar
	};
	int i;

	for (i = 0; i < (int)ARRLEN(kinds); i++) {
		HICON icon = LoadIconForSize(hinst, pszIcon, GetSystemMetricsForDpi(kinds[i].metric, dpi));
		if (icon) {
			HICON old = (HICON)SendMessage(hwnd, WM_SETICON, kinds[i].which, (LPARAM)icon);
			if (old && old != icon) DestroyIcon(old);
		}
	}
}

void FreeWindowIcons(HWND hwnd)
{
	HICON icon;
	if ((icon = (HICON)SendMessage(hwnd, WM_SETICON, ICON_BIG, 0)) != NULL) DestroyIcon(icon);
	if ((icon = (HICON)SendMessage(hwnd, WM_SETICON, ICON_SMALL, 0)) != NULL) DestroyIcon(icon);
}

void FreeDpiResources(void)
{
	int i;
	for (i = 0; i < MAXDPIFONTS; i++) {
		if (dialogFonts[i].font) DeleteObject(dialogFonts[i].font);
		dialogFonts[i].font = NULL;
		dialogFonts[i].dpi = 0;
	}
}
