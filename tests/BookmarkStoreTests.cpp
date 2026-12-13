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

// Tests for bookmark_store.c: the bookmarks and the position kept for the recent files and the favorites, with the
// settings in an INI file, as the portable edition keeps them.

#include "metapad_api.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace metapad_tests;

namespace metapad_tests
{
	TEST_CLASS(BookmarkStoreTests)
	{
		std::wstring m_ini, m_fav;
		FilePosition m_position = {};	// the position of the file last Loaded

		/** Puts a file in the recent files list, at a position from 1. */
		void Recent(int i, const wchar_t* path)
		{
			wchar_t key[16];
			StringCchPrintfW(key, ARRAYSIZE(key), L"mru_%d", i);
			Assert::IsTrue(WritePrivateProfileStringW(L"Options", key, path, m_ini.c_str()) != FALSE);
		}

		/** Adds a favorite, as Favorites > Add to Favorites does. */
		void Favorite(const wchar_t* name, const wchar_t* path)
		{
			Assert::IsTrue(WritePrivateProfileStringW(L"Favourites", name, path, m_fav.c_str()) != FALSE);
		}

		/** The entries kept, in order, separated by newlines. */
		std::wstring Entries()
		{
			std::wstring all;
			wchar_t key[16], value[1024];
			for (int i = 1; i < 100; i++) {
				StringCchPrintfW(key, ARRAYSIZE(key), L"%d", i);
				if (!GetPrivateProfileStringW(L"Bookmarks", key, L"", value, ARRAYSIZE(value), m_ini.c_str()))
					continue;
				if (!all.empty()) all += L'\n';
				all += value;
			}
			return all;
		}

		/** The lines kept for a file, counted from 0, as "0,4,9". */
		std::wstring Loaded(const wchar_t* path)
		{
			int n = -1;
			LONG* lines = LoadSavedBookmarks(path, &n, &m_position);
			std::wstring s;
			for (int i = 0; i < n; i++) {
				if (i) s += L',';
				s += std::to_wstring(lines[i]);
			}
			Assert::IsTrue((n == 0) == (lines == nullptr));
			TestHeapFree(lines);
			return s;
		}

		void Save(const wchar_t* path, std::vector<LONG> lines)
		{
			SaveBookmarkLines(path, lines.data(), (int)lines.size(), nullptr);
		}

		/** Saves a file's lines, with the caret at a line and column, and the first line in view. */
		void SaveAt(const wchar_t* path, std::vector<LONG> lines, LONG line, LONG column, LONG top)
		{
			FilePosition position = { line, column, top };
			SaveBookmarkLines(path, lines.data(), (int)lines.size(), &position);
		}

		/** The position kept for a file, as "line,column,top", counted from 0. */
		std::wstring Position(const wchar_t* path)
		{
			Loaded(path);
			return std::to_wstring(m_position.line) + L"," + std::to_wstring(m_position.column) + L"," + std::to_wstring(m_position.top);
		}

		static std::wstring TempFile()
		{
			wchar_t dir[MAX_PATH], file[MAX_PATH];
			Assert::IsTrue(GetTempPathW(ARRAYSIZE(dir), dir) != 0);
			Assert::IsTrue(GetTempFileNameW(dir, L"mpx", 0, file) != 0);
			return file;
		}

	public:
		TEST_METHOD_INITIALIZE(UseTemporaryFiles)
		{
			TestResetGlobals();
			m_ini = TempFile();
			m_fav = TempFile();
			TestUseIniFile(m_ini.c_str());
			TestUseFavoritesFile(m_fav.c_str());
			TestOptions()->nMaxMRU = 4;
		}

		TEST_METHOD_CLEANUP(DeleteTemporaryFiles)
		{
			TestUseIniFile(nullptr);
			TestUseFavoritesFile(nullptr);
			DeleteFileW(m_ini.c_str());
			DeleteFileW(m_fav.c_str());
		}

		TEST_METHOD(ARecentFileKeepsItsLines)
		{
			Recent(1, L"C:\\Notes\\todo.txt");
			Save(L"C:\\Notes\\todo.txt", { 0, 4, 9 });
			Assert::AreEqual(L"C:\\Notes\\todo.txt|1,5,10", Entries().c_str());
			Assert::AreEqual(L"0,4,9", Loaded(L"C:\\Notes\\todo.txt").c_str());
		}

		TEST_METHOD(AFavoriteKeepsItsLines)
		{
			Favorite(L"Plan", L"C:\\Plan.txt");
			Save(L"C:\\Plan.txt", { 2 });
			Assert::AreEqual(L"2", Loaded(L"C:\\Plan.txt").c_str());
		}

		TEST_METHOD(AFavoriteWithALongPathPrefixIsTheSameFile)
		{
			Favorite(L"Plan", L"\\\\?\\C:\\Plan.txt");
			Save(L"C:\\Plan.txt", { 2 });
			Assert::AreEqual(L"2", Loaded(L"C:\\Plan.txt").c_str());
		}

		TEST_METHOD(AnotherFileKeepsNothing)
		{
			Recent(1, L"C:\\a.txt");
			Save(L"C:\\b.txt", { 1 });
			Assert::AreEqual(L"", Entries().c_str());
			Assert::AreEqual(L"", Loaded(L"C:\\b.txt").c_str());
		}

		TEST_METHOD(AFileBeyondTheRecentFilesShownKeepsNothing)
		{
			Recent(5, L"C:\\a.txt");	// the list shows 4
			Save(L"C:\\a.txt", { 1 });
			Assert::AreEqual(L"", Entries().c_str());
		}

		TEST_METHOD(NoLinesForgetsTheFile)
		{
			Recent(1, L"C:\\a.txt");
			Recent(2, L"C:\\b.txt");
			Save(L"C:\\a.txt", { 1 });
			Save(L"C:\\b.txt", { 2 });
			Save(L"C:\\a.txt", {});
			Assert::AreEqual(L"C:\\b.txt|3", Entries().c_str());
		}

		TEST_METHOD(SavingAgainReplacesTheLines)
		{
			Recent(1, L"C:\\a.txt");
			Save(L"C:\\a.txt", { 1, 2 });
			Save(L"C:\\A.TXT", { 7 });	// file names are compared without regard to case
			Assert::AreEqual(L"7", Loaded(L"c:\\a.txt").c_str());
			Assert::AreEqual(L"C:\\A.TXT|8", Entries().c_str());
		}

		TEST_METHOD(AFileNoLongerRecentIsForgotten)
		{
			Recent(1, L"C:\\a.txt");
			Recent(2, L"C:\\b.txt");
			Save(L"C:\\a.txt", { 1 });
			Save(L"C:\\b.txt", { 2 });
			Recent(1, L"C:\\c.txt");	// a.txt left the list
			SaveBookmarkLines(nullptr, nullptr, 0, nullptr);
			Assert::AreEqual(L"C:\\b.txt|3", Entries().c_str());
		}

		TEST_METHOD(ClearingTheRecentFilesKeepsTheFavorites)
		{
			Recent(1, L"C:\\a.txt");
			Recent(2, L"C:\\b.txt");
			Favorite(L"B", L"C:\\b.txt");
			Save(L"C:\\a.txt", { 1 });
			Save(L"C:\\b.txt", { 2 });
			Recent(1, L"");
			Recent(2, L"");
			SaveBookmarkLines(nullptr, nullptr, 0, nullptr);
			Assert::AreEqual(L"C:\\b.txt|3", Entries().c_str());
		}

		TEST_METHOD(ARecentFileKeepsItsPosition)
		{
			Recent(1, L"C:\\a.txt");
			SaveAt(L"C:\\a.txt", { 2, 9 }, 11, 4, 7);
			Assert::AreEqual(L"C:\\a.txt|3,10|12,5,8", Entries().c_str());
			Assert::AreEqual(L"2,9", Loaded(L"C:\\a.txt").c_str());
			Assert::AreEqual(L"11,4,7", Position(L"C:\\a.txt").c_str());
		}

		TEST_METHOD(AFileWithoutBookmarksKeepsItsPosition)
		{
			Recent(1, L"C:\\a.txt");
			SaveAt(L"C:\\a.txt", {}, 0, 3, 0);
			Assert::AreEqual(L"C:\\a.txt||1,4,1", Entries().c_str());
			Assert::AreEqual(L"", Loaded(L"C:\\a.txt").c_str());
			Assert::AreEqual(L"0,3,0", Position(L"C:\\a.txt").c_str());
		}

		TEST_METHOD(AFileLeftAtItsStartHasNoPosition)
		{
			Recent(1, L"C:\\a.txt");
			SaveAt(L"C:\\a.txt", {}, 5, 0, 0);
			SaveAt(L"C:\\a.txt", {}, 0, 0, 0);
			Assert::AreEqual(L"", Entries().c_str());
			SaveAt(L"C:\\a.txt", { 1 }, 0, 0, 0);
			Assert::AreEqual(L"C:\\a.txt|2", Entries().c_str());
			Assert::AreEqual(L"0,0,0", Position(L"C:\\a.txt").c_str());
		}

		TEST_METHOD(AnotherFileKeepsNoPosition)
		{
			Recent(1, L"C:\\a.txt");
			SaveAt(L"C:\\b.txt", {}, 5, 0, 0);
			Assert::AreEqual(L"", Entries().c_str());
		}

		TEST_METHOD(APositionThatIsNotThreeNumbersIsTheStart)
		{
			for (const wchar_t* position : { L"C:\\a.txt|3|", L"C:\\a.txt|3|5,6", L"C:\\a.txt|3|5,x,6", L"C:\\a.txt|3|0,1,1" }) {
				Assert::IsTrue(WritePrivateProfileStringW(L"Bookmarks", L"1", position, m_ini.c_str()) != FALSE);
				Assert::AreEqual(L"0,0,0", Position(L"C:\\a.txt").c_str(), position);
				Assert::AreEqual(L"2", Loaded(L"C:\\a.txt").c_str(), position);
			}
		}

		TEST_METHOD(LinesThatAreNotNumbersAreLeftOut)
		{
			Assert::IsTrue(WritePrivateProfileStringW(L"Bookmarks", L"1", L"C:\\a.txt|3,x,0,,12y,7", m_ini.c_str()) != FALSE);
			Assert::AreEqual(L"2,6", Loaded(L"C:\\a.txt").c_str());
		}

		TEST_METHOD(AnEntryWithoutAFileNameIsDropped)
		{
			Recent(1, L"C:\\a.txt");
			Assert::IsTrue(WritePrivateProfileStringW(L"Bookmarks", L"1", L"|3", m_ini.c_str()) != FALSE);
			Assert::IsTrue(WritePrivateProfileStringW(L"Bookmarks", L"2", L"no bar", m_ini.c_str()) != FALSE);
			Save(L"C:\\a.txt", { 0 });
			Assert::AreEqual(L"C:\\a.txt|1", Entries().c_str());
		}

		TEST_METHOD(ManyLinesAreKept)
		{
			std::vector<LONG> lines;
			std::wstring expected;
			for (LONG i = 0; i < 5000; i++) {
				lines.push_back(i * 3);
				if (i) expected += L',';
				expected += std::to_wstring(i * 3);
			}
			Recent(1, L"C:\\a.txt");
			Save(L"C:\\a.txt", lines);
			Assert::IsTrue(Loaded(L"C:\\a.txt") == expected);
		}
	};
}
