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

// Tests for dpi.c: scaling, font sizes, cached dialog fonts, glyph image lists.
// The system DPI of the machine running the tests is not assumed: expected values that
// depend on it are computed from GetDpiForSystem().

#include "metapad_api.h"
#include "test_resources.h"

extern "C" IMAGE_DOS_HEADER __ImageBase;	// this module: the tests' DLL

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace metapad_tests;

namespace metapad_tests
{
	static LOGFONT FontInfo(HFONT font)
	{
		LOGFONT lf = {};
		GetObject(font, sizeof(lf), &lf);
		return lf;
	}

	static int CALLBACK FontFound(const LOGFONT*, const TEXTMETRIC*, DWORD, LPARAM found)
	{
		*(BOOL*)found = TRUE;
		return 0;
	}

	static bool IsFontInstalled(const wchar_t* face)
	{
		LOGFONT lf = {};
		lf.lfCharSet = DEFAULT_CHARSET;
		StringCchCopyW(lf.lfFaceName, LF_FACESIZE, face);
		BOOL found = FALSE;
		HDC dc = GetDC(nullptr);
		EnumFontFamiliesEx(dc, &lf, FontFound, (LPARAM)&found, 0);
		ReleaseDC(nullptr, dc);
		return found != FALSE;
	}

	TEST_CLASS(ScalingTests)
	{
	public:
		TEST_METHOD(At96DpiNothingChanges)
		{
			Assert::AreEqual(10, ScaleForDpi(10, 96));
			Assert::AreEqual(-13, ScaleForDpi(-13, 96));
		}

		TEST_METHOD(ScalesInProportionToTheDpi)
		{
			Assert::AreEqual(15, ScaleForDpi(10, 144));
			Assert::AreEqual(20, ScaleForDpi(10, 192));
			Assert::AreEqual(25, ScaleForDpi(10, 240));
			Assert::AreEqual(13, ScaleForDpi(10, 120));	// 12.5
		}

		TEST_METHOD(HalvesRoundAwayFromZero)
		{
			Assert::AreEqual(2, ScaleForDpi(1, 144));
			Assert::AreEqual(-20, ScaleForDpi(-13, 144));
		}

		TEST_METHOD(ZeroStaysZero)
		{
			Assert::AreEqual(0, ScaleForDpi(0, 192));
		}

		TEST_METHOD(AWindowlessDpiIsTheSystemDpi)
		{
			Assert::AreEqual((int)GetDpiForSystem(), (int)DpiForWindow(nullptr));
		}
	};

	TEST_CLASS(FontSizeTests)
	{
	public:
		TEST_METHOD(PointsBecomeHeightsAt96Dpi)
		{
			Assert::AreEqual(-16, FontHeightFromPoints(120));	// 12 pt = 16 px
			Assert::AreEqual(-15, FontHeightFromPoints(110));	// 11 pt = 14.67 px
			Assert::AreEqual(-13, FontHeightFromPoints(100));	// 10 pt = 13.33 px
			Assert::AreEqual(-11, FontHeightFromPoints(80));
		}

		TEST_METHOD(AStoredHeightOpensChooseFontAtWholePoints)
		{
			int sys = (int)GetDpiForSystem();
			// 15 px at 96 DPI is 11.25 pt: the dialog shows 11 pt.
			Assert::AreEqual(-MulDiv(11, sys, 72), FontHeightForChooseFont(-15));
		}

		TEST_METHOD(ASizeChosenInChooseFontDoesNotDrift)
		{
			int sys = (int)GetDpiForSystem();
			for (int pt = 6; pt <= 72; pt++) {
				int stored = FontHeightFromPoints(pt * 10);
				wchar_t msg[32];
				StringCchPrintfW(msg, ARRAYSIZE(msg), L"%d pt", pt);
				// Opening ChooseFont again shows the same size.
				Assert::AreEqual(-MulDiv(pt, sys, 72), FontHeightForChooseFont(stored), msg);
				// And choosing it again stores the same height.
				Assert::AreEqual(stored, FontHeightFromPoints(pt * 10), msg);
			}
		}

		TEST_METHOD(ACellHeightIsScaledAsItIs)
		{
			int sys = (int)GetDpiForSystem();
			Assert::AreEqual(MulDiv(20, sys, 96), FontHeightForChooseFont(20));
			Assert::AreEqual(0, FontHeightForChooseFont(0));
		}

		TEST_METHOD(CreatesAFontScaledForTheDpi)
		{
			LOGFONT lf = {};
			lf.lfHeight = -13;
			lf.lfWidth = 6;
			StringCchCopyW(lf.lfFaceName, LF_FACESIZE, L"Arial");
			HFONT f96 = CreateFontForDpi(&lf, 96);
			HFONT f192 = CreateFontForDpi(&lf, 192);
			Assert::AreEqual(-13, (int)FontInfo(f96).lfHeight);
			Assert::AreEqual(-26, (int)FontInfo(f192).lfHeight);
			Assert::AreEqual(12, (int)FontInfo(f192).lfWidth);
			Assert::AreEqual(L"Arial", (LPCWSTR)FontInfo(f192).lfFaceName);
			Assert::AreEqual(-13, (int)lf.lfHeight, L"the LOGFONT given is not changed");
			DeleteObject(f96);
			DeleteObject(f192);
		}
	};

	TEST_CLASS(DialogFontTests)
	{
	public:
		TEST_METHOD_CLEANUP(FreeFonts) { FreeDpiResources(); }

		TEST_METHOD(IsNinePointsAtEachDpi)
		{
			Assert::AreEqual(-12, (int)FontInfo(GetDialogFontForDpi(96)).lfHeight);
			Assert::AreEqual(-18, (int)FontInfo(GetDialogFontForDpi(144)).lfHeight);
			Assert::AreEqual(-24, (int)FontInfo(GetDialogFontForDpi(192)).lfHeight);
		}

		TEST_METHOD(UsesTheFaceOfTheMessageFont)
		{
			NONCLIENTMETRICS ncm = { sizeof(ncm) };
			Assert::IsTrue(SystemParametersInfoForDpi(SPI_GETNONCLIENTMETRICS, sizeof(ncm), &ncm, 0, 144) != FALSE);
			Assert::AreEqual((LPCWSTR)ncm.lfMessageFont.lfFaceName, (LPCWSTR)FontInfo(GetDialogFontForDpi(144)).lfFaceName);
		}

		TEST_METHOD(IsCachedPerDpi)
		{
			HFONT a = GetDialogFontForDpi(120);
			HFONT b = GetDialogFontForDpi(168);
			Assert::IsTrue(a != b);
			Assert::IsTrue(a == GetDialogFontForDpi(120));
			Assert::IsTrue(b == GetDialogFontForDpi(168));
		}

		TEST_METHOD(FallsBackToTheStockFontWhenTheCacheIsFull)
		{
			HFONT stock = (HFONT)GetStockObject(DEFAULT_GUI_FONT);
			UINT dpis[] = { 96, 120, 144, 168, 192, 216, 240, 288 };
			for (UINT dpi : dpis)
				Assert::IsTrue(GetDialogFontForDpi(dpi) != stock);
			Assert::IsTrue(GetDialogFontForDpi(336) == stock, L"a ninth DPI");
			Assert::IsTrue(GetDialogFontForDpi(96) != stock, L"the cached DPIs still work");
		}

		TEST_METHOD(FreeingEmptiesTheCache)
		{
			GetDialogFontForDpi(96);
			FreeDpiResources();
			HFONT again = GetDialogFontForDpi(96);
			Assert::AreEqual(-12, (int)FontInfo(again).lfHeight, L"a working font after freeing");
		}

		TEST_METHOD(StatusFontGrowsWithTheDpi)
		{
			HFONT f96 = CreateStatusFontForDpi(96);
			HFONT f192 = CreateStatusFontForDpi(192);
			Assert::IsNotNull(f96);
			Assert::IsNotNull(f192);
			int h96 = FontInfo(f96).lfHeight, h192 = FontInfo(f192).lfHeight;
			if (h96 < 0) h96 = -h96;
			if (h192 < 0) h192 = -h192;
			Assert::IsTrue(h192 >= h96 * 2 - 1 && h192 <= h96 * 2 + 1, L"about twice the height");
			DeleteObject(f96);
			DeleteObject(f192);
		}
	};

	TEST_CLASS(GlyphImageListTests)
	{
		/** How many pixels an image in the list changes when drawn on white. */
		static int PaintedPixels(HIMAGELIST list, int index, int size)
		{
			BITMAPINFO bmi = {};
			bmi.bmiHeader.biSize = sizeof(bmi.bmiHeader);
			bmi.bmiHeader.biWidth = size;
			bmi.bmiHeader.biHeight = -size;
			bmi.bmiHeader.biPlanes = 1;
			bmi.bmiHeader.biBitCount = 32;
			bmi.bmiHeader.biCompression = BI_RGB;
			void* bits = nullptr;
			HDC dc = CreateCompatibleDC(nullptr);
			HBITMAP bmp = CreateDIBSection(dc, &bmi, DIB_RGB_COLORS, &bits, nullptr, 0);
			HGDIOBJ old = SelectObject(dc, bmp);
			DWORD* px = static_cast<DWORD*>(bits);
			for (int i = 0; i < size * size; i++) px[i] = 0x00FFFFFF;
			ImageList_Draw(list, index, dc, 0, 0, ILD_NORMAL);
			GdiFlush();
			int painted = 0;
			for (int i = 0; i < size * size; i++)
				if ((px[i] & 0x00FFFFFF) != 0x00FFFFFF) painted++;
			SelectObject(dc, old);
			DeleteObject(bmp);
			DeleteDC(dc);
			return painted;
		}

	public:
		TEST_METHOD(HasOneImageOfTheGivenSizePerGlyph)
		{
			const WCHAR glyphs[] = { 0xE8A5, 0xE8E5, 0xE74E };
			HIMAGELIST list = CreateGlyphImageList(glyphs, 3, 24, RGB(0, 0, 0));
			Assert::IsNotNull(list);
			Assert::AreEqual(3, ImageList_GetImageCount(list));
			int cx = 0, cy = 0;
			ImageList_GetIconSize(list, &cx, &cy);
			Assert::AreEqual(24, cx);
			Assert::AreEqual(24, cy);
			ImageList_Destroy(list);
		}

		TEST_METHOD(AGlyphThatDrawsNothingIsNotAnOpaqueSquare)
		{
			// As a glyph missing from the icon font: version 6 image lists draw an image with
			// no alpha anywhere as opaque.
			const WCHAR glyphs[] = { 0x0020 };
			HIMAGELIST list = CreateGlyphImageList(glyphs, 1, 24, RGB(0, 0, 0));
			Assert::IsNotNull(list);
			Assert::IsTrue(PaintedPixels(list, 0, 24) <= 1, L"nothing that can be seen");
			ImageList_Destroy(list);
		}

		TEST_METHOD(GlyphsAreDrawnWhenTheIconFontIsInstalled)
		{
			if (!IsFontInstalled(L"Segoe Fluent Icons") && !IsFontInstalled(L"Segoe MDL2 Assets")) {
				Logger::WriteMessage(L"No Windows icon font here (not Windows?): not checked.");
				return;
			}
			const WCHAR glyphs[] = { 0xE74E, 0x0020 };	// Save, and a space
			HIMAGELIST list = CreateGlyphImageList(glyphs, 2, 32, RGB(0, 0, 0));
			Assert::IsNotNull(list);
			int save = PaintedPixels(list, 0, 32), space = PaintedPixels(list, 1, 32);
			Assert::IsTrue(save > 32, L"the Save glyph covers some pixels");
			Assert::IsTrue(save < 32 * 32, L"but not all: the glyph is drawn with its alpha channel");
			// An image with no alpha anywhere would be drawn as an opaque square.
			Assert::IsTrue(space <= 1, L"a space draws nothing that can be seen");
			ImageList_Destroy(list);
		}
	};

	TEST_CLASS(WindowIconTests)
	{
		static HINSTANCE ThisModule() { return reinterpret_cast<HINSTANCE>(&__ImageBase); }

		/** An icon's width in pixels, or 0 if the handle is not an icon (any more). */
		static int IconWidth(HICON icon)
		{
			ICONINFO ii = {};
			if (!icon || !GetIconInfo(icon, &ii)) return 0;
			BITMAP bm = {};
			GetObject(ii.hbmColor ? ii.hbmColor : ii.hbmMask, sizeof(bm), &bm);
			if (ii.hbmColor) DeleteObject(ii.hbmColor);
			if (ii.hbmMask) DeleteObject(ii.hbmMask);
			return bm.bmWidth;
		}

		static HICON WindowIcon(HWND hwnd, WPARAM which)
		{
			return reinterpret_cast<HICON>(SendMessage(hwnd, WM_GETICON, which, 0));
		}

		static void SetIcons(HWND hwnd, UINT dpi, WORD id = IDI_TEST_ICON)
		{
			SetWindowIconsForDpi(hwnd, ThisModule(), MAKEINTRESOURCEW(id), dpi);
		}

		static HWND CreateTestWindow()
		{
			return CreateWindowExW(0, L"STATIC", L"", WS_OVERLAPPEDWINDOW, 0, 0, 200, 200, nullptr, nullptr, nullptr, nullptr);
		}

	public:
		TEST_METHOD(IconsHaveTheSizesWindowsDrawsThemAtForTheDpi)
		{
			HWND hwnd = CreateTestWindow();
			Assert::IsNotNull(hwnd);
			for (UINT dpi : { 96u, 120u, 144u, 192u }) {
				SetIcons(hwnd, dpi);
				Assert::AreEqual(GetSystemMetricsForDpi(SM_CXICON, dpi), IconWidth(WindowIcon(hwnd, ICON_BIG)), L"Alt+Tab icon");
				Assert::AreEqual(GetSystemMetricsForDpi(SM_CXSMICON, dpi), IconWidth(WindowIcon(hwnd, ICON_SMALL)), L"title bar icon");
			}
			FreeWindowIcons(hwnd);
			DestroyWindow(hwnd);
		}

		TEST_METHOD(IconsAreTwiceAsLargeAt200Percent)
		{
			HWND hwnd = CreateTestWindow();
			SetIcons(hwnd, 96);
			int bigIcon96 = IconWidth(WindowIcon(hwnd, ICON_BIG)), smallIcon96 = IconWidth(WindowIcon(hwnd, ICON_SMALL));
			SetIcons(hwnd, 192);
			Assert::IsTrue(bigIcon96 > 0 && smallIcon96 > 0);
			Assert::AreEqual(2 * bigIcon96, IconWidth(WindowIcon(hwnd, ICON_BIG)));
			Assert::AreEqual(2 * smallIcon96, IconWidth(WindowIcon(hwnd, ICON_SMALL)));
			FreeWindowIcons(hwnd);
			DestroyWindow(hwnd);
		}

		TEST_METHOD(TheIconsReplacedAreDestroyed)
		{
			HWND hwnd = CreateTestWindow();
			SetIcons(hwnd, 96);
			HICON bigIcon = WindowIcon(hwnd, ICON_BIG), smallIcon = WindowIcon(hwnd, ICON_SMALL);
			Assert::IsTrue(IconWidth(bigIcon) > 0 && IconWidth(smallIcon) > 0);
			SetIcons(hwnd, 144);
			Assert::AreEqual(0, IconWidth(bigIcon), L"the old Alt+Tab icon is destroyed");
			Assert::AreEqual(0, IconWidth(smallIcon), L"the old title bar icon is destroyed");
			FreeWindowIcons(hwnd);
			DestroyWindow(hwnd);
		}

		TEST_METHOD(AnIconThatCannotBeLoadedLeavesTheIconsAsTheyWere)
		{
			HWND hwnd = CreateTestWindow();
			SetIcons(hwnd, 96);
			HICON bigIcon = WindowIcon(hwnd, ICON_BIG), smallIcon = WindowIcon(hwnd, ICON_SMALL);
			SetIcons(hwnd, 144, IDI_TEST_NONE);
			Assert::IsTrue(bigIcon == WindowIcon(hwnd, ICON_BIG) && smallIcon == WindowIcon(hwnd, ICON_SMALL));
			Assert::IsTrue(IconWidth(bigIcon) > 0 && IconWidth(smallIcon) > 0, L"and not destroyed");
			FreeWindowIcons(hwnd);
			DestroyWindow(hwnd);
		}

		TEST_METHOD(FreeWindowIconsRemovesAndDestroysThem)
		{
			HWND hwnd = CreateTestWindow();
			SetIcons(hwnd, 120);
			HICON bigIcon = WindowIcon(hwnd, ICON_BIG), smallIcon = WindowIcon(hwnd, ICON_SMALL);
			FreeWindowIcons(hwnd);
			Assert::IsNull(WindowIcon(hwnd, ICON_BIG));
			Assert::IsNull(WindowIcon(hwnd, ICON_SMALL));
			Assert::AreEqual(0, IconWidth(bigIcon));
			Assert::AreEqual(0, IconWidth(smallIcon));
			DestroyWindow(hwnd);
		}
	};
}
