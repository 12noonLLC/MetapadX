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

// Tests for menus.c: the Favorites menu, filled from the names in the favorites file.

#include "metapad_api.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace metapad_tests;

namespace metapad_tests
{
	TEST_CLASS(FavoritesMenuTests)
	{
		std::wstring m_file;
		HWND m_window = nullptr;
		HMENU m_favorites = nullptr;

		/** Adds a favorite to the favorites file, as Favorites > Add to Favorites does. */
		void Store(const std::wstring& name, const wchar_t* path)
		{
			Assert::IsTrue(WritePrivateProfileStringW(L"Favourites", name.c_str(), path, m_file.c_str()) != FALSE);
		}

		/** The text of the Favorites menu's item at a position. */
		std::wstring ItemText(int pos)
		{
			int len = GetMenuStringW(m_favorites, pos, nullptr, 0, MF_BYPOSITION);
			std::vector<wchar_t> text(len + 1);
			GetMenuStringW(m_favorites, pos, text.data(), len + 1, MF_BYPOSITION);
			return text.data();
		}

	public:
		TEST_METHOD_INITIALIZE(MakeTheMainWindow)
		{
			wchar_t dir[MAX_PATH], file[MAX_PATH];
			TestResetGlobals();
			TestOptions()->bRecentOnOwn = FALSE;	// so the Favorites menu is the third
			Assert::IsTrue(GetTempPathW(ARRAYSIZE(dir), dir) != 0);
			Assert::IsTrue(GetTempFileNameW(dir, L"mpx", 0, file) != 0);
			m_file = file;
			TestUseFavoritesFile(file);

			// A menu bar like Metapad X's: File, Edit, and Favorites, which has four items of its own.
			HMENU bar = CreateMenu();
			AppendMenuW(bar, MF_POPUP, (UINT_PTR)CreatePopupMenu(), L"File");
			AppendMenuW(bar, MF_POPUP, (UINT_PTR)CreatePopupMenu(), L"Edit");
			m_favorites = CreatePopupMenu();
			AppendMenuW(m_favorites, MF_STRING, 1, L"Add to Favorites");
			AppendMenuW(m_favorites, MF_STRING, 2, L"Edit Favorites");
			AppendMenuW(m_favorites, MF_STRING, 3, L"Reload Favorites");
			AppendMenuW(m_favorites, MF_SEPARATOR, 0, nullptr);
			AppendMenuW(bar, MF_POPUP, (UINT_PTR)m_favorites, L"Favorites");
			m_window = CreateWindowExW(0, L"STATIC", L"", WS_OVERLAPPEDWINDOW, 0, 0, 200, 200, nullptr, bar, nullptr, nullptr);
			Assert::IsTrue(m_window != nullptr);
			TestSetMainWindow(m_window);
		}

		TEST_METHOD_CLEANUP(DestroyTheMainWindow)
		{
			TestSetMainWindow(nullptr);
			TestUseFavoritesFile(nullptr);
			DestroyWindow(m_window);	// and its menus
			DeleteFileW(m_file.c_str());
		}

		TEST_METHOD(FavoritesAndSeparatorsFollowTheMenusOwnItems)
		{
			Store(L"Notes", L"C:\\Notes.txt");
			Store(L"-", L"");
			Store(L"Plan", L"C:\\Plan.txt");
			PopulateFavourites();
			Assert::AreEqual(7, GetMenuItemCount(m_favorites));
			Assert::AreEqual(L"&1 Notes", ItemText(4).c_str());
			Assert::IsTrue((GetMenuState(m_favorites, 5, MF_BYPOSITION) & MF_SEPARATOR) != 0);
			Assert::AreEqual(L"&2 Plan", ItemText(6).c_str());
			Assert::IsTrue(GetMenuItemID(m_favorites, 4) == (UINT)(ID_FAV_RANGE_BASE + 1));
			Assert::IsTrue(GetMenuItemID(m_favorites, 6) == (UINT)(ID_FAV_RANGE_BASE + 3));
		}

		TEST_METHOD(ReloadingReplacesTheFavorites)
		{
			Store(L"Notes", L"C:\\Notes.txt");
			PopulateFavourites();
			Store(L"Plan", L"C:\\Plan.txt");
			PopulateFavourites();
			Assert::AreEqual(6, GetMenuItemCount(m_favorites));
			Assert::AreEqual(L"&2 Plan", ItemText(5).c_str());
		}

		// metapad copied each name into a buffer of 4,096 characters without checking its length.
		TEST_METHOD(ALongNameIsListedWhole)
		{
			std::wstring name(5000, L'a');
			Store(name, L"C:\\Notes.txt");
			Store(L"Plan", L"C:\\Plan.txt");
			PopulateFavourites();
			Assert::AreEqual(6, GetMenuItemCount(m_favorites));
			Assert::IsTrue(ItemText(4) == L"&1 " + name);
			Assert::AreEqual(L"&2 Plan", ItemText(5).c_str());
		}

		// The favorites have 99 command IDs. Past them are the IDs of Options > Transparent and the macros.
		TEST_METHOD(TheMenuStopsAt99Entries)
		{
			wchar_t name[8];
			for (int i = 1; i <= 105; i++) {
				StringCchPrintfW(name, ARRAYSIZE(name), L"F%03d", i);
				Store(name, L"C:\\Notes.txt");
			}
			PopulateFavourites();
			Assert::AreEqual(4 + 99, GetMenuItemCount(m_favorites));
			Assert::AreEqual(L"99 F099", ItemText(102).c_str());
			Assert::IsTrue(GetMenuItemID(m_favorites, 102) == (UINT)ID_FAV_RANGE_MAX);
		}

		// A name longer than Metapad X's scratch buffer (32,767 characters) is cut off in the menu.
		TEST_METHOD(ANameTooLongForTheMenuIsCutOff)
		{
			std::wstring name(40000, L'a');
			Store(name, L"C:\\Notes.txt");
			Store(L"Plan", L"C:\\Plan.txt");
			PopulateFavourites();
			Assert::AreEqual(6, GetMenuItemCount(m_favorites));
			std::wstring text = ItemText(4);
			Assert::IsTrue(text.size() > 4000 && text.size() < name.size());
			Assert::IsTrue(text == L"&1 " + name.substr(0, text.size() - 3));
			Assert::AreEqual(L"&2 Plan", ItemText(5).c_str());
		}
	};
}
