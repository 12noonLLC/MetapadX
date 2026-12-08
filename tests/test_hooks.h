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
 * @file test_hooks.h
 * @brief Force-included ahead of each metapad source file the unit tests compile.
 *
 * metapad reports errors with message boxes (ERROROUT and MSGOUT in macros.h). A message box
 * in a test run would wait for a click that never comes, so in the tests these record the
 * message instead (see stubs.c), and a test can check that one was reported.
 */

#ifndef TEST_HOOKS_H
#define TEST_HOOKS_H

// No #include: this comes before the file's own includes and their settings (_WIN32_WINNT).
// In C, wchar_t is unsigned short (WCHAR) on Windows.
#ifdef __cplusplus
extern "C" int TestRecordMessage(const wchar_t* text, unsigned int type);
#else
int TestRecordMessage(const unsigned short* text, unsigned int type);
#endif

#define ERROROUT(_x) TestRecordMessage(_x, 0x30u)
#define MSGOUT(_x) TestRecordMessage(_x, 0x40u)
#define DBGOUT(_x, _y) TestRecordMessage(_x, 0x30u)

#endif
