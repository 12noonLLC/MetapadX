/****************************************************************************/
/*                                                                          */
/*   metapad 3.6+                                                           */
/*                                                                          */
/*   Copyright (C) 2026 12noon LLC                                          */
/*   Copyright (C) 2021 SoBiT Corp                                          */
/*   Copyright (C) 2013 Mario Rugiero                                       */
/*   Copyright (C) 1999-2011 Alexander Davidson                             */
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

/**
 * @file menus.c
 * @brief The main menu, the recent files list and the favorites.
 */

#include "pch.h"


BOOL GetCheckedState(HMENU hmenu, UINT nID, BOOL bToggle){
	MENUITEMINFO mio;
	mio.cbSize = sizeof(MENUITEMINFO);
	mio.fMask = MIIM_STATE;
	GetMenuItemInfo(hmenu, nID, FALSE, &mio);
	if (bToggle) {
		mio.fState = mio.fState == MFS_CHECKED ? MFS_UNCHECKED : MFS_CHECKED;
		SetMenuItemInfo(hmenu, nID, FALSE, &mio);
		mio.fState = mio.fState == MFS_CHECKED ? MFS_UNCHECKED : MFS_CHECKED;
	}
	return mio.fState == MFS_CHECKED ? TRUE : FALSE;
}

void SaveMRUInfo(LPCTSTR szFullPath)
{
	HKEY key = NULL;
	TCHAR szKey[16];
	LPTSTR szBuffer = NULL;
	LPTSTR szTopVal = NULL;
	UINT i = 1;

	if (options.nMaxMRU == 0)
		return;
	if (!g_bIniMode && RegCreateKeyEx(HKEY_CURRENT_USER, GetString(STR_REGKEY), 0, NULL, 0, KEY_ALL_ACCESS, NULL, &key, NULL) != ERROR_SUCCESS) {
		ReportLastError();
		return;
	}
	StringCchPrintf(szKey, ARRLEN(szKey), GetString(IDSS_MRU), nMRUTop);
	LoadOptionString(key, szKey, &szBuffer, MAXFN);

	if (lstrcmp(SCNUL(szFullPath), SCNUL(szBuffer)) != 0) {
		if (++nMRUTop > options.nMaxMRU) {
			nMRUTop = 1;
		}
		SaveOption(key, GetString(IDSS_MRUTOP), REG_DWORD, (LPBYTE)&nMRUTop, sizeof(int));
		StringCchPrintf(szKey, ARRLEN(szKey), GetString(IDSS_MRU), nMRUTop);
		LoadOptionString(key, szKey, &szTopVal, MAXFN);
		SaveOption(key, szKey, REG_SZ, (LPBYTE)szFullPath, MAXFN);
		for (i = 1; i <= options.nMaxMRU; ++i) {
			if (i == nMRUTop) continue;
			StringCchPrintf(szKey, ARRLEN(szKey), GetString(IDSS_MRU), i);
			LoadOptionString(key, szKey, &szBuffer, MAXFN);
			if (lstrcmpi(szBuffer, szFullPath) == 0) {
				SaveOption(key, szKey, REG_SZ, (LPBYTE)szTopVal, MAXFN);
				break;
			}
		}
	}

	if (key)
		RegCloseKey(key);
	PopulateMRUList();
	FREE(szBuffer);
	FREE(szTopVal);
}

void PopulateFavourites(void) {
	LPTSTR szBuffer = NULL, szName;
	TCHAR *szMenu = gTmpBuf+MAXFN;
	INT cnt, accel;
	MENUITEMINFO mio;
	HMENU hmenu = GetMenu(hwnd);
	HMENU hsub = GetSubMenu(hmenu, MPOS_FAVE);

	bHasFaves = FALSE;
	while (GetMenuItemCount(hsub) > 4)
		DeleteMenu(hsub, 4, MF_BYPOSITION);
	mio.cbSize = sizeof(MENUITEMINFO);
	mio.fMask = MIIM_TYPE | MIIM_ID;
	szBuffer = (LPTSTR)HeapAlloc(globalHeap, 0, 0xffff*sizeof(TCHAR));

	//The names in the favourites file, each ending in a null character, with another after the last.
	//Each is read where it is: a name can be longer than any buffer of ours.
	//The menu lists as many as the favourites' command IDs allow (99, separators included): past them
	//are the IDs of other commands.
	if (szBuffer && GetPrivateProfileString(GetString(STR_FAV_APPNAME), NULL, NULL, szBuffer, 0xffff, SCNUL(szFav))) {
		bHasFaves = TRUE;
		for (szName = szBuffer, cnt = accel = 1; *szName && ID_FAV_RANGE_BASE + cnt <= ID_FAV_RANGE_MAX; szName += lstrlen(szName) + 1) {
			if (lstrcmp(szName, _T("-")) == 0) {
				mio.fType = MFT_SEPARATOR;
				InsertMenuItem(hsub, cnt + 3, TRUE, &mio);
				++cnt;
			} else {
				mio.fType = MFT_STRING;
				StringCchPrintf(szMenu, GTMPBUF_LEN - MAXFN, (accel < 10 ? _T("&%d ") : _T("%d ")), accel);
				++accel;
				StringCchCat(szMenu, GTMPBUF_LEN - MAXFN, szName);	//cuts off a name too long for the menu
				mio.dwTypeData = szMenu;
				mio.wID = ID_FAV_RANGE_BASE + cnt;
				InsertMenuItem(hsub, cnt + 3, TRUE, &mio);
				++cnt;
			}
		}
	}
	FREE(szBuffer);
}

void PopulateMRUList(void)
{
	HKEY key = NULL;
	DWORD nPrevSave = 0;
	TCHAR* szBuffer = gTmpBuf;
	LPTSTR szBuff2 = NULL;
	HMENU hmenu = GetMenu(hwnd);
	HMENU hsub;
	TCHAR szKey[16];
	MENUITEMINFO mio;

	if (options.bRecentOnOwn)
		hsub = GetSubMenu(hmenu, 1);
	else
		hsub = GetSubMenu(GetSubMenu(hmenu, 0), MPOS_FILE_RECENT);

	if (options.nMaxMRU == 0) {
		if (options.bRecentOnOwn)
			EnableMenuItem(hmenu, 1, MF_BYPOSITION | MF_GRAYED);
		else
			EnableMenuItem(GetSubMenu(hmenu, 0), MPOS_FILE_RECENT, MF_BYPOSITION | MF_GRAYED);
		return;
	}
	else {
		if (options.bRecentOnOwn)
			EnableMenuItem(hmenu, 1, MF_BYPOSITION | MF_ENABLED);
		else
			EnableMenuItem(GetSubMenu(hmenu, 0), MPOS_FILE_RECENT, MF_BYPOSITION | MF_ENABLED);
	}

	if (!g_bIniMode && RegCreateKeyEx(HKEY_CURRENT_USER, GetString(STR_REGKEY), 0, NULL, 0, KEY_ALL_ACCESS, NULL, &key, &nPrevSave) != ERROR_SUCCESS)
		ReportLastError();

	if (g_bIniMode || nPrevSave == REG_OPENED_EXISTING_KEY) {
		UINT i, num = 1, cnt = 0;
		while (hsub && GetMenuItemCount(hsub))
			DeleteMenu(hsub, 0, MF_BYPOSITION);

		LoadOptionNumeric(key, GetString(IDSS_MRUTOP), (LPBYTE)&nMRUTop, sizeof(int));
		mio.cbSize = sizeof(MENUITEMINFO);
		mio.fMask = MIIM_TYPE | MIIM_ID;
		mio.fType = MFT_STRING;

		i = nMRUTop;
		while (cnt < options.nMaxMRU) {
			StringCchPrintf(szKey, ARRLEN(szKey), GetString(IDSS_MRU), i);
			StringCchPrintf(szBuffer, GTMPBUF_LEN, (num < 10 ? _T("&%d ") : _T("%d ")), num);
			LoadOptionString(key, szKey, &szBuff2, MAXFN);

			if (szBuff2 && lstrlen(szBuff2)) {
				StringCchCat(szBuffer, GTMPBUF_LEN, szBuff2);
				mio.dwTypeData = szBuffer;
				mio.wID = ID_MRU_BASE + i;
				InsertMenuItem(hsub, num, TRUE, &mio);
				num++;
			}
			if (i < 2)
				i = options.nMaxMRU;
			else
				i--;
			cnt++;
		}
	}
	if (key != NULL) {
		RegCloseKey(key);
	}
	FREE(szBuff2);
}

void FixReadOnlyMenu(void)
{
	HMENU hmenu = GetMenu(hwnd);
	if (options.bReadOnlyMenu) {
		MENUITEMINFO mio;
		mio.cbSize = sizeof(MENUITEMINFO);
		mio.fMask = MIIM_TYPE | MIIM_ID | MIIM_STATE;
		mio.fType = MFT_STRING;
		mio.dwTypeData = (LPTSTR)GetString(ID_READONLY);
		mio.wID = ID_READONLY;
		if (bReadOnly)
			mio.fState = MFS_CHECKED;
		else
			mio.fState = 0;

		InsertMenuItem(GetSubMenu(hmenu, 0), MPOS_FILE_READONLY, TRUE, &mio);
	}
	else
		DeleteMenu(GetSubMenu(hmenu, 0), MPOS_FILE_READONLY, MF_BYPOSITION);
}

void FixMRUMenus(void)
{
	HMENU hmenu = GetMenu(hwnd);
	MENUITEMINFO mio;

	mio.cbSize = sizeof(MENUITEMINFO);
	mio.fMask = MIIM_TYPE | MIIM_SUBMENU;
	mio.fType = MFT_STRING;
	mio.hSubMenu = CreateMenu();

	if (options.bRecentOnOwn) {
		mio.dwTypeData = (LPTSTR)GetString(IDS_RECENT_MENU);
		InsertMenuItem(hmenu, 1, TRUE, &mio);
		if (hrecentmenu)
			DestroyMenu(hrecentmenu);
		hrecentmenu = mio.hSubMenu;

		DeleteMenu(GetSubMenu(hmenu, 0), MPOS_FILE_RECENT, MF_BYPOSITION);
		DeleteMenu(GetSubMenu(hmenu, 0), MPOS_FILE_RECENT, MF_BYPOSITION);
	}
	else {
		mio.dwTypeData = (LPTSTR)GetString(IDM_MENU_BASE+13);
		InsertMenuItem(GetSubMenu(hmenu, 0), MPOS_FILE_RECENT, TRUE, &mio);
		if (hrecentmenu)
			DestroyMenu(hrecentmenu);
		hrecentmenu = mio.hSubMenu;
		mio.hSubMenu = 0;
		mio.fType = MFT_SEPARATOR;
		mio.fMask = MIIM_TYPE;
		InsertMenuItem(GetSubMenu(hmenu, 0), MPOS_FILE_RECENT + 1, TRUE, &mio);
		DeleteMenu(hmenu, 1, MF_BYPOSITION);
	}
	DrawMenuBar(hwnd);
}

/**
 * Moves the Favorites menu from after Edit, where the menu resource has it, to after File, next to
 * the other menus that open a file (Recent Files goes between them when it is a menu of its own).
 * The resource keeps the old order because LocalizeMenu names the menus by position, and language
 * plugins translate those names: IDM_MENU_BASE+20 is Edit's, +30 Favorites'.
 * @param hmenu The menu bar, as LocalizeMenu made it: File, Edit, Favorites, Options, Help.
 */
void MoveFavouritesMenu(HMENU hmenu) {
	TCHAR szName[128];
	MENUITEMINFO mio;

	mio.cbSize = sizeof(MENUITEMINFO);
	mio.fMask = MIIM_FTYPE | MIIM_STATE | MIIM_ID | MIIM_SUBMENU | MIIM_STRING | MIIM_DATA;
	mio.dwTypeData = szName;
	mio.cch = ARRLEN(szName);
	if (!GetMenuItemInfo(hmenu, 2, TRUE, &mio))
		return;
	RemoveMenu(hmenu, 2, MF_BYPOSITION);	//keeps the menu itself, which goes back in at 1
	InsertMenuItem(hmenu, 1, TRUE, &mio);
}

BOOL CreateMainMenu(HWND hwnd) {
	MENUITEMINFO mio;
	HMENU hmenu, hsub, hmold = GetMenu(hwnd);
	TCHAR* bufFn = gTmpBuf;
	if (!(hmenu = LocalizeMenu(IDR_MENU))){
		ReportLastError();
		return FALSE;
	}
	MoveFavouritesMenu(hmenu);	//Options and Help stay at 3 and 4, where the code below finds them
	SetMenu(hwnd, hmenu);
	mio.cbSize = sizeof(MENUITEMINFO);
	if (HaveLanguagePlugin()) {
		hsub = GetSubMenu(hmenu, 4);
		mio.fMask = MIIM_TYPE | MIIM_ID;
		mio.fType = MFT_STRING;
		mio.wID = ID_ABOUT_PLUGIN;
		mio.dwTypeData = (LPTSTR)GetString(IDS_MENU_LANGUAGE_PLUGIN);
		InsertMenuItem(hsub, 1, TRUE, &mio);
	}
	mio.fMask = MIIM_STATE;
	mio.fState = bWordWrap ? MFS_CHECKED : MFS_UNCHECKED;
	SetMenuItemInfo(hmenu, ID_EDIT_WORDWRAP, 0, &mio);
	mio.fState = bSmartSelect ? MFS_CHECKED : MFS_UNCHECKED;
	SetMenuItemInfo(hmenu, ID_SMARTSELECT, 0, &mio);
	mio.fState = bHyperlinks ? MFS_CHECKED : MFS_UNCHECKED;
	SetMenuItemInfo(hmenu, ID_SHOWHYPERLINKS, 0, &mio);
	if (SetLWA) {
		if (bTransparent) SendMessage(hwnd, WM_COMMAND, (WPARAM)ID_TRANSPARENT, 0);
	} else {
		hsub = GetSubMenu(GetMenu(hwnd), 3);
		DeleteMenu(hsub, 4, MF_BYPOSITION);
	}
	mio.fState = bShowStatus ? MFS_CHECKED : MFS_UNCHECKED;
	SetMenuItemInfo(hmenu, ID_SHOWSTATUS, 0, &mio);
	mio.fState = bLineNumbers ? MFS_CHECKED : MFS_UNCHECKED;
	SetMenuItemInfo(hmenu, ID_SHOWLINENUMBERS, 0, &mio);
	mio.fState = bShowToolbar ? MFS_CHECKED : MFS_UNCHECKED;
	SetMenuItemInfo(hmenu, ID_SHOWTOOLBAR, 0, &mio);
	mio.fState = bPrimaryFont ? MFS_CHECKED : MFS_UNCHECKED;
	SetMenuItemInfo(hmenu, ID_FONT_PRIMARY, 0, &mio);
	if (bAlwaysOnTop) SendMessage(hwnd, WM_COMMAND, (WPARAM)ID_ALWAYSONTOP, 0);
	if (options.bRecentOnOwn)
		FixMRUMenus();
	if (!options.bReadOnlyMenu)
		FixReadOnlyMenu();
	PopulateMRUList();
	if (!options.bFaves) {
		DeleteMenu(hmenu, MPOS_FAVE, MF_BYPOSITION);
		SetWindowPos(hwnd, 0, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED);
	} else {
		WIN32_FIND_DATA FindFileData;
		HANDLE handle;
		size_t cchFav;	//szFav's room: the folder, a backslash and the favorites file name
		if (SCNUL(options.szFavDir)[0] == _T('\0') || (handle = FindFirstFile(options.szFavDir, &FindFileData)) == INVALID_HANDLE_VALUE) {
			TCHAR* pch;
			DWORD len;
			if (g_bPackaged && (len = GetEnvironmentVariable(_T("APPDATA"), bufFn, MAXFN)) > 0 && len < MAXFN - 64) {
				//Store edition: the program folder is read-only, so keep favourites in %APPDATA%
				StringCchCat(bufFn, MAXFN, _T("\\") APPDATA_FOLDER_NAME);
				CreateDirectory(bufFn, NULL);
				SSTRCPYA(szFav, bufFn, lstrlen(GetString(STR_FAV_FILE))+4);
				cchFav = lstrlen(bufFn) + lstrlen(GetString(STR_FAV_FILE)) + 4;
				StringCchCat(szFav, cchFav, _T("\\"));
			} else {
				GetModuleFileName(hinstThis, bufFn, MAXFN);
				SSTRCPYA(szFav, bufFn, lstrlen(GetString(STR_FAV_FILE))+4);
				cchFav = lstrlen(bufFn) + lstrlen(GetString(STR_FAV_FILE)) + 4;
				pch = lstrrchr(szFav, _T('\\'));
				++pch;
				*pch = _T('\0');
			}
		} else {
			FindClose(handle);
			SSTRCPYA(szFav, options.szFavDir, lstrlen(GetString(STR_FAV_FILE))+4);
			cchFav = lstrlen(options.szFavDir) + lstrlen(GetString(STR_FAV_FILE)) + 4;
			StringCchCat(szFav, cchFav, _T("\\"));
		}
		StringCchCat(szFav, cchFav, GetString(STR_FAV_FILE));
		PopulateFavourites();
	}
	if (hmold) DestroyMenu(hmold);
	SetFileFormat(-1, 0);
	return TRUE;
}
