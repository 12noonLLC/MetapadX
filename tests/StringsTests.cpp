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

// Tests for strings.c: the escape sequences of the Find, Replace and Insert dialogs and of
// macros, and the built-in string table.

#include "metapad_api.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace metapad_tests;

namespace metapad_tests
{
	/** The result of ParseForEscapeSeqs on some text: whether it succeeded, and the text after. */
	struct Parsed
	{
		bool ok;
		std::wstring text;
		std::vector<BYTE> specials;	// the wildcard kind at each position, when there are any
	};

	static Parsed Parse(const wchar_t* input, bool wantSpecials = false)
	{
		std::vector<wchar_t> buf(input, input + wcslen(input) + 1);
		buf.resize(buf.size() + 16, 0);
		LPBYTE specials = nullptr;
		Parsed p;
		p.ok = ParseForEscapeSeqs(buf.data(), wantSpecials ? &specials : nullptr, nullptr) != FALSE;
		p.text = buf.data();
		if (specials) {
			p.specials.assign(specials, specials + p.text.size());
			TestHeapFree(specials);
		}
		return p;
	}

	static std::wstring Escape(const wchar_t* input)
	{
		std::vector<wchar_t> buf(MAXMACRO + 1, 0);
		StringCchCopyW(buf.data(), MAXMACRO, input);
		Assert::IsTrue(EncodeWithEscapeSeqs(buf.data()) != FALSE);
		return buf.data();
	}

	TEST_CLASS(EscapeSequenceTests)
	{
	public:
		TEST_METHOD_INITIALIZE(Reset) { TestResetGlobals(); }

		TEST_METHOD(PlainTextIsUnchanged)
		{
			Parsed p = Parse(L"plain text, 100% (no escapes)");
			Assert::IsTrue(p.ok);
			Assert::AreEqual(L"plain text, 100% (no escapes)", p.text.c_str());
		}

		TEST_METHOD(EmptyTextIsFine)
		{
			Assert::IsTrue(Parse(L"").ok);
			Assert::IsTrue(ParseForEscapeSeqs(nullptr, nullptr, nullptr) != FALSE);
		}

		TEST_METHOD(NewlineIsTheEditorsLineBreak)
		{
			// The editor control breaks lines with CR alone.
			Assert::AreEqual(L"a\\rb", Visible(Parse(L"a\\nb").text).c_str());
		}

		TEST_METHOD(UppercaseRAndNAreCrAndLf)
		{
			Assert::AreEqual(L"\\r\\n", Visible(Parse(L"\\R\\N").text).c_str());
		}

		TEST_METHOD(CEscapesAreTheirControlCharacters)
		{
			Assert::AreEqual(L"\\t\\x07\\x0C\\x0B", Visible(Parse(L"\\t\\a\\f\\v").text).c_str());
		}

		TEST_METHOD(BackslashBackslashIsOneBackslash)
		{
			Assert::AreEqual(L"C:\\Temp", Parse(L"C:\\\\Temp").text.c_str());
		}

		TEST_METHOD(OctalTakesThreeDigits)
		{
			Assert::AreEqual(L"A1", Parse(L"\\1011").text.c_str());
			Assert::AreEqual(L"A", Parse(L"\\o101").text.c_str());
		}

		TEST_METHOD(LowercaseXTakesTwoHexDigits)
		{
			Assert::AreEqual(L"A42", Parse(L"\\x4142").text.c_str());
		}

		TEST_METHOD(UppercaseXTakesAllTheHexDigitsThatFollow)
		{
			Assert::AreEqual(L"ABC", Parse(L"\\X414243").text.c_str());
			Assert::AreEqual(L"AB\\r", Visible(Parse(L"\\X4142\\n").text).c_str());
		}

		TEST_METHOD(UTakesFourHexDigitsOfUtf16)
		{
			Assert::AreEqual(L"\x20AC" L"5", Parse(L"\\u20AC5").text.c_str());
			Assert::AreEqual(L"\x20AC\x00E9", Parse(L"\\U20AC00E9").text.c_str());
		}

		TEST_METHOD(DecimalBinaryAndBase64)
		{
			Assert::AreEqual(L"A", Parse(L"\\d065").text.c_str());
			Assert::AreEqual(L"A", Parse(L"\\b01000001").text.c_str());
			Assert::AreEqual(L"ABC", Parse(L"\\sQUJD").text.c_str());
		}

		TEST_METHOD(ANulBecomesTheNulSymbol)
		{
			// The editor cannot hold a NUL: it is shown as U+2400 and saved as NUL (see ImportBinary).
			Assert::AreEqual(L"a\x2400" L"b", Parse(L"a\\x00b").text.c_str());
		}

		TEST_METHOD(InvalidDigitsAfterAnExplicitBaseFail)
		{
			Assert::IsFalse(Parse(L"\\xZZ").ok);
			Assert::IsFalse(Parse(L"\\d").ok);
			Assert::AreEqual(0, TestMessageCount(), L"no message without an error context");
		}

		TEST_METHOD(AFailureIsReportedWithItsContext)
		{
			wchar_t buf[32] = L"find \\xZZ";
			Assert::IsFalse(ParseForEscapeSeqs(buf, nullptr, L"Find what") != FALSE);
			Assert::AreEqual(1, TestMessageCount());
			std::wstring message = TestLastMessage();
			Assert::IsTrue(message.find(L"Find what") != std::wstring::npos, message.c_str());
		}

		TEST_METHOD(ALongErrorContextIsCutShort)
		{
			// The context has room for 31 characters in the message: a longer one (as a
			// translation could be) is cut, not written past it.
			std::wstring context(200, L'x');
			wchar_t buf[32] = L"\\xZZ";
			Assert::IsFalse(ParseForEscapeSeqs(buf, nullptr, context.c_str()) != FALSE);
			Assert::AreEqual(1, TestMessageCount());
			std::wstring message = TestLastMessage();
			Assert::IsTrue(message.find(std::wstring(31, L'x')) != std::wstring::npos, message.c_str());
			Assert::IsTrue(message.find(std::wstring(32, L'x')) == std::wstring::npos, message.c_str());
		}

		TEST_METHOD(AnUnknownEscapeIsTheCharacterItself)
		{
			Assert::AreEqual(L"q", Parse(L"\\q").text.c_str());
		}

		TEST_METHOD(WildcardsAreMarkedInTheSpecials)
		{
			Parsed p = Parse(L"a\\_b\\?c\\*d\\-e\\+f", true);
			Assert::IsTrue(p.ok);
			Assert::AreEqual(11, (int)p.text.size());
			Assert::AreEqual(L"00 01 00 02 00 03 00 04 00 05 00", Hex(p.specials).c_str());
		}

		TEST_METHOD(WildcardsWithoutSpecialsAreLeftUnmarked)
		{
			Parsed p = Parse(L"a\\?b");
			Assert::IsTrue(p.ok);
			Assert::AreEqual(3, (int)p.text.size());
			Assert::IsTrue(p.specials.empty());
		}

		TEST_METHOD(RandomCharactersArePrintable)
		{
			TestSetRandomSeed(12345);
			Parsed p = Parse(L"\\$\\$\\$\\$\\$\\$\\$\\$", true);
			Assert::AreEqual(8, (int)p.text.size());
			for (wchar_t c : p.text)
				Assert::IsTrue(c >= 0x20 && c < 0x80, L"in the printable ASCII range");
			Assert::AreEqual(6, (int)p.specials[0]);
		}

		TEST_METHOD(EscapingWritesLineBreaksTabsAndBackslashes)
		{
			Assert::AreEqual(L"a\\nb\\tc\\\\d", Escape(L"a\r\nb\tc\\d").c_str());
		}

		TEST_METHOD(EscapedTextParsesBackToTheOriginal)
		{
			const wchar_t* texts[] = { L"line 1\rline 2\r", L"tab\there", L"C:\\Users\\x", L"\\x41 is not hex", L"" };
			for (const wchar_t* text : texts) {
				std::wstring escaped = Escape(text);
				Parsed p = Parse(escaped.c_str());
				Assert::IsTrue(p.ok, escaped.c_str());
				Assert::AreEqual(Visible(text).c_str(), Visible(p.text).c_str());
			}
		}

		TEST_METHOD(EscapingFailsWhenTheResultWouldNotFit)
		{
			std::vector<wchar_t> buf(MAXMACRO + 1, L'\t');
			buf[MAXMACRO - 1] = 0;
			Assert::IsFalse(EncodeWithEscapeSeqs(buf.data()) != FALSE);
		}
	};

	TEST_CLASS(StringTableTests)
	{
	public:
		TEST_METHOD(ReturnsTheBuiltInEnglishStrings)
		{
			Assert::AreEqual(L"Invalid characters in base-%d string", GetString(IDS_ESCAPE_BADCHARS));
			Assert::AreEqual(L"Find what", GetString(IDS_ESCAPE_CTX_FIND));
		}

		TEST_METHOD(TheProductNameIsMetapadX)
		{
			Assert::AreEqual(L"Metapad X", GetString(STR_METAPAD));
		}

		TEST_METHOD(AnUnknownIdIsAnEmptyString)
		{
			LPCTSTR s = GetString(65000);
			Assert::IsNotNull(s);
			Assert::AreEqual(L"", s);
		}

		TEST_METHOD(EveryStringIdInTheTableResolves)
		{
			// Each ID in resource.h's string ranges gives a string (an empty one if unused),
			// and asking again gives the same string.
			for (WORD id = 1; id < 1000; id++) {
				LPCTSTR a = GetString(id);
				Assert::IsNotNull(a);
				std::wstring first = a;
				Assert::AreEqual(first.c_str(), GetString(id));
			}
		}

		TEST_METHOD(SettingsCheckBoxesArePhrasedPositively)
		{
			// A label says what happens when its box is checked ("Auto-save extensions"), never what
			// does not ("Don't auto-save extensions").
			const wchar_t* negatives[] = { L"Don't", L"Do not", L"Disable", L"Hide", L"Suppress", L"Skip", L"Never", L"No " };
			const WORD pages[] = { IDDC_SETTINGS_GENERAL_BASE, IDDC_SETTINGS_APPEARANCE_BASE, IDDC_SETTINGS_EDITING_BASE,
				IDDC_SETTINGS_INSERT_BASE, IDDC_SETTINGS_FIND_BASE, IDDC_SETTINGS_FILES_BASE, IDDC_SETTINGS_VIEWERS_BASE };
			for (WORD page : pages) {
				for (WORD id = page; id < page + 100; id++) {
					std::wstring label;
					for (LPCTSTR p = GetString(id); *p; p++)
						if (*p != L'&') label += *p;	// without the access key's marker
					for (const wchar_t* negative : negatives)
						Assert::IsTrue(label.rfind(negative, 0) != 0, label.c_str());
				}
			}
		}

		TEST_METHOD(RetiredNegativeLabelsHaveNoString)
		{
			// metapad 3.7 language plugins hold these check boxes' old, negative labels ("Disable smart home").
			// The boxes now mean the opposite and have new IDs. The old IDs stay unused, or a plugin's label
			// would appear on a check box that does the opposite (see "Retired check boxes" in resource.h).
			const WORD retired[] = { 21236, 24736, 24743, 24744, 24759, 24769, 24771, 24775, 24776, 24777, 24778,
				40102,		// the escape sequence menu's "Disabled", now "Use Escape Sequences" (ID_ESCAPE_ENABLE)
				494 };		// " Line: %s/%s": a 3.7 plugin's has two %s, and the status bar's line cell now has one
			for (WORD id : retired)
				Assert::AreEqual(L"", GetString(id));
			Assert::AreEqual(L"&Add a file name extension when saving", GetString(IDDC_SETTINGS_FILES_BASE + IDC_AUTO_SAVE_EXTENSIONS % 100));
			Assert::AreEqual(L"Show the &folder in the title bar", GetString(IDDC_SETTINGS_GENERAL_BASE + IDC_CAPTION_DIR % 100));
			Assert::AreEqual(L"Use Escape Sequences", GetString(ID_ESCAPE_ENABLE));
		}

		TEST_METHOD(RetiredSettingsPagesHaveNoStrings)
		{
			// metapad 3.7's four Settings pages became seven in 4.0, with new IDs. A 3.7 language plugin holds
			// the old pages' labels by page and by position, so the old IDs stay unused: the plugin's labels
			// never reach the new pages (see IDD_SETTINGS_GENERAL in resource.h).
			const WORD pages[] = { 112, 124, 1547, 1549 };
			for (WORD id : pages)
				Assert::AreEqual(L"", GetString(id));
			const WORD ranges[] = { 21200, 22400, 24700, 31200, 32400, 34900 };
			for (WORD base : ranges)
				for (WORD id = base; id < base + 100; id++)
					Assert::AreEqual(L"", GetString(id));
		}

		TEST_METHOD(SettingsPagesHaveTitles)
		{
			const WORD pages[] = { IDD_SETTINGS_GENERAL, IDD_SETTINGS_APPEARANCE, IDD_SETTINGS_EDITING,
				IDD_SETTINGS_INSERT, IDD_SETTINGS_FIND, IDD_SETTINGS_FILES, IDD_SETTINGS_VIEWERS };
			for (WORD id : pages)
				Assert::AreNotEqual(L'\0', *GetString(id));
			Assert::AreEqual(L"Viewers", GetString(IDD_SETTINGS_VIEWERS));
		}

		TEST_METHOD(AcceleratorTextIsTakenFromTheOriginal)
		{
			wchar_t buf[MAXSTRING];
			Assert::AreEqual(L"&Ouvrir\tCtrl+O", (LPCWSTR)AlterMenuAccelText(L"&Ouvrir\tCtrl+X", L"&Open\tCtrl+O", buf, ARRAYSIZE(buf)));
			Assert::AreEqual(L"&Ouvrir\tCtrl+O", (LPCWSTR)AlterMenuAccelText(L"&Ouvrir", L"&Open\tCtrl+O", buf, ARRAYSIZE(buf)));
		}

		TEST_METHOD(AcceleratorTextStaysWithinTheBufferSize)
		{
			const wchar_t zeros[8] = {};
			GuardedBuffer guarded(zeros, sizeof(zeros));	// a write past these 8 characters faults
			wchar_t* buf = reinterpret_cast<wchar_t*>(guarded.data());
			Assert::AreEqual(L"&Ouvrir", (LPCWSTR)AlterMenuAccelText(L"&Ouvrir le fichier\tCtrl+X", L"&Open\tCtrl+O", buf, 8));
		}

		TEST_METHOD(TextWithoutAcceleratorsIsReturnedAsItIs)
		{
			wchar_t buf[MAXSTRING];
			LPCTSTR src = L"&Ouvrir";
			Assert::IsTrue(AlterMenuAccelText(src, L"&Open", buf, ARRAYSIZE(buf)) == src);
		}

		TEST_METHOD(AnAcceleratorIsDroppedWhenTheOriginalHasNone)
		{
			wchar_t buf[MAXSTRING];
			Assert::AreEqual(L"&Ouvrir", (LPCWSTR)AlterMenuAccelText(L"&Ouvrir\tCtrl+X", L"&Open", buf, ARRAYSIZE(buf)));
		}
	};
}
