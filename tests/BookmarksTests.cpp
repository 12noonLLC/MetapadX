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

// Tests for bookmarks.c: the bookmarks keep their lines while the editor's text is replaced.

#include "metapad_api.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace metapad_tests;

namespace metapad_tests
{
	TEST_CLASS(BookmarksTests)
	{
		HMODULE m_richEdit = nullptr;
		HWND m_edit = nullptr;
		static WNDPROC s_editProc;

		/** As gutter.c's editor subclass has it: the bookmarks before and after the text is replaced. */
		static LRESULT CALLBACK EditProc(HWND hwndEdit, UINT msg, WPARAM wParam, LPARAM lParam)
		{
			if (msg == WM_SETTEXT)
				TestedBookmarksBeforeSetText();
			LRESULT result = CallWindowProcW(s_editProc, hwndEdit, msg, wParam, lParam);
			if (msg == WM_SETTEXT) {
				LinesTextChanged();
				TestedBookmarksAfterSetText();
			}
			return result;
		}

		/** Puts text in the editor, '/' being a line ending. */
		void SetText(std::wstring text)
		{
			for (wchar_t& c : text) if (c == L'/') c = L'\r';
			SetWindowTextW(m_edit, text.c_str());
		}

		/** Bookmarks a line, counted from 1, as Edit > Bookmarks > Toggle Bookmark does there. */
		void Mark(LONG line)
		{
			CHARRANGE cr;
			cr.cpMin = cr.cpMax = LineStartChar(line - 1);
			SendMessageW(m_edit, EM_EXSETSEL, 0, (LPARAM)&cr);
			ToggleBookmark();
		}

		/** The bookmarked lines, counted from 1: "2,5". */
		std::wstring Marked()
		{
			std::wstring s;
			for (LONG line = 0; line < CountLines(); line++) {
				if (IsBookmarkOnLine(LineStartChar(line), LineStartChar(line + 1)))
					s += (s.empty() ? L"" : L",") + std::to_wstring(line + 1);
			}
			return s;
		}

	public:
		TEST_METHOD_INITIALIZE(CreateEditor)
		{
			TestResetGlobals();
			m_richEdit = LoadLibraryW(L"msftedit.dll");
			Assert::IsNotNull(m_richEdit);
			m_edit = CreateWindowExW(0, MSFTEDIT_CLASS, L"", WS_POPUP | ES_MULTILINE, 0, 0, 400, 600,
				nullptr, nullptr, GetModuleHandleW(nullptr), nullptr);
			Assert::IsNotNull(m_edit);
			SendMessageW(m_edit, EM_SETTEXTMODE, TM_PLAINTEXT, 0);
			s_editProc = (WNDPROC)SetWindowLongPtrW(m_edit, GWLP_WNDPROC, (LONG_PTR)EditProc);
			TestSetEditor(m_edit, FALSE);
			SetText(L"one/two/three/four/five/six");
		}

		TEST_METHOD_CLEANUP(DestroyEditor)
		{
			FreeBookmarks();
			TestSetEditor(nullptr, FALSE);
			FreeLines();
			if (m_edit) DestroyWindow(m_edit);
			if (m_richEdit) FreeLibrary(m_richEdit);
		}

		TEST_METHOD(TheSameTextKeepsTheBookmarks)
		{
			Mark(2);
			Mark(5);
			SetText(L"one/two/three/four/five/six");
			Assert::AreEqual(L"2,5", Marked().c_str());
		}

		TEST_METHOD(ALineTheNewTextHasNotLosesItsBookmark)
		{
			Mark(2);
			Mark(5);
			SetText(L"one/two/three");
			Assert::AreEqual(L"2", Marked().c_str());
		}

		// As SetTabStops does, for a change of font (Ctrl+R), of the settings' font, tab stops, or
		// colours, or Show Hyperlinks: the text is emptied, then put back. The empty text has no
		// second line, and its bookmarks went with it.
		TEST_METHOD(TheTextEmptiedAndPutBackKeepsTheBookmarks)
		{
			Mark(2);
			Mark(5);
			TestedBookmarksBeforeSetText();
			SetText(L"");
			SetText(L"");
			SetText(L"one/two/three/four/five/six");
			TestedBookmarksAfterSetText();
			Assert::AreEqual(L"2,5", Marked().c_str());
		}

		// Recent Files opens a long file, its text just put in the editor, which has laid out only its
		// first rows. With word wrap off, line 334 was not found, and its bookmark was left out, though
		// the caret went back to where it was.
		TEST_METHOD(ABookmarkFarDownALongFileComesBackWhenItIsOpened)
		{
			const wchar_t* const file = L"C:\\Home\\Notes\\long.txt";
			wchar_t dir[MAX_PATH], ini[MAX_PATH];
			Assert::IsTrue(GetTempPathW(ARRAYSIZE(dir), dir) != 0);
			Assert::IsTrue(GetTempFileNameW(dir, L"mpx", 0, ini) != 0);
			TestUseIniFile(ini);
			TestOptions()->nMaxMRU = 4;
			Assert::IsTrue(WritePrivateProfileStringW(L"Options", L"mru_1", file, ini) != FALSE);
			LONG line = 333;
			FilePosition position = { 365, 0, 323 };
			SaveBookmarkLines(file, &line, 1, &position);

			std::wstring text;
			for (int i = 1; i <= 1195; i++)
				text += L"Line " + std::to_wstring(i) + L"\tof text, with a tab, about fifty characters long/";
			SendMessageW(m_edit, EM_SETTARGETDEVICE, 0, 1);	// no word wrap
			TestSetDocumentFile(file);
			SetText(text);
			RestoreBookmarks();
			std::wstring marked = Marked();

			TestUseIniFile(nullptr);
			DeleteFileW(ini);
			Assert::AreEqual(L"334", marked.c_str());
		}

		TEST_METHOD(AfterTheTextIsPutBackAReplacementCountsByItself)
		{
			Mark(2);
			Mark(5);
			TestedBookmarksBeforeSetText();
			SetText(L"");
			SetText(L"one/two/three/four/five/six");
			TestedBookmarksAfterSetText();
			SetText(L"one/two/three");
			Assert::AreEqual(L"2", Marked().c_str());
		}
	};

	WNDPROC BookmarksTests::s_editProc = nullptr;
}
