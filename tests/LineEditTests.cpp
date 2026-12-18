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

// Tests for line_edit.c: duplicating, deleting, moving, and sorting lines, and removing duplicates, in a Rich
// Edit control with word wrap, as Metapad X's editor is.

#include "metapad_api.h"
#include <algorithm>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace metapad_tests;

namespace metapad_tests
{
	TEST_CLASS(LineEditTests)
	{
		HMODULE m_richEdit = nullptr;
		HWND m_edit = nullptr;

		/**
		 * Puts text in the editor, runs a command, and gives the text after it. In both, '/' is a line
		 * ending, and '[' and ']' are around the selection, or '|' is the caret.
		 */
		std::wstring Run(WORD command, std::wstring text)
		{
			CHARRANGE cr = { 0, 0 };
			std::wstring plain;
			for (wchar_t c : text) {
				if (c == L'[') cr.cpMin = (LONG)plain.size();
				else if (c == L']') cr.cpMax = (LONG)plain.size();
				else if (c == L'|') cr.cpMin = cr.cpMax = (LONG)plain.size();
				else plain += c == L'/' ? L'\r' : c;
			}
			SetWindowTextW(m_edit, plain.c_str());
			SendMessageW(m_edit, EM_EMPTYUNDOBUFFER, 0, 0);
			LinesTextChanged();
			SendMessageW(m_edit, EM_EXSETSEL, 0, (LPARAM)&cr);
			EditLines(command);
			return Shown();
		}

		std::wstring Shown()
		{
			GETTEXTLENGTHEX length = { GTL_NUMCHARS | GTL_PRECISE, 1200 };
			std::vector<wchar_t> buffer(SendMessageW(m_edit, EM_GETTEXTLENGTHEX, (WPARAM)&length, 0) + 1);
			TEXTRANGEW tr = { { 0, (LONG)buffer.size() - 1 }, buffer.data() };
			SendMessageW(m_edit, EM_GETTEXTRANGE, 0, (LPARAM)&tr);
			std::wstring s(buffer.data());
			CHARRANGE cr;
			SendMessageW(m_edit, EM_EXGETSEL, 0, (LPARAM)&cr);
			if (cr.cpMin == cr.cpMax)
				s.insert(cr.cpMin, L"|");
			else {
				s.insert(min((size_t)cr.cpMax, s.size()), L"]");
				s.insert(cr.cpMin, L"[");
			}
			for (wchar_t& c : s) if (c == L'\r') c = L'/';
			return s;
		}

		/** Where the command said the lines went, as "1,0,2 +0". */
		std::wstring Moved()
		{
			LONG count, added;
			const LONG* moved = TestMovedLines(&count, &added);
			std::wstring s;
			for (LONG i = 0; i < count; i++) s += (i ? L"," : L"") + std::to_wstring(moved[i]);
			return s + (added < 0 ? L" " : L" +") + std::to_wstring(added);
		}

		void Expect(const wchar_t* after, WORD command, const wchar_t* before)
		{
			Assert::AreEqual(after, Run(command, before).c_str(), before);
		}

	public:
		TEST_METHOD_INITIALIZE(CreateEditor)
		{
			TestResetGlobals();
			m_richEdit = LoadLibraryW(L"msftedit.dll");
			Assert::IsNotNull(m_richEdit);
			m_edit = CreateWindowExW(0, MSFTEDIT_CLASS, L"", WS_POPUP | ES_MULTILINE, 0, 0, 120, 600,
				nullptr, nullptr, GetModuleHandleW(nullptr), nullptr);
			Assert::IsNotNull(m_edit);
			SendMessageW(m_edit, EM_SETTEXTMODE, TM_PLAINTEXT, 0);
			SendMessageW(m_edit, EM_SETTARGETDEVICE, 0, 0);	// word wrap: at the window's width
			TestSetEditor(m_edit, TRUE);
		}

		TEST_METHOD_CLEANUP(DestroyEditor)
		{
			TestSetEditor(nullptr, FALSE);
			FreeLines();
			if (m_edit) DestroyWindow(m_edit);
			if (m_richEdit) FreeLibrary(m_richEdit);
		}

		TEST_METHOD(DuplicateCopiesTheCaretsLine)
		{
			Expect(L"one/two/t|wo/three", ID_LINES_DUPLICATE, L"one/t|wo/three");
			Assert::AreEqual(L"0 +1", Moved().c_str(), L"a bookmark stays on the first one");
			Expect(L"one/one|", ID_LINES_DUPLICATE, L"one|");
			Expect(L"one//|", ID_LINES_DUPLICATE, L"one/|");
		}

		TEST_METHOD(DuplicateCopiesTheSelectedLinesWhole)
		{
			Expect(L"one/two/o[ne/tw]o/three", ID_LINES_DUPLICATE, L"o[ne/tw]o/three");
			Expect(L"one/two/[one/two/]three", ID_LINES_DUPLICATE, L"[one/two/]three");
		}

		TEST_METHOD(DeleteTakesTheCaretsLine)
		{
			Expect(L"one/th|ree", ID_LINES_DELETE, L"one/tw|o/three");
			Expect(L"tw|o", ID_LINES_DELETE, L"on|e/two");
			Expect(L"one/x|/end", ID_LINES_DELETE, L"one/thr|ee/x/end");	// a shorter line: at its end
		}

		TEST_METHOD(DeleteTakesTheLastLineWithTheEndingBeforeIt)
		{
			Expect(L"on|e", ID_LINES_DELETE, L"one/tw|o");
			Expect(L"|one", ID_LINES_DELETE, L"one/|");
			Expect(L"|", ID_LINES_DELETE, L"on|e");
		}

		TEST_METHOD(DeleteLeavesEmptyTextAlone)
		{
			Expect(L"|", ID_LINES_DELETE, L"|");
			Assert::IsFalse(SendMessageW(m_edit, EM_CANUNDO, 0, 0) != 0);
		}

		TEST_METHOD(DeleteTakesTheSelectedLinesWhole)
		{
			Expect(L"a/f|our", ID_LINES_DELETE, L"a/o[ne/tw]o/four");
			Expect(L"|three", ID_LINES_DELETE, L"[one/two/]three");
		}

		TEST_METHOD(MoveUp)
		{
			Expect(L"one/th|ree/two", ID_LINES_UP, L"one/two/th|ree");
			Assert::AreEqual(L"1,0 +0", Moved().c_str());
			Expect(L"b/a[a/d]d/c/e", ID_LINES_UP, L"b/c/a[a/d]d/e");
		}

		TEST_METHOD(MoveDown)
		{
			Expect(L"two/o|ne/three", ID_LINES_DOWN, L"o|ne/two/three");
			Assert::AreEqual(L"1,0 +0", Moved().c_str());
			Expect(L"c/[a/b/]d", ID_LINES_DOWN, L"[a/b/]c/d");
		}

		TEST_METHOD(MovesStopAtTheEnds)
		{
			Expect(L"o|ne/two", ID_LINES_UP, L"o|ne/two");
			Expect(L"one/t|wo", ID_LINES_DOWN, L"one/t|wo");
			Assert::IsFalse(SendMessageW(m_edit, EM_CANUNDO, 0, 0) != 0, L"the text wasn't touched");
		}

		TEST_METHOD(AWrappedLineMovesWhole)
		{
			const std::wstring longLine = L"two two two two two two two two two two two two two two two two two";
			Assert::AreEqual((longLine + L"/o|ne").c_str(), Run(ID_LINES_DOWN, L"o|ne/" + longLine).c_str());
		}

		TEST_METHOD(SortSortsTheWholeTextWithoutASelection)
		{
			Expect(L"a/b|/c", ID_LINES_SORT, L"c/b|/a");
			Expect(L"a/b/c/|", ID_LINES_SORT, L"c/a/b/|");		// the last line ending stays last
			Assert::AreEqual(L"2,0,1 +0", Moved().c_str());
		}

		TEST_METHOD(SortSortsTheSelectedLines)
		{
			Expect(L"z/[a/b/c]/a", ID_LINES_SORT, L"z/c[/b/a]/a");
		}

		TEST_METHOD(SortIsForPeople)
		{
			Expect(L"|/apple/Apple/banana/file2/file10", ID_LINES_SORT, L"file10/banana/Apple/|/file2/apple");
		}

		TEST_METHOD(SortedTextIsNotTouched)
		{
			Expect(L"a/|b/c", ID_LINES_SORT, L"a/|b/c");
			Assert::IsFalse(SendMessageW(m_edit, EM_CANUNDO, 0, 0) != 0);
		}

		TEST_METHOD(RemoveDuplicatesKeepsTheFirst)
		{
			Expect(L"b/a/B/c|", ID_LINES_UNIQUE, L"b/a/b/B/a/c|");
			Assert::AreEqual(L"0,1,0,2,1,3 -2", Moved().c_str(), L"a removed line's bookmark goes to the line like it");
			Expect(L"[a/b]/a", ID_LINES_UNIQUE, L"[a/b/a]/a");
		}

		TEST_METHOD(OneUndoTakesItBack)
		{
			Run(ID_LINES_SORT, L"c/b/a|");
			SendMessageW(m_edit, EM_UNDO, 0, 0);
			std::wstring s = Shown();
			s.erase(std::remove_if(s.begin(), s.end(), [](wchar_t c) { return c == L'[' || c == L']' || c == L'|'; }), s.end());
			Assert::AreEqual(L"c/b/a", s.c_str());
			Assert::IsFalse(SendMessageW(m_edit, EM_CANUNDO, 0, 0) != 0);
		}

		TEST_METHOD(ManyLines)
		{
			std::wstring before, after;
			for (int i = 0; i < 3000; i++) {
				before += std::to_wstring(i * 7919 % 3000) + L"/";
				after += std::to_wstring(i) + L"/";
			}
			Assert::AreEqual((after + L"|").c_str(), Run(ID_LINES_SORT, before + L"|").c_str());
		}
	};

	// WholeLines widens the selection for Indent, Unindent, Strip First Character, Strip Trailing
	// Whitespace, and Quote. The text has the editor's line endings, CR.
	TEST_CLASS(WholeLinesTests)
	{
		static std::wstring Lines(const std::wstring& text, LONG start, LONG end)
		{
			CHARRANGE cr = WholeLines(text.c_str(), (LONG)text.size(), CHARRANGE{ start, end });
			return std::to_wstring(cr.cpMin) + L"-" + std::to_wstring(cr.cpMax);
		}

	public:
		TEST_METHOD(TheCaretAtTheStartOfTheTextIsOnTheFirstLine)
		{
			Assert::AreEqual(L"0-5", Lines(L"abc  \rdef", 0, 0).c_str());
		}

		TEST_METHOD(TheCaretInALineIsOnThatLine)
		{
			Assert::AreEqual(L"4-9", Lines(L"abc\rdef  \rghi", 5, 5).c_str());
		}

		TEST_METHOD(TheCaretAtTheEndOfTheTextStaysInTheText)
		{
			Assert::AreEqual(L"4-7", Lines(L"abc\rdef", 7, 7).c_str());
		}

		TEST_METHOD(EmptyTextHasNoLines)
		{
			Assert::AreEqual(L"0-0", Lines(L"", 0, 0).c_str());
		}

		TEST_METHOD(ASelectionTakesEveryLineItTouches)
		{
			Assert::AreEqual(L"0-5", Lines(L"ab\rcd\ref", 1, 4).c_str());
		}

		TEST_METHOD(ASelectionEndingAtTheStartOfALineLeavesThatLineOut)
		{
			Assert::AreEqual(L"0-2", Lines(L"ab\rcd\ref", 0, 3).c_str());
		}

		TEST_METHOD(OnlyLineEndingsEndBeforeTheyStart)
		{
			CHARRANGE cr = WholeLines(L"\rabc", 4, CHARRANGE{ 0, 0 });
			Assert::IsTrue(cr.cpMax < cr.cpMin);
		}
	};
}
