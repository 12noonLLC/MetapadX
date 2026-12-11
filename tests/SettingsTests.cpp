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

// Tests for settings_load.c and settings_save.c, with the settings in an INI file, as the
// portable edition keeps them. (The registry holds the settings of whoever runs the tests.)

#include "metapad_api.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace metapad_tests;

namespace metapad_tests
{
	TEST_CLASS(SettingsTests)
	{
		std::wstring m_ini;

		/** Writes a value to the INI file as a stored setting. */
		void Store(const wchar_t* name, const wchar_t* value)
		{
			Assert::IsTrue(WritePrivateProfileStringW(L"Options", name, value, m_ini.c_str()) != FALSE);
		}

		/** A stored setting, or "(none)" if the INI file does not have it. */
		std::wstring Stored(const wchar_t* name)
		{
			wchar_t value[64];
			GetPrivateProfileStringW(L"Options", name, L"(none)", value, ARRAYSIZE(value), m_ini.c_str());
			return value;
		}

	public:
		TEST_METHOD_INITIALIZE(UseTemporaryIniFile)
		{
			wchar_t dir[MAX_PATH], file[MAX_PATH];
			TestResetGlobals();
			Assert::IsTrue(GetTempPathW(ARRAYSIZE(dir), dir) != 0);
			Assert::IsTrue(GetTempFileNameW(dir, L"mpx", 0, file) != 0);
			m_ini = file;
			TestUseIniFile(file);
		}

		TEST_METHOD_CLEANUP(DeleteIniFile)
		{
			TestUseIniFile(nullptr);
			DeleteFileW(m_ini.c_str());
		}

		TEST_METHOD(DefaultsWhenNothingIsStored)
		{
			LoadOptions();
			const option_struct& o = *TestOptions();
			Assert::IsTrue(o.bSmartHome != FALSE);
			Assert::IsTrue(o.bAutoSaveExt != FALSE);
			Assert::IsTrue(o.bSaveHistory != FALSE);
			Assert::IsTrue(o.bFindAutoSelect != FALSE);
			Assert::IsTrue(o.bFaves != FALSE);
			Assert::IsTrue(o.bShowGotoOffset != FALSE);
			Assert::IsTrue(o.bInsertTime != FALSE);
			Assert::IsTrue(o.bWarningPrompts != FALSE);
			Assert::IsTrue(o.bAlwaysShowScrollbars != FALSE);
			Assert::IsTrue(o.bUndoBufferPrompt != FALSE);
			Assert::IsTrue(o.bKeepRecovery != FALSE);	// keeps unsaved text to recover after a crash
			Assert::IsTrue(o.bCaptionDir == FALSE);	// metapad shows the file's name alone
			Assert::AreEqual(4, o.nTabStops);
			Assert::AreEqual(0, (int)o.nAppTheme);	// light or dark as Windows is
			Assert::AreEqual(0, TestMessageCount());
		}

		TEST_METHOD(TheDefaultPrimaryFontIsConsolas)
		{
			LoadOptions();
			const option_struct& o = *TestOptions();
			Assert::AreEqual(1, o.nPrimaryFont);	// a font of the user's choice, not the stock fixed-width font
			Assert::AreEqual(L"Consolas", o.PrimaryFont.lfFaceName);
			Assert::AreEqual(-15L, o.PrimaryFont.lfHeight);	// 11 pt, in pixels at 96 DPI
		}

		TEST_METHOD(TheDefaultSecondaryFontIsCascadiaMono)
		{
			LoadOptions();
			const option_struct& o = *TestOptions();
			Assert::AreEqual(1, o.nSecondaryFont);	// not the stock ANSI fixed-width font
			// Windows 11 has Cascadia Mono; Windows 10 doesn't, and gets Consolas.
			std::wstring face = o.SecondaryFont.lfFaceName;
			Assert::IsTrue(face == L"Cascadia Mono" || face == L"Consolas", face.c_str());
			Assert::AreEqual(-15L, o.SecondaryFont.lfHeight);	// 11 pt
		}

		// Someone who chose metapad's stock font keeps it.
		TEST_METHOD(AStoredStockFontChoiceIsKept)
		{
			Store(L"nPrimaryFont", L"0");
			LoadOptions();
			Assert::AreEqual(0, TestOptions()->nPrimaryFont);
		}

		// metapad named these settings negatively. Metapad X reads them from settings it imported
		// from metapad, and from a metapad.ini renamed to MetapadX.ini.
		TEST_METHOD(MetapadsNegativeSettingsKeepTheirMeaning)
		{
			Store(L"bNoSmartHome", L"1");
			Store(L"bNoAutoSaveExt", L"1");
			Store(L"bNoSaveHistory", L"1");
			Store(L"bNoFindAutoSelect", L"1");
			Store(L"bNoFaves", L"1");
			Store(L"bHideGotoOffset", L"1");
			Store(L"bDontInsertTime", L"1");
			Store(L"bNoWarningPrompt", L"1");
			Store(L"bHideScrollbars", L"1");
			Store(L"bSuppressUndoBufferPrompt", L"1");
			Store(L"bNoCaptionDir", L"0");
			LoadOptions();
			const option_struct& o = *TestOptions();
			Assert::IsTrue(o.bSmartHome == FALSE);
			Assert::IsTrue(o.bAutoSaveExt == FALSE);
			Assert::IsTrue(o.bSaveHistory == FALSE);
			Assert::IsTrue(o.bFindAutoSelect == FALSE);
			Assert::IsTrue(o.bFaves == FALSE);
			Assert::IsTrue(o.bShowGotoOffset == FALSE);
			Assert::IsTrue(o.bInsertTime == FALSE);
			Assert::IsTrue(o.bWarningPrompts == FALSE);
			Assert::IsTrue(o.bAlwaysShowScrollbars == FALSE);
			Assert::IsTrue(o.bUndoBufferPrompt == FALSE);
			Assert::IsTrue(o.bCaptionDir != FALSE);
		}

		TEST_METHOD(MetapadsNegativeSettingsThatAreOffStayOff)
		{
			Store(L"bNoSmartHome", L"0");
			Store(L"bHideScrollbars", L"0");
			Store(L"bNoCaptionDir", L"1");
			LoadOptions();
			const option_struct& o = *TestOptions();
			Assert::IsTrue(o.bSmartHome != FALSE);
			Assert::IsTrue(o.bAlwaysShowScrollbars != FALSE);
			Assert::IsTrue(o.bCaptionDir == FALSE);
		}

		// Once Metapad X has saved a setting under its own name, metapad's name no longer counts.
		TEST_METHOD(ASettingsOwnNameWinsOverMetapads)
		{
			Store(L"bNoSmartHome", L"1");
			Store(L"bSmartHome", L"1");
			Store(L"bHideScrollbars", L"0");
			Store(L"bAlwaysShowScrollbars", L"0");
			LoadOptions();
			const option_struct& o = *TestOptions();
			Assert::IsTrue(o.bSmartHome != FALSE);
			Assert::IsTrue(o.bAlwaysShowScrollbars == FALSE);
		}

		TEST_METHOD(SavedSettingsLoadAgain)
		{
			LoadOptions();
			option_struct& o = *TestOptions();
			o.bSmartHome = FALSE;
			o.bAutoSaveExt = FALSE;
			o.bCaptionDir = TRUE;
			o.bAlwaysShowScrollbars = FALSE;
			o.nTabStops = 7;
			SaveOptions();
			Assert::AreEqual(0, TestMessageCount());

			// Under the positive names, with the values as they read.
			Assert::AreEqual(L"0", Stored(L"bSmartHome").c_str());
			Assert::AreEqual(L"0", Stored(L"bAutoSaveExt").c_str());
			Assert::AreEqual(L"1", Stored(L"bCaptionDir").c_str());
			Assert::AreEqual(L"1", Stored(L"bFaves").c_str());
			Assert::AreEqual(L"(none)", Stored(L"bNoSmartHome").c_str());
			Assert::AreEqual(L"(none)", Stored(L"bNoCaptionDir").c_str());

			o.bSmartHome = o.bAutoSaveExt = o.bAlwaysShowScrollbars = TRUE;
			o.bCaptionDir = FALSE;
			o.nTabStops = 4;
			LoadOptions();
			Assert::IsTrue(o.bSmartHome == FALSE);
			Assert::IsTrue(o.bAutoSaveExt == FALSE);
			Assert::IsTrue(o.bCaptionDir != FALSE);
			Assert::IsTrue(o.bAlwaysShowScrollbars == FALSE);
			Assert::IsTrue(o.bFaves != FALSE);
			Assert::AreEqual(7, o.nTabStops);
		}

		// Fonts, colours, and margins are stored in base64.
		TEST_METHOD(SavedBinarySettingsLoadAgain)
		{
			LoadOptions();
			option_struct& o = *TestOptions();
			o.rMargins = { 100, 200, 300, 400 };
			o.FontColour2 = RGB(1, 2, 3);
			o.PrimaryFont.lfHeight = -20;
			wcscpy_s(o.PrimaryFont.lfFaceName, LF_FACESIZE, L"Courier New");
			SaveOptions();
			Assert::AreEqual(0, TestMessageCount());

			LoadOptions();
			Assert::AreEqual(100L, o.rMargins.left);
			Assert::AreEqual(200L, o.rMargins.top);
			Assert::AreEqual(300L, o.rMargins.right);
			Assert::AreEqual(400L, o.rMargins.bottom);
			Assert::IsTrue(o.FontColour2 == RGB(1, 2, 3));
			Assert::AreEqual(-20L, o.PrimaryFont.lfHeight);
			Assert::AreEqual(L"Courier New", o.PrimaryFont.lfFaceName);
		}

		// A stored value longer than its setting fills the setting and nothing after it. (metapad
		// wrote past the setting, and past the buffer it read the value into.)
		TEST_METHOD(ALongBinaryValueFillsOnlyItsSetting)
		{
			std::wstring value;
			for (int i = 0; i < 50; ++i)
				value += L"ERER";	// three bytes of 0x11
			Store(L"FontColour2", value.c_str());	// a COLORREF, followed by bSmartHome
			Store(L"rMargins", value.c_str());	// a RECT, followed by PrimaryFont
			LoadOptions();
			const option_struct& o = *TestOptions();
			Assert::IsTrue(o.FontColour2 == 0x11111111u);
			Assert::AreEqual(0x11111111L, o.rMargins.bottom);
			Assert::AreEqual(TRUE, o.bSmartHome);
			Assert::AreEqual(TRUE, o.bAutoSaveExt);
			Assert::AreEqual(FALSE, o.bContextCursor);
			Assert::AreEqual(-15L, o.PrimaryFont.lfHeight);
			Assert::AreEqual(L"Consolas", o.PrimaryFont.lfFaceName);
			Assert::AreEqual(0, TestMessageCount());
		}
	};
}
