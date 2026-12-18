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

// Tests for tail.c: which bytes at the end of what was added to a file wait for the next change,
// because the rest of their character, or the LF after a CR, isn't written yet.

#include "metapad_api.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace metapad_tests;

namespace metapad_tests
{
	static int Keep(const std::string& bytes, WORD enc, WORD lfmt = FC_LFMT_UNIX)
	{
		return (int)TailBytesToKeep((const BYTE*)bytes.data(), (DWORD)bytes.size(), enc, lfmt);
	}

	TEST_CLASS(TailTests)
	{
	public:
		TEST_METHOD(WholeUtf8CharactersAreTaken)
		{
			Assert::AreEqual(0, Keep("abc", FC_ENC_UTF8));
			Assert::AreEqual(0, Keep("caf\xC3\xA9", FC_ENC_UTF8));
			Assert::AreEqual(0, Keep("\xE2\x82\xAC", FC_ENC_UTF8), L"a euro sign");
			Assert::AreEqual(0, Keep("a\xF0\x9F\x98\x80", FC_ENC_UTF8), L"an emoji");
			Assert::AreEqual(0, Keep("", FC_ENC_UTF8));
		}

		TEST_METHOD(APartUtf8CharacterWaits)
		{
			Assert::AreEqual(1, Keep("caf\xC3", FC_ENC_UTF8));
			Assert::AreEqual(2, Keep("a\xE2\x82", FC_ENC_UTF8));
			Assert::AreEqual(3, Keep("a\xF0\x9F\x98", FC_ENC_UTF8));
			Assert::AreEqual(1, Keep("\xF0", FC_ENC_UTF8));
			Assert::AreEqual(1, Keep("caf\xC3", FC_ENC_ANSI), L"an ANSI file may be UTF-8 that was ASCII so far");
		}

		TEST_METHOD(ACrWaitsForItsLfInAWindowsFile)
		{
			Assert::AreEqual(1, Keep("line\r", FC_ENC_UTF8, FC_LFMT_DOS));
			Assert::AreEqual(0, Keep("line\r\n", FC_ENC_UTF8, FC_LFMT_DOS));
			Assert::AreEqual(0, Keep("line\r", FC_ENC_UTF8, FC_LFMT_MAC), L"a CR is the whole line ending");
			Assert::AreEqual(2, Keep("line\r\xC3", FC_ENC_UTF8, FC_LFMT_DOS), L"and a part character after it");
			Assert::AreEqual(1, Keep("line\r", FC_ENC_ANSI, FC_LFMT_DOS));
		}

		TEST_METHOD(Utf16WaitsForWholeUnitsAndPairs)
		{
			Assert::AreEqual(0, Keep(std::string("a\0b\0", 4), FC_ENC_UTF16));
			Assert::AreEqual(1, Keep(std::string("a\0b", 3), FC_ENC_UTF16), L"half a unit");
			Assert::AreEqual(2, Keep(std::string("a\0\x3D\xD8", 4), FC_ENC_UTF16), L"the first of a surrogate pair");
			Assert::AreEqual(0, Keep(std::string("\x3D\xD8\x00\xDE", 4), FC_ENC_UTF16), L"a whole pair");
			Assert::AreEqual(2, Keep(std::string("a\0\r\0", 4), FC_ENC_UTF16, FC_LFMT_DOS));
			Assert::AreEqual(0, Keep(std::string("a\0\r\0", 4), FC_ENC_UTF16, FC_LFMT_UNIX));
			Assert::AreEqual(2, Keep(std::string("\0a\0\r", 4), FC_ENC_UTF16BE, FC_LFMT_DOS), L"big-endian");
			Assert::AreEqual(3, Keep(std::string("\0a\xD8\x3D\0", 5), FC_ENC_UTF16BE), L"big-endian pair, and half a unit");
		}

		TEST_METHOD(InTailModeOnlyCommandsThatChangeTheTextAreTurnedAway)
		{
			wchar_t dir[MAX_PATH], file[MAX_PATH];
			Assert::IsTrue(GetTempPathW(ARRAYSIZE(dir), dir) != 0);
			Assert::IsTrue(GetTempFileNameW(dir, L"mpx", 0, file) != 0);
			TestResetGlobals();
			TestSetDocumentFile(file);

			Assert::IsFalse(TailBlocksCommand(ID_LINES_DELETE) != FALSE, L"not tailing");
			StartTail();
			Assert::IsTrue(IsTailing() != FALSE);
			for (WORD id : { ID_LINES_DELETE, ID_MYEDIT_PASTE, ID_MYEDIT_UNDO, ID_DATE_TIME, ID_REPLACE, ID_STRIP_TRAILING_WS, ID_SHIFT_DELETE, ID_MACRO_1 })
				Assert::IsTrue(TailBlocksCommand(id) != FALSE, std::to_wstring(id).c_str());
			for (WORD id : { ID_MYEDIT_COPY, ID_FIND, ID_FIND_NEXT, ID_GOTOLINE, ID_GOTO_CLOSING, ID_TAIL, ID_MYEDIT_SELECTALL, ID_BOOKMARK_TOGGLE })
				Assert::IsFalse(TailBlocksCommand(id) != FALSE, std::to_wstring(id).c_str());
			StopTail();
			Assert::IsFalse(TailBlocksCommand(ID_LINES_DELETE) != FALSE, L"tail mode off");

			TestSetDocumentFile(nullptr);
			DeleteFileW(file);
		}
	};
}
