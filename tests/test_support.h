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
 * @file test_support.h
 * @brief What stubs.c gives the tests: metapad's globals set up as the program would,
 *        and the messages the code under test reported.
 *
 * Include metapad.h first, for option_struct.
 */

#ifndef TEST_SUPPORT_H
#define TEST_SUPPORT_H

#include <windows.h>

/** Sets the globals the code under test reads, as metapad's startup does. Call before each test. */
void TestResetGlobals(void);

/** Sets the current file format (metapad's nFormat): an FC_ENC_* value, or 0x80000000 | a code page. */
void TestSetFileFormat(DWORD format);

/** Seeds metapad's pseudo-random generator (the \$ wildcard), so a test can repeat its output. */
void TestSetRandomSeed(DWORD seed);

/** The number of messages reported (ERROROUT, MSGOUT, ReportLastError) since the last reset. */
int TestMessageCount(void);

/** The text of the last message reported, or an empty string. */
LPCWSTR TestLastMessage(void);

/**
 * Makes the settings code read and write the INI file at path, as the portable edition does.
 * NULL goes back to the registry, which no test may use: it holds the settings of whoever runs them.
 */
void TestUseIniFile(LPCWSTR path);

/** Makes window metapad's main window (the global "hwnd"), whose menu bar the menu code fills. NULL: none. */
void TestSetMainWindow(HWND window);

/** Makes the menu code read the favorites file at path (the global "szFav"). NULL: none. */
void TestUseFavoritesFile(LPCWSTR path);

/** metapad's settings (the global "options"). Include metapad.h before this header. */
option_struct* TestOptions(void);

/** Makes metapad load its resources (the menu bar) from module, until TestResetGlobals. */
void TestUseResourcesOf(HINSTANCE module);

/** Allocates from metapad's heap, as the code under test does; for buffers it may free or replace. */
LPVOID TestHeapAlloc(SIZE_T bytes);

/** Frees memory the code under test allocated from metapad's heap. NULL is ignored. */
void TestHeapFree(LPVOID p);

/** Makes the document's file the one at path (the global "szFile"). NULL: a document without a file. */
void TestSetDocumentFile(LPCWSTR path);

/**
 * Where the last command on whole lines said its lines went, for the bookmarks (BookmarksMoveLines).
 * @param[out] count How many lines there were (the first 32 are kept), or 0 if there was no such command.
 * @param[out] added How many lines more there are.
 */
const LONG* TestMovedLines(LONG* count, LONG* added);

/**
 * bookmarks.c's own BookmarksBeforeSetText and BookmarksAfterSetText, as bookmarks_tested.c names
 * them. The functions of those names are stubs.c's, which LineEditTests reads.
 */
void TestedBookmarksBeforeSetText(void);
void TestedBookmarksAfterSetText(void);

/** Sets the button that answers the next questions about the document's file (AskAboutFile). */
void TestSetAnswer(int button);

/** The string ID of the last question asked about the document's file since the last reset, or 0. */
WORD TestLastQuestion(void);

/**
 * Makes the edit control metapad's editor (the global "client"), with word wrap on or off as metapad sees it
 * (bWordWrap), and has the code under test read its text afresh. NULL: no editor.
 */
void TestSetEditor(HWND edit, BOOL wordWrap);

#endif
