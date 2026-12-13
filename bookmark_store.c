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

/**
 * @file bookmark_store.c
 * @brief The bookmarks of the recent files and the favorites, and the position in each, kept for the next time it is opened.
 *
 * Each file has an entry: its name as the recent files list has it, a '|' (which no file name
 * has), and its bookmarked lines, counted from 1, in order and separated by commas:
 * "C:\Notes\todo.txt|3,10,25". Another '|' and the position follow, unless it is the start of the
 * file: the caret's line and column, and the first line in view, "C:\Notes\todo.txt|3,10,25|12,5,1".
 * A file without bookmarks has only the position: "C:\Notes\todo.txt||12,5,1". The entries are the values "1", "2"... of the key Bookmarks under
 * metapad's own key in the registry, or, in the portable edition, of the section [Bookmarks] of
 * metapad's INI file. Their order means nothing.
 *
 * A file keeps its entry while it is in the recent files list or in the favorites: each time the
 * entries are written, those of other files are dropped.
 */

#include "pch.h"

/** A list of strings that grows. */
typedef struct {
	LPTSTR* items;
	int n, max;
} StringList;

static BOOL AddString(StringList* list, LPTSTR s)
{
	if (list->n == list->max) {
		int max = list->max ? list->max * 2 : 16;
		LPTSTR* more = (LPTSTR*)(list->items ? HeapReAlloc(globalHeap, 0, list->items, max * sizeof(LPTSTR)) : HeapAlloc(globalHeap, 0, max * sizeof(LPTSTR)));

		if (!more)
			return FALSE;
		list->items = more;
		list->max = max;
	}
	list->items[list->n++] = s;
	return TRUE;
}

/** Adds a copy of s to the list, unless it is empty. */
static BOOL AddCopy(StringList* list, LPCTSTR s)
{
	LPTSTR copy = NULL;

	if (!*s)
		return TRUE;
	SSTRCPY(copy, s);
	if (!copy)
		return FALSE;
	if (!AddString(list, copy)) {
		FREE(copy);
		return FALSE;
	}
	return TRUE;
}

static void FreeStrings(StringList* list)
{
	while (list->n) {
		list->n--;
		FREE(list->items[list->n]);	//FREE names its argument more than once
	}
	FREE(list->items);
	list->max = 0;
}

static BOOL HasString(const StringList* list, LPCTSTR s)
{
	int i;

	for (i = 0; i < list->n; i++)
		if (lstrcmpi(list->items[i], s) == 0)
			return TRUE;
	return FALSE;
}

/** The registry key the entries are in, under HKEY_CURRENT_USER. */
static void StoreKey(LPTSTR key, size_t cch)
{
	StringCchCopy(key, cch, GetString(STR_REGKEY));
	StringCchCat(key, cch, _T("\\"));
	StringCchCat(key, cch, GetString(IDSS_BOOKMARKS));
}

/**
 * A value of an INI file, however long, or NULL if the file hasn't it. Free with FREE.
 * (GetPrivateProfileSection would read the section at once, but no more than 32,767 characters of it.)
 */
static LPTSTR IniValue(LPCTSTR section, LPCTSTR key, LPCTSTR file)
{
	DWORD cch = MAXFN, got;
	LPTSTR value;

	for (;;) {
		if ((value = (LPTSTR)HeapAlloc(globalHeap, 0, cch * sizeof(TCHAR))) == NULL)
			return NULL;
		got = GetPrivateProfileString(section, key, _T(""), value, cch, file);
		if (got < cch - 2 || cch >= 0x1000000)	//cut off, it is cch - 1 long, or cch - 2 for the keys
			break;
		FREE(value);
		cch *= 4;
	}
	if (!*value)
		FREE(value);
	return value;
}

/**
 * Calls found with each value of an INI file's section, however many there are.
 * @return FALSE if there wasn't memory for them all.
 */
static BOOL ReadIniSection(LPCTSTR section, LPCTSTR file, BOOL (*found)(StringList*, LPCTSTR), StringList* list)
{
	LPTSTR keys = NULL, key, value;
	BOOL ok = TRUE;

	if (!file || !*file || (keys = IniValue(section, NULL, file)) == NULL)
		return TRUE;
	for (key = keys; *key && ok; key += lstrlen(key) + 1) {
		if ((value = IniValue(section, key, file)) != NULL) {
			ok = found(list, value);
			FREE(value);
		}
	}
	FREE(keys);
	return ok;
}

/** The entries as they are stored: "name|lines". */
static BOOL ReadStore(StringList* entries)
{
	TCHAR keyName[MAXSTRING];
	HKEY key;
	DWORD nValues = 0, cchNameMax = 0, cbDataMax = 0, cchName, cbData, type, i;
	LPTSTR name, data;
	BOOL ok = TRUE;

	if (g_bIniMode)
		return ReadIniSection(GetString(IDSS_BOOKMARKS), szMetapadIni, AddCopy, entries);
	StoreKey(keyName, ARRLEN(keyName));
	if (RegOpenKeyEx(HKEY_CURRENT_USER, keyName, 0, KEY_READ, &key) != ERROR_SUCCESS)
		return TRUE;
	if (RegQueryInfoKey(key, NULL, NULL, NULL, NULL, NULL, NULL, &nValues, &cchNameMax, &cbDataMax, NULL, NULL) == ERROR_SUCCESS && nValues) {
		name = (LPTSTR)HeapAlloc(globalHeap, 0, (cchNameMax + 1) * sizeof(TCHAR));
		data = (LPTSTR)HeapAlloc(globalHeap, 0, cbDataMax + sizeof(TCHAR));
		for (i = 0; i < nValues && name && data && ok; i++) {
			cchName = cchNameMax + 1;
			cbData = cbDataMax;
			if (RegEnumValue(key, i, name, &cchName, NULL, &type, (LPBYTE)data, &cbData) == ERROR_SUCCESS && type == REG_SZ) {
				data[cbData / sizeof(TCHAR)] = _T('\0');	//a value need not end in a null character
				ok = AddCopy(entries, data);
			}
		}
		if (!name || !data)
			ok = FALSE;
		FREE(name);
		FREE(data);
	}
	RegCloseKey(key);
	return ok;
}

/** Puts entries ("name|lines") in place of those stored. */
static void WriteStore(const StringList* entries)
{
	TCHAR keyName[MAXSTRING], valueName[12];
	HKEY key;
	int i;

	if (g_bIniMode) {
		WritePrivateProfileString(GetString(IDSS_BOOKMARKS), NULL, NULL, SCNUL(szMetapadIni));
		for (i = 0; i < entries->n; i++) {
			StringCchPrintf(valueName, ARRLEN(valueName), _T("%d"), i + 1);
			WritePrivateProfileString(GetString(IDSS_BOOKMARKS), valueName, entries->items[i], SCNUL(szMetapadIni));
		}
		return;
	}
	StoreKey(keyName, ARRLEN(keyName));
	RegDeleteKey(HKEY_CURRENT_USER, keyName);
	if (!entries->n || RegCreateKeyEx(HKEY_CURRENT_USER, keyName, 0, NULL, 0, KEY_SET_VALUE, NULL, &key, NULL) != ERROR_SUCCESS)
		return;
	for (i = 0; i < entries->n; i++) {
		StringCchPrintf(valueName, ARRLEN(valueName), _T("%d"), i + 1);
		RegSetValueEx(key, valueName, 0, REG_SZ, (const BYTE*)entries->items[i], (lstrlen(entries->items[i]) + 1) * sizeof(TCHAR));
	}
	RegCloseKey(key);
}

/** Where an entry's file name ends: at its '|', or NULL if it has none, or no name. */
static LPTSTR NameEnd(LPTSTR entry)
{
	LPTSTR bar = lstrchr(entry, _T('|'));

	return bar && bar > entry ? bar : NULL;
}

/** Whether entry ("name|lines") is the entry of the file name. */
static BOOL IsEntryOf(LPTSTR entry, LPCTSTR name)
{
	LPTSTR bar = NameEnd(entry);
	BOOL same;

	if (!bar)
		return FALSE;
	*bar = _T('\0');
	same = lstrcmpi(entry, name) == 0;
	*bar = _T('|');
	return same;
}

/** Adds a favorite's file name, as the recent files list would have it. */
static BOOL AddFavorite(StringList* list, LPCTSTR file)
{
	LPTSTR name = (LPTSTR)file;

	GetReadableFilename(file, &name);
	return AddCopy(list, name);
}

/** The names of the recent files and the favorites. */
static BOOL ReadKeptFiles(StringList* kept)
{
	HKEY key = NULL;
	TCHAR valueName[16];
	LPTSTR file = NULL;
	UINT i;
	BOOL ok = TRUE;

	if (!g_bIniMode && RegOpenKeyEx(HKEY_CURRENT_USER, GetString(STR_REGKEY), 0, KEY_QUERY_VALUE, &key) != ERROR_SUCCESS)
		return FALSE;	//the entries are under this key too: without it, there are none to keep
	for (i = 1; i <= options.nMaxMRU && ok; i++) {
		StringCchPrintf(valueName, ARRLEN(valueName), GetString(IDSS_MRU), i);
		LoadOptionString(key, valueName, &file, MAXFN);
		if (file)
			ok = AddCopy(kept, file);
	}
	FREE(file);
	if (key)
		RegCloseKey(key);
	return ok && ReadIniSection(GetString(STR_FAV_APPNAME), szFav, AddFavorite, kept);
}

/**
 * Reads numbers separated by commas, up to the end of the text or a '|'. What isn't a number from
 * 1 to 99,999,999, which is more than any text has lines, is left out.
 *
 * @param[out] numbers Receives the numbers, less 1.
 * @param[in] max The most numbers to read.
 * @return How many there are.
 */
static int ReadNumbers(LPCTSTR p, LONG* numbers, int max)
{
	LONG number;
	int n = 0;
	BOOL digits;

	while (n < max && *p && *p != _T('|')) {
		for (number = 0, digits = FALSE; *p >= _T('0') && *p <= _T('9'); p++, digits = TRUE)
			if (number < 100000000)
				number = number * 10 + (*p - _T('0'));
		if (digits && number >= 1 && number < 100000000 && (!*p || *p == _T(',') || *p == _T('|')))
			numbers[n++] = number - 1;
		while (*p && *p != _T(',') && *p != _T('|'))
			p++;
		if (*p == _T(','))
			p++;
	}
	return n;
}

/**
 * The bookmarked lines kept for a file, counted from 0, in order, and the position in it.
 *
 * @param[in] szName The file's name, as the recent files list has it.
 * @param[out] pnLines How many lines there are.
 * @param[out] position The position, or the start of the file if none is kept.
 * @return The lines, or NULL if there are none. Free with FREE.
 */
LONG* LoadSavedBookmarks(LPCTSTR szName, int* pnLines, FilePosition* position)
{
	StringList entries = {0};
	LPTSTR p, bar;
	LONG* lines = NULL;
	LONG at[3];
	int i, n = 0, max = 1;

	*pnLines = 0;
	ZeroMemory(position, sizeof(*position));
	if (!szName || !*szName)
		return NULL;
	ReadStore(&entries);
	for (i = 0; i < entries.n && !IsEntryOf(entries.items[i], szName); i++)
		;
	if (i < entries.n) {
		for (p = bar = NameEnd(entries.items[i]) + 1; *p; p++)
			if (*p == _T(','))
				max++;
		if ((lines = (LONG*)HeapAlloc(globalHeap, 0, max * sizeof(LONG))) != NULL && !(n = ReadNumbers(bar, lines, max)))
			FREE(lines);
		if ((p = lstrchr(bar, _T('|'))) != NULL && ReadNumbers(p + 1, at, ARRLEN(at)) == ARRLEN(at)) {
			position->line = at[0];
			position->column = at[1];
			position->top = at[2];
		}
	}
	FreeStrings(&entries);
	*pnLines = n;
	return lines;
}

/**
 * Keeps a file's bookmarked lines and the position in it, if the file is in the recent files list
 * or the favorites; and forgets those of the files no longer in either. A file without bookmarks,
 * left at its start, has nothing to keep.
 *
 * @param[in] szName The file's name, as the recent files list has it, or NULL only to forget.
 * @param[in] lines The lines, counted from 0, in order, each once.
 * @param[in] nLines How many lines there are.
 * @param[in] position The position, or NULL for the start of the file.
 */
void SaveBookmarkLines(LPCTSTR szName, const LONG* lines, int nLines, const FilePosition* position)
{
	StringList entries = {0}, kept = {0};
	LPTSTR entry, p;
	size_t cch;
	int i, j;
	BOOL changed = FALSE, moved = position && (position->line || position->column || position->top);

	if (!ReadStore(&entries) || !ReadKeptFiles(&kept)) {	//without them all, the entries would lose some
		FreeStrings(&entries);
		FreeStrings(&kept);
		return;
	}
	//Drops the file's own entry, which a new one replaces, and those of files no longer kept.
	for (i = j = 0; i < entries.n; i++) {
		entry = entries.items[i];
		if (!NameEnd(entry) || (szName && IsEntryOf(entry, szName))) {
			FREE(entry);
			changed = TRUE;
			continue;
		}
		*NameEnd(entry) = _T('\0');
		if (!HasString(&kept, entry)) {
			FREE(entry);
			changed = TRUE;
			continue;
		}
		entry[lstrlen(entry)] = _T('|');
		entries.items[j++] = entry;
	}
	entries.n = j;
	if (szName && *szName && (nLines > 0 || moved) && HasString(&kept, szName)) {
		cch = lstrlen(szName) + 1 + (nLines + 3) * 11 + 2;	//each number's digits (no more than 10) and a comma or bar
		if ((entry = (LPTSTR)HeapAlloc(globalHeap, 0, cch * sizeof(TCHAR))) != NULL) {
			StringCchPrintf(entry, cch, _T("%s|"), szName);
			p = entry + lstrlen(entry);
			for (i = 0; i < nLines; i++) {
				StringCchPrintf(p, cch - (p - entry), i ? _T(",%ld") : _T("%ld"), lines[i] + 1);
				p += lstrlen(p);
			}
			if (moved)
				StringCchPrintf(p, cch - (p - entry), _T("|%ld,%ld,%ld"), position->line + 1, position->column + 1, position->top + 1);
			if (AddString(&entries, entry))
				changed = TRUE;
			else
				FREE(entry);
		}
	}
	if (changed)
		WriteStore(&entries);
	FreeStrings(&entries);
	FreeStrings(&kept);
}
