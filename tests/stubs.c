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
 * @file stubs.c
 * @brief Stands in for the parts of metapad the unit tests do not link.
 *
 * The tests compile the files under test (encoding.c, dpi.c, strings.c, file_utils.c, lines.c,
 * menus.c, settings_load.c, settings_save.c, bookmark_store.c, file_watch.c, line_edit.c, and
 * bookmarks.c, by way of bookmarks_tested.c) but not metapad.c, file_load.c and the rest, which
 * need the main window. This file defines the few
 * functions of those the files under test call, and sets up metapad's globals.
 */

#define WIN32_LEAN_AND_MEAN
#define _WIN32_WINNT 0x0A00	// Windows 10 and later

#include <windows.h>
#include <commctrl.h>
#include <tchar.h>
#include <strsafe.h>

#include "../include/globals.h"
#include "../include/resource.h"
#include "../include/macros.h"
#include "../include/consts.h"
#include "test_support.h"

TCHAR gTmpBuf[GTMPBUF_LEN];	//defined in metapad.c, which the tests do not compile

static int nMessages;
static WCHAR szLastMessage[1024];
static WCHAR szTestIni[MAX_PATH];
static WCHAR szTestFav[MAX_PATH];
static WCHAR szTestFile[MAX_PATH];
static int nAnswer;
static WORD lastQuestion;
static LONG movedLines[32], nMovedLines, linesAdded;

int TestRecordMessage(const wchar_t* text, unsigned int type)
{
	(void)type;
	nMessages++;
	StringCchCopyW(szLastMessage, ARRAYSIZE(szLastMessage), text ? text : L"");
	return IDOK;
}

void TestResetGlobals(void)
{
	globalHeap = GetProcessHeap();
	hinstThis = GetModuleHandle(NULL);
	hwnd = client = status = toolbar = hdlgFind = NULL;
	gbNT = TRUE;
	nFormat = FC_ENC_ANSI | (FC_LFMT_DOS << 16);
	randVal = 1;
	nMessages = 0;
	szLastMessage[0] = L'\0';
	szFile = NULL;
	bLoading = FALSE;
	nAnswer = IDCANCEL;
	lastQuestion = 0;
	nMovedLines = linesAdded = 0;
}

void TestSetFileFormat(DWORD format)
{
	nFormat = format;
}

void TestSetRandomSeed(DWORD seed)
{
	randVal = seed;
}

int TestMessageCount(void)
{
	return nMessages;
}

LPCWSTR TestLastMessage(void)
{
	return szLastMessage;
}

void TestUseIniFile(LPCWSTR path)
{
	g_bIniMode = (path != NULL);
	StringCchCopyW(szTestIni, ARRAYSIZE(szTestIni), path ? path : L"");
	szMetapadIni = path ? szTestIni : NULL;
}

void TestSetMainWindow(HWND window)
{
	hwnd = window;
}

void TestUseFavoritesFile(LPCWSTR path)
{
	StringCchCopyW(szTestFav, ARRAYSIZE(szTestFav), path ? path : L"");
	szFav = path ? szTestFav : NULL;
}

void TestSetDocumentFile(LPCWSTR path)
{
	StringCchCopyW(szTestFile, ARRAYSIZE(szTestFile), path ? path : L"");
	szFile = path ? szTestFile : NULL;
}

const LONG* TestMovedLines(LONG* count, LONG* added)
{
	*count = nMovedLines;
	*added = linesAdded;
	return movedLines;
}

void TestSetAnswer(int button)
{
	nAnswer = button;
}

WORD TestLastQuestion(void)
{
	return lastQuestion;
}

option_struct* TestOptions(void)
{
	return &options;
}

void TestUseResourcesOf(HINSTANCE module)
{
	hinstThis = module;
}

void TestSetEditor(HWND edit, BOOL wordWrap)
{
	client = edit;
	bWordWrap = wordWrap;
	bLoading = FALSE;
	bDirtyShadow = TRUE;
	shadowLine = -1;
}

LPVOID TestHeapAlloc(SIZE_T bytes)
{
	return HeapAlloc(globalHeap, 0, bytes);
}

void TestHeapFree(LPVOID p)
{
	if (p) HeapFree(globalHeap, 0, p);
}

///// metapad functions the files under test call /////

void ReportLastError(void)
{
	TestRecordMessage(L"ReportLastError", MB_ICONEXCLAMATION);
}

void ReportError(UINT err)
{
	(void)err;
	TestRecordMessage(L"ReportError", MB_ICONEXCLAMATION);
}

BOOL LoadFile(LPTSTR szFilename, BOOL bCreate, BOOL bMRU, BOOL insert, DWORD format, LPTSTR* textOut)
{
	(void)szFilename; (void)bCreate; (void)bMRU; (void)insert; (void)format; (void)textOut;
	return FALSE;
}

void ReloadFile(void)
{
}

int AskAboutFile(WORD question, WORD details, const WORD* ids, int n, TASKDIALOG_COMMON_BUTTON_FLAGS flags)
{
	(void)details; (void)ids; (void)n; (void)flags;
	lastQuestion = question;
	return nAnswer;
}

void QueueUpdateStatus(void)
{
}

void UpdateStatus(BOOL refresh)
{
	(void)refresh;
}

void SwitchReadOnly(BOOL bNewVal)
{
	bReadOnly = bNewVal;
}

void BookmarksBeforeSetText(void)
{
}

void BookmarksMoveLines(LONG first, LONG count, const LONG* moved, LONG added)
{
	(void)first;
	linesAdded = added;
	nMovedLines = MIN(count, (LONG)ARRLEN(movedLines));
	CopyMemory(movedLines, moved, nMovedLines * sizeof(LONG));
}

void BookmarksAfterSetText(void)
{
}

void ClearBookmarks(void)
{
}

void RecoveryDocumentSaved(void)
{
}
