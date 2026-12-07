/****************************************************************************/
/*                                                                          */
/*   metapad X                                                              */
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
 * @file pch.h
 * @brief The headers every source file includes first.
 *
 * The Visual Studio project compiles them once, into a precompiled header (see pch.c), and
 * every other source file starts from that. Other compilers include them as usual.
 * Change this file rarely: each change compiles every source file again.
 */

#ifndef PCH_H
#define PCH_H

#define WIN32_LEAN_AND_MEAN
#define _WIN32_WINNT 0x0A00	// Windows 10 and later

#include <windows.h>
#include <shellapi.h>
#include <commdlg.h>
#include <commctrl.h>
#include <richedit.h>
#include <tchar.h>
#include <appmodel.h>
#ifdef UNICODE
#include <wchar.h>
#endif

#ifdef _MSC_VER
#pragma intrinsic(memset)
#endif

#include "include/consts.h"
#include "include/resource.h"
#include "include/globals.h"
#include "include/macros.h"
#include "include/metapad.h"
#include "include/encoding.h"
#include "include/dpi.h"

// Last: it marks the unbounded string functions (lstrcpy, lstrcat, wsprintf...) as deprecated
// in all the code that follows. Use its StringCch functions, sized with ARRLEN for arrays.
#include <strsafe.h>

#endif
