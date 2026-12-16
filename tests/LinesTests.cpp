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

// Tests for lines.c, and the line functions in file_utils.c that use it: a line ends with a line
// ending, so a line that word wrap puts on several rows is one line. In a Rich Edit control, as
// Metapad X's editor is, narrow enough that a long line wraps.

#include "metapad_api.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace metapad_tests;

namespace metapad_tests
{
	namespace
	{
		// Three lines. The second, twenty "two"s, wraps onto several rows.
		const wchar_t* const Text =
			L"one\r"
			L"two two two two two two two two two two two two two two two two two two two two\r"
			L"three";
		const LONG SecondStart = 4;			// after "one\r"
		const LONG SecondEnd = 4 + 79;		// its CR
		const LONG ThirdStart = SecondEnd + 1;
		const LONG Length = ThirdStart + 5;
	}

	TEST_CLASS(LinesTests)
	{
		HMODULE m_richEdit = nullptr;
		HWND m_edit = nullptr;

		void SetText(const wchar_t* text)
		{
			SetWindowTextW(m_edit, text);
			LinesTextChanged();	// as EN_CHANGE does in Metapad X
			TestSetEditor(m_edit, TRUE);
		}

		LONG Rows()
		{
			return (LONG)SendMessageW(m_edit, EM_GETLINECOUNT, 0, 0);
		}

	public:
		TEST_METHOD_INITIALIZE(CreateEditor)
		{
			TestResetGlobals();
			TestOptions()->nTabStops = 4;
			m_richEdit = LoadLibraryW(L"msftedit.dll");
			Assert::IsNotNull(m_richEdit);
			m_edit = CreateWindowExW(0, MSFTEDIT_CLASS, L"", WS_POPUP | ES_MULTILINE, 0, 0, 120, 600,
				nullptr, nullptr, GetModuleHandleW(nullptr), nullptr);
			Assert::IsNotNull(m_edit);
			SendMessageW(m_edit, EM_SETTEXTMODE, TM_PLAINTEXT, 0);
			SendMessageW(m_edit, EM_SETTARGETDEVICE, 0, 0);	// word wrap: at the window's width
			TestSetEditor(m_edit, TRUE);
			SetText(Text);
			Assert::AreEqual(Length, (LONG)GetTextChars(NULL));
			Assert::IsTrue(Rows() > 4, L"the second line wraps onto several rows");
		}

		TEST_METHOD_CLEANUP(DestroyEditor)
		{
			TestSetEditor(nullptr, FALSE);
			FreeLines();
			if (m_edit) DestroyWindow(m_edit);
			if (m_richEdit) FreeLibrary(m_richEdit);
		}

		TEST_METHOD(AWrappedLineIsOneLine)
		{
			Assert::AreEqual(3L, CountLines());
			Assert::AreEqual(0L, LineFromChar(0));
			Assert::AreEqual(0L, LineFromChar(3));					// the first line's CR
			Assert::AreEqual(1L, LineFromChar(SecondStart));
			Assert::AreEqual(1L, LineFromChar(SecondStart + 70));	// on a later row
			Assert::AreEqual(1L, LineFromChar(SecondEnd));
			Assert::AreEqual(2L, LineFromChar(ThirdStart));
			Assert::AreEqual(2L, LineFromChar(Length));
		}

		TEST_METHOD(LinesStartAndEndAtLineEndings)
		{
			Assert::AreEqual(0L, LineStartChar(0));
			Assert::AreEqual(3L, LineEndChar(0));
			Assert::AreEqual(SecondStart, LineStartChar(1));
			Assert::AreEqual(SecondEnd, LineEndChar(1));
			Assert::AreEqual(ThirdStart, LineStartChar(2));
			Assert::AreEqual(Length, LineEndChar(2));
			Assert::AreEqual(-1L, LineStartChar(3));
			Assert::AreEqual(-1L, LineEndChar(-1));
		}

		TEST_METHOD(OnlyALinesFirstRowStartsIt)
		{
			LONG secondRow = (LONG)SendMessageW(m_edit, EM_LINEINDEX, 2, 0);	// row 1 is the second line's first

			Assert::IsTrue(IsLineStart(SecondStart));
			Assert::IsTrue(secondRow > SecondStart && secondRow < SecondEnd);
			Assert::IsFalse(IsLineStart(secondRow));
			Assert::IsTrue(IsLineStart(ThirdStart));
		}

		// The status bar's column counts from where the line starts, not the row.
		TEST_METHOD(TheColumnCountsFromTheLinesStart)
		{
			LONG line = -1;

			Assert::AreEqual(71UL, GetColNum(SecondStart + 70, -1, NULL, &line, NULL));
			Assert::AreEqual(1L, line);
		}

		// Go To Line goes to a line, wherever it wraps.
		TEST_METHOD(TheLinesTextIsAllOfIt)
		{
			DWORD len = 0;
			CHARRANGE cr = {};
			LPCTSTR text = GetShadowLine(1, -1, &len, NULL, &cr);

			Assert::AreEqual(79UL, len);
			Assert::AreEqual(SecondStart, cr.cpMin);
			Assert::AreEqual(SecondEnd, cr.cpMax);
			Assert::AreEqual(0, wcsncmp(text, L"two two", 7));
			Assert::AreEqual(78UL, GetCharIndex(79, 1, -1, NULL, NULL, NULL));	// the last "o"
		}

		// Home and Commit Word Wrap work on rows.
		TEST_METHOD(ARowIsPartOfALine)
		{
			DWORD len = 0;
			CHARRANGE cr = {};

			GetShadowRow(1, -1, &len, &cr);
			Assert::AreEqual(SecondStart, cr.cpMin);
			Assert::IsTrue(len > 0 && len < 79);
			Assert::AreEqual((LONG)len, cr.cpMax - cr.cpMin);
		}

		TEST_METHOD(ANewLineEndingIsCounted)
		{
			CHARRANGE cr = { SecondStart + 7, SecondStart + 8 };	// a space: the text keeps its length

			SendMessageW(m_edit, EM_EXSETSEL, 0, (LPARAM)&cr);
			SendMessageW(m_edit, EM_REPLACESEL, FALSE, (LPARAM)L"\r");
			LinesTextChanged();
			Assert::AreEqual(Length, (LONG)GetTextChars(NULL));
			Assert::AreEqual(4L, CountLines());
			Assert::AreEqual(2L, LineFromChar(SecondStart + 8));
		}

		// With word wrap off, a row is a line, and the editor counts them.
		TEST_METHOD(WithoutWordWrapTheEditorCounts)
		{
			SendMessageW(m_edit, EM_SETTARGETDEVICE, 0, 1);	// no word wrap
			TestSetEditor(m_edit, FALSE);
			Assert::AreEqual(3L, Rows());
			Assert::AreEqual(3L, CountLines());
			Assert::AreEqual(1L, LineFromChar(SecondStart + 70));
			Assert::AreEqual(SecondEnd, LineEndChar(1));
		}

		// Right after its text is replaced, the Rich Edit control has laid out only the first rows of a
		// long text, and EM_LINEINDEX answers -1 for the others: there would be no line 334 for its
		// bookmark when a file is opened.
		TEST_METHOD(WithoutWordWrapALineNotYetLaidOutHasItsStartAndEnd)
		{
			const std::wstring line = L"a line\tof text, with a tab, about fifty characters long";
			std::wstring text;
			for (int i = 0; i < 1195; i++)
				text += line + L"\r";
			SendMessageW(m_edit, EM_SETTARGETDEVICE, 0, 1);	// no word wrap
			TestSetEditor(m_edit, FALSE);
			SetText(text.c_str());
			TestSetEditor(m_edit, FALSE);
			const LONG start = 333 * (LONG)(line.size() + 1);
			Assert::AreEqual(start, LineStartChar(333));
			Assert::AreEqual(start + (LONG)line.size(), LineEndChar(333));
			Assert::AreEqual(-1L, LineStartChar(1196), L"no such line");
		}
	};
}
