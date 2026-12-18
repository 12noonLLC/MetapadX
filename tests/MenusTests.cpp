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

// Tests for menus.c and the menu bar (menu.rc2): the menus' order and names, where Recent Files goes,
// and the Favorites menu, filled from the names in the favorites file (metafav.ini). The tests' own
// resources (TestResources.rc) include the same menu bar that metapad.rc does.

#include "metapad_api.h"

#include <map>
#include <memory>

extern "C" IMAGE_DOS_HEADER __ImageBase;	// this module: the tests' DLL

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace metapad_tests;

namespace metapad_tests
{
	/** Metapad X's menu bar, with its names, in a window that the menu code takes for the main window. */
	class MainMenu
	{
		HWND m_window = nullptr;

	public:
		MainMenu()
		{
			TestUseResourcesOf((HINSTANCE)&__ImageBase);
			HMENU bar = LocalizeMenu(IDR_MENU);
			Assert::IsNotNull(bar, L"The tests' resources have no IDR_MENU");
			m_window = CreateWindowExW(0, L"STATIC", L"", WS_OVERLAPPEDWINDOW, 0, 0, 200, 200, nullptr, bar, nullptr, nullptr);
			Assert::IsNotNull(m_window);
			TestSetMainWindow(m_window);
		}
		~MainMenu()
		{
			TestSetMainWindow(nullptr);
			DestroyWindow(m_window);	// and its menus
		}
		MainMenu(const MainMenu&) = delete;
		MainMenu& operator=(const MainMenu&) = delete;

		HMENU Bar() const { return GetMenu(m_window); }
	};

	/** The text of a menu's item at a position. */
	static std::wstring TextAt(HMENU menu, int pos)
	{
		int len = GetMenuStringW(menu, pos, nullptr, 0, MF_BYPOSITION);
		std::vector<wchar_t> text(len + 1);
		GetMenuStringW(menu, pos, text.data(), len + 1, MF_BYPOSITION);
		return text.data();
	}

	static bool IsSeparator(HMENU menu, int pos)
	{
		MENUITEMINFOW mio = { sizeof(mio), MIIM_FTYPE };
		GetMenuItemInfoW(menu, pos, TRUE, &mio);
		return (mio.fType & MFT_SEPARATOR) != 0;
	}

	/** A menu's items in order, such as "&New, &Open... | E&xit", without their shortcuts. */
	static std::wstring Items(HMENU menu)
	{
		std::wstring items;
		for (int i = 0; i < GetMenuItemCount(menu); i++) {
			if (IsSeparator(menu, i)) {
				items += L" |";
				continue;
			}
			std::wstring text = TextAt(menu, i);
			items += (items.empty() ? L"" : items.back() == L'|' ? L" " : L", ") + text.substr(0, text.find(L'\t'));
		}
		return items;
	}

	TEST_CLASS(FavoritesMenuTests)
	{
		std::wstring m_file;
		std::unique_ptr<MainMenu> m_menu;
		HMENU m_favorites = nullptr;

		/** Adds a favorite to the favorites file, as Favorites > Add to Favorites does. */
		void Store(const std::wstring& name, const wchar_t* path)
		{
			Assert::IsTrue(WritePrivateProfileStringW(L"Favourites", name.c_str(), path, m_file.c_str()) != FALSE);
		}

		/** The text of the Favorites menu's item at a position. */
		std::wstring ItemText(int pos)
		{
			return TextAt(m_favorites, pos);
		}

	public:
		TEST_METHOD_INITIALIZE(MakeTheMainWindow)
		{
			wchar_t dir[MAX_PATH], file[MAX_PATH];
			TestResetGlobals();
			Assert::IsTrue(GetTempPathW(ARRAYSIZE(dir), dir) != 0);
			Assert::IsTrue(GetTempFileNameW(dir, L"mpx", 0, file) != 0);
			m_file = file;
			TestUseFavoritesFile(file);
			m_menu = std::make_unique<MainMenu>();
			m_favorites = FindSubMenu(m_menu->Bar(), IDM_FAVORITES);
			Assert::AreEqual(4, GetMenuItemCount(m_favorites), L"Add, Edit, Reload, and a separator");
		}

		TEST_METHOD_CLEANUP(DestroyTheMainWindow)
		{
			m_menu.reset();
			TestUseFavoritesFile(nullptr);
			DeleteFileW(m_file.c_str());
			TestResetGlobals();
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

	TEST_CLASS(MenuBarTests)
	{
		std::unique_ptr<MainMenu> m_menu;

		/** Checks a menu and its submenus. @param where The menu's name, for the messages. */
		void CheckMenu(HMENU menu, const std::wstring& where)
		{
			int items = 0, group = 0;
			std::map<wchar_t, std::wstring> keys;

			for (int i = 0; i < GetMenuItemCount(menu); i++) {
				if (IsSeparator(menu, i)) {
					// Windows takes an item without a name for a separator.
					Assert::AreEqual(0u, GetMenuItemID(menu, i), (where + L" has an item without a name").c_str());
					group = 0;
					continue;
				}
				std::wstring text = TextAt(menu, i), name = where + L" > " + text;
				Assert::IsFalse(text.empty(), (name + L" has no name").c_str());

				size_t amp = text.find(L'&');
				if (amp != std::wstring::npos) {
					auto [key, added] = keys.emplace(towupper(text[amp + 1]), text);
					Assert::IsTrue(added, (name + L" has the access key of " + key->second).c_str());
				}
				// https://learn.microsoft.com/windows/win32/uxguide/cmd-menus: at most 25 items, not
				// counting submenus, in groups of seven or fewer.
				HMENU sub = GetSubMenu(menu, i);
				if (!sub)
					Assert::IsTrue(++items <= 25, (where + L" has more than 25 items").c_str());
				Assert::IsTrue(++group <= 7, (name + L" is the eighth in its group").c_str());
				if (sub && sub != FindSubMenu(m_menu->Bar(), IDM_FILE_RECENT))	// PopulateMRUList fills it
					CheckMenu(sub, name);
			}
		}

	public:
		TEST_METHOD_INITIALIZE(MakeTheMainWindow)
		{
			TestResetGlobals();
			m_menu = std::make_unique<MainMenu>();
		}

		TEST_METHOD_CLEANUP(DestroyTheMainWindow)
		{
			TestOptions()->bRecentOnOwn = FALSE;
			TestOptions()->bReadOnlyMenu = FALSE;
			m_menu.reset();
			TestResetGlobals();
		}

		TEST_METHOD(TheMenuBarHasTheStandardMenus)
		{
			Assert::AreEqual(L"&File, &Edit, &View, T&ools, &Help", Items(m_menu->Bar()).c_str());
		}

		TEST_METHOD(RecentFilesAndFavoritesFollowOpen)
		{
			Assert::AreEqual(
				L"&New, New &Window, &Open..., Recent &Files, Fa&vorites | "
				L"&Save, Save &As..., F&ile Format, R&ead-Only, &Refresh/Revert, Tail (Follow File En&d) | "
				L"Open File &Location, &Copy Path | "
				L"Page Se&tup..., &Print... | E&xit",
				Items(FindSubMenu(m_menu->Bar(), IDM_FILE)).c_str());
		}

		TEST_METHOD(EveryMenuFollowsTheGuidelines)
		{
			CheckMenu(m_menu->Bar(), L"Menu bar");
		}

		// A shortcut takes Alt and a letter before the menu bar can open the menu with that access key.
		TEST_METHOD(NoShortcutTakesAMenusAccessKey)
		{
			HACCEL accel = LoadAcceleratorsW((HINSTANCE)&__ImageBase, MAKEINTRESOURCEW(IDR_ACCELERATOR));
			std::vector<ACCEL> table(CopyAcceleratorTableW(accel, nullptr, 0));
			CopyAcceleratorTableW(accel, table.data(), (int)table.size());
			DestroyAcceleratorTable(accel);
			TestOptions()->bRecentOnOwn = TRUE;
			FixMRUMenus();
			for (int i = 0; i < GetMenuItemCount(m_menu->Bar()); i++) {
				std::wstring name = TextAt(m_menu->Bar(), i);
				WORD key = towupper(name[name.find(L'&') + 1]);
				for (const ACCEL& a : table)
					Assert::IsFalse(a.key == key && (a.fVirt & (FCONTROL | FSHIFT | FALT)) == FALT, name.c_str());
			}
		}

		TEST_METHOD(RecentFilesMovesToTheMenuBarAndBack)
		{
			HMENU bar = m_menu->Bar(), recent = FindSubMenu(bar, IDM_FILE_RECENT);
			std::wstring file = Items(FindSubMenu(bar, IDM_FILE));

			TestOptions()->bRecentOnOwn = TRUE;
			FixMRUMenus();
			Assert::AreEqual(L"&File, &Recent, &Edit, &View, T&ools, &Help", Items(bar).c_str());
			Assert::IsTrue(GetSubMenu(bar, 1) == recent, L"The submenu itself moves, with its files");
			Assert::IsTrue(FindSubMenu(bar, IDM_FILE_RECENT) == recent);

			TestOptions()->bRecentOnOwn = FALSE;
			FixMRUMenus();
			Assert::AreEqual(L"&File, &Edit, &View, T&ools, &Help", Items(bar).c_str());
			Assert::AreEqual(file.c_str(), Items(FindSubMenu(bar, IDM_FILE)).c_str());
			Assert::IsTrue(FindSubMenu(bar, IDM_FILE_RECENT) == recent);
		}

		TEST_METHOD(ReadOnlyFollowsItsSetting)
		{
			HMENU menu = FindSubMenu(m_menu->Bar(), IDM_FILE);
			std::wstring with = Items(menu);
			TestOptions()->bReadOnlyMenu = FALSE;
			FixReadOnlyMenu();
			Assert::IsTrue(Items(menu).find(L"R&ead-Only") == std::wstring::npos);
			TestOptions()->bReadOnlyMenu = TRUE;
			FixReadOnlyMenu();
			Assert::AreEqual(with.c_str(), Items(menu).c_str());
		}

		// CreateMainMenu and PopulateMRUList use a submenu's ID as they do a command's.
		TEST_METHOD(ASubmenuIsFoundByItsId)
		{
			HMENU bar = m_menu->Bar();
			EnableMenuItem(bar, IDM_FILE_RECENT, MF_BYCOMMAND | MF_GRAYED);
			Assert::IsTrue((GetMenuState(FindSubMenu(bar, IDM_FILE), 3, MF_BYPOSITION) & MF_GRAYED) != 0);
			Assert::IsTrue(DeleteMenu(bar, IDM_FAVORITES, MF_BYCOMMAND) != FALSE);
			Assert::IsNull(FindSubMenu(bar, IDM_FAVORITES));
			Assert::AreEqual(5, GetMenuItemCount(bar));
		}
	};
}
