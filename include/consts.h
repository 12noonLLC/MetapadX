/****************************************************************************/
/*                                                                          */
/*   metapad 3.6+                                                           */
/*                                                                          */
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

///// Consts /////
#ifndef CONSTS_H
#define CONSTS_H

#define VI_KIND		""
#ifdef UNICODE
#define VI_BUILD	""
#else
#define VI_BUILD	"-ANSI"
#endif
#define VI_NAME		"Metapad X"			//product name, as users see it
#define VI_FILENAME	"MetapadX"			//base name of the .exe and its INI file (no spaces)
#define VI_FULLNAME	VI_NAME VI_KIND
//The version, the company, and its copyright notice and web site come from Directory.Build.props,
//which defines these macros for the compiler and the resource compiler.
#if !defined(VI_VERSION) || !defined(VI_VERVI) || !defined(VI_BUILDER) || !defined(VI_COPY_OWNER) || !defined(VI_URL_COMPANY)
#error Directory.Build.props defines the version and company macros: build with MSBuild
#endif
#define VI_VER		VI_VERSION VI_BUILD
//Language plugins built for metapad 3.7 still fit this string table, so keep accepting them.
#define VI_VERSYNC	"3.7"
#define VI_URL_PRODUCT	VI_URL_COMPANY "/apps/metapad-x/"	//the product page, which links to the source code on GitHub
//The original authors' copyright notices (GPLv3: keep intact).
#define VI_COPY_ORIGINAL	"\xa9 1999-2011 Alexander Davidson\n\xa9 2013 Mario Rugiero\n\xa9 2021 SoBiT Corp"
#define VI_COPY_LINE	VI_COPY_OWNER ". Based on metapad, \xa9 1999-2011 Alexander Davidson, \xa9 2013 Mario Rugiero, \xa9 2021 SoBiT Corp."

#if defined(_M_ARM64) || defined(__aarch64__)
#define VI_ARCH		"ARM64"
#elif defined(_M_X64) || defined(__x86_64__)
#define VI_ARCH		"x64"
#else
#define VI_ARCH		"x86"
#endif

#define REGKEY_LEGACY	_T("SOFTWARE\\metapad")	//original metapad's settings, imported once on first run
#define APPDATA_FOLDER_NAME _T(VI_NAME)	//per-user data folder under %APPDATA% (packaged builds)
#define MAXFN 4096
#define MAXFONT 32
#define MAXARGS 4096
#define MAXQUOTE 1024
#define MAXFIND 32767
#define MAXINSERT 32767
#define MAXSTRING 500
//#define MAXFAVES 16
#define MAXMACRO 32767
#define MAXDATEFORMAT 255
#define LARGEFILESIZEWARN 0x1000000
#define LARGEPASTEWARN 0x400000
#define FULL_REPLACE_MAX_PASSES 1000	//Full Replace stops after this many passes,
#define FULL_REPLACE_MAX_GROWTH 1000000	//or once the text has grown past twice its length plus this many characters

#define NUMSTATPANES 9
#define THROTTLEMAX 768

#define NUMFINDS 25
#define NUMINSERTS 25
#define SBPANE_TYPE 0
#define SBPANE_INS 1
#define SBPANE_SIZE 2
#define SBPANE_WORDS 3			//the number of words
#define SBPANE_LINES 4			//the number of lines
#define SBPANE_LINE 5			//the caret's line
#define SBPANE_COL 6
#define SBPANE_ZOOM 7
#define SBPANE_MESSAGE 8
#define ZOOM_MIN 10				//the editor's zoom, in percent: the least,
#define ZOOM_MAX 300			//the most,
#define ZOOM_STEP 10			//and the step for Zoom In and Zoom Out
#define IDT_UPDATE 1
#define IDT_RECOVERY 2			//copy the unsaved text (recovery.c)
#define IDT_FILE_CHANGED 4		//offer to reload the file, which changed outside this window (file_watch.c)
#define IDT_TAIL 8				//check the file in tail mode (tail.c)
#define IDT_HIGHLIGHT 16		//highlight the matches in view (highlight.c)
#define WM_FILE_CHECKED (WM_APP + 2)	//to the main window: the check of the document's file ended

#define ID_CLIENT 100
#define ID_STATUSBAR 101
#define ID_TOOLBAR 102
#define ID_GUTTER 103

#define APPTHEME_SYSTEM 0	//options.nAppTheme: light or dark as Windows is
#define APPTHEME_LIGHT 1
#define APPTHEME_DARK 2

#define LWA_COLORKEY 0x00000001
#define LWA_ALPHA 0x00000002

#ifndef WS_EX_LAYERED
#define WS_EX_LAYERED 0x00080000
#endif

#endif

