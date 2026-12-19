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


#include "pch.h"


#define WS_EX_LAYOUTRTL	0x00400000L


static HINSTANCE hinstLang = NULL;


static const CHAR strings[] = ""
/*		1		IDS_VERSION_SYNCH				*/	"\0" VI_VERSYNC
/*		2		IDS_PLUGIN_LANGUAGE				*/	"\0"
/*		3		IDS_PLUGIN_RELEASE				*/	"\0"
/*		4		IDS_PLUGIN_TRANSLATOR			*/	"\0"
/*		5		IDS_PLUGIN_EMAIL				*/	"\0"
/*		8		IDS_DEFAULT_FILTER				*/	"\0All Textual File Types|*.txt;*.htm;*.html;*.c;*.cpp;*.h;*.java|Text Files (*.txt)|*.txt|HTML (*.html; *.htm)|*.html;*.htm|Source Code (*.c; *.cpp; *.h; *.java)|*.c;*.cpp;*.h;*.java|All Files (*.*)|*.*|"
/*		9		IDS_DIRTYFILE					*/	"\0Save changes to %s?"
/*		10		IDS_ERROR_LOCKED				*/	"\0Error writing to file - it may be locked or read-only."
/*		11		IDS_ERROR_SEARCH				*/	"\0Search string not found."
/*		12		IDS_LAUNCH_WARNING				*/	"\0Warning - you have chosen not to save AND to close " VI_NAME " on external launch.\n\nThis could cause you to lose data!"
/*		13		IDS_READONLY_INDICATOR			*/	"\0(read-only)"
/*		15		IDS_ERROR_FAVOURITES			*/	"\0Error in favorites file. It may have been modified and is not synchronized."
/*		16		IDS_FILE_LOADING				*/	"\0Loading file..."
/*		17		IDS_READONLY_WARNING			*/	"\0This file is read-only. You must save to a different file."
/*		18		IDS_PRINTER_NOT_FOUND			*/	"\0Printer not found!\n(Perhaps try reinstalling the printer.)"
/*		19		IDS_PRINT_INIT_ERROR			*/	"\0Error initializing printing. (CommDlgExtendedError: %#04x)"
/*		20		IDS_PRINT_ABORT_ERROR			*/	"\0Error aborting printing."
/*		21		IDS_PRINT_START_ERROR			*/	"\0StartDoc printing error. Printing canceled."
/*		22		IDS_DRAWTEXT_ERROR				*/	"\0Error calling DrawText."
/*		23		IDS_PRINT_ERROR					*/	"\0There was an error during printing. Print canceled."
/*		24		IDS_VIEWER_ERROR				*/	"\0Error launching external viewer."
/*		26		IDS_VIEWER_MISSING				*/	"\0External viewer is not configured."
/*		28		IDS_NO_DEFAULT_VIEWER			*/	"\0No viewer associated with this file type."
/*		30		IDS_REGISTRY_WINDOW_ERROR		*/	"\0Missing window placement registry values - using default settings."
/*		33		IDS_CREATE_FILE_MESSAGE			*/	"\0\"%s\" not found. Create it?"
/*		34		IDS_FILE_CREATE_ERROR			*/	"\0File creation error."
/*		35		IDS_FILE_NOT_FOUND				*/	"\0File not found."
/*		36		IDS_FILE_LOCKED_ERROR			*/	"\0File is locked by another process."
#ifdef UNICODE
"\0\0"
#else
/*	A	37		IDS_UNICODE_CONVERT_ERROR		*/	"\0Error converting from Unicode file."
/*	A	38		IDS_UNICODE_CHARS_WARNING		*/	"\0Detected non-ANSI characters in this Unicode file.\n\nData will be lost if this file is saved!"
#endif
/*		39		IDS_BINARY_FILE_WARNING			*/	"\0This is a binary file.\nConvert any NULL terminators to spaces and load anyway?"
#ifdef UNICODE
"\0"
#else
/*	A	40		IDS_UNICODE_STRING_ERROR		*/	"\0Error converting to Unicode string."
#endif
/*		41		IDS_WRITE_BOM_ERROR				*/	"\0Error writing BOM."
/*	R	42		IDS_FONT_UNDO_WARNING			*/	"\0Applying new font settings. This action will empty the undo buffer."
/*		43		IDS_CHAR_WIDTH_ERROR			*/	"\0Couldn't get char width."
/*		44		IDS_PARA_FORMAT_ERROR			*/	"\0Couldn't set para format."
/*		45		IDS_QUERY_SEARCH_TOP			*/	"\0Reached end of file. Continue searching from the top?"
/*		46		IDS_QUERY_SEARCH_BOTTOM			*/	"\0Reached beginning of file. Continue searching from the bottom?"
/*		47		IDS_RECENT_MENU					*/	"\0&Recent"
/*		49		IDS_MAX_RECENT_WARNING			*/	"\0Enter a maximum Recent File size between 0 and 16."
/*		50		IDS_STICKY_MESSAGE				*/	"\0Main window will now always start up with its current size and position."
/*		51		IDS_CLEAR_FIND_WARNING			*/	"\0This action will clear find, replace, and insert histories."
/*		52		IDS_CLEAR_RECENT_WARNING		*/	"\0This action will clear the recent files history."
/*		53		IDS_SELECT_PLUGIN_WARNING		*/	"\0Select a language plugin or choose Default (English)."
/*		55		IDS_MARGIN_WIDTH_WARNING		*/	"\0Enter a margin width between 0 and 300."
/*		56		IDS_TRANSPARENCY_WARNING		*/	"\0Enter a transparency mode percent between 1 and 99."
/*		57		IDS_TAB_SIZE_WARNING			*/	"\0Enter a tab size between 1 and 100."
/*		59		IDS_TB_NEWFILE					*/	"\0New File"
/*		60		IDS_TB_OPENFILE					*/	"\0Open File"
/*		61		IDS_TB_SAVEFILE					*/	"\0Save File"
/*		62		IDS_TB_PRINT					*/	"\0Print"
/*		63		IDS_TB_FIND						*/	"\0Find"
/*		64		IDS_TB_REPLACE					*/	"\0Replace"
/*		65		IDS_TB_CUT						*/	"\0Cut"
/*		66		IDS_TB_COPY						*/	"\0Copy"
/*		67		IDS_TB_PASTE					*/	"\0Paste"
/*		68		IDS_TB_UNDO						*/	"\0Undo"
/*	R	69		IDS_TB_REDO						*/	"\0Redo"
/*		70		IDS_TB_SETTINGS					*/	"\0Settings"
/*		71		IDS_TB_REFRESH					*/	"\0Refresh/Revert"
/*		72		IDS_TB_WORDWRAP					*/	"\0Word Wrap"
/*		73		IDS_TB_PRIMARYFONT				*/	"\0Primary Font"
/*		74		IDS_TB_ONTOP					*/	"\0Always On Top"
/*		75		IDS_TB_PRIMARYVIEWER			*/	"\0Launch Primary Viewer"
/*		76		IDS_TB_SECONDARYVIEWER			*/	"\0Launch Secondary Viewer"
/*	R	77		IDS_CANT_UNDO_WARNING			*/	"\0Can't undo this action!"
/*	R	78		IDS_MEMORY_LIMIT				*/	"\0Reached memory limit at %s bytes!"
"\0\0"
/*	R	81		IDS_UNDO_HYPERLINKS_WARNING		*/	"\0Updating hyperlinks. This action will empty the undo buffer."
/*		82		IDS_CHANGE_READONLY_ERROR		*/	"\0Unable to change the read-only attribute for this file."
/*		83		IDS_SETTINGS_TITLE				*/	"\0Settings"
/*		84		IDS_NO_SELECTED_TEXT			*/	"\0No selected text."
/*		86		IDS_ITEMS_REPLACED				*/	"\0Replaced %s item(s)."
/*		87		IDS_MENU_LANGUAGE_PLUGIN		*/	"\0&Language Plugin..."
/*	R	88		IDS_RICHED_MISSING_ERROR		*/	"\0" VI_NAME " could not load the Windows Rich Edit control (MSFTEDIT.DLL)."
/*		89		IDS_COMMAND_LINE_OPTIONS		*/	"\0Usage: " VI_FILENAME " [/i | /m | /v | /s] [/p | /g row:col | /e | /t] [filename]\n\nOption descriptions:\n\n\t/i - force INI mode for settings\n\t/m - migrate all registry settings to INI file\n\t/g row:col - go to position at row and column\n\t/e - go to end of file\n\t/t - tail: follow the end of the file as it grows\n\t/p - print file\n\t/v - disable plugin version checking\n\t/s - skip loading language plugin"
/*		90		IDS_GLOBALLOCK_ERROR			*/	"\0GlobalLock failed"
/*		91		IDS_CLIPBOARD_UNLOCK_ERROR		*/	"\0Error unlocking clipboard memory."
/*		92		IDS_CLIPBOARD_OPEN_ERROR		*/	"\0Error opening clipboard."
/*		93		IDS_FILE_READ_ERROR				*/	"\0Error reading file."
"\0\0\0"
/*		97		IDS_INVALID_PLUGIN_ERROR		*/	"\0Error loading language plugin. It is probably not a valid metapad language plugin."
/*		98		IDS_BAD_STRING_PLUGIN_ERROR		*/	"\0Error fetching version string resource from plugin. It is probably not a valid metapad language plugin."
/*		99		IDS_PLUGIN_MISMATCH_ERROR		*/	"\0Your language plugin is for metapad %s, but this version of " VI_NAME " needs a plugin for metapad %s.\n\nSome menu or dialog texts may not be translated."
/*		100		IDS_ALLRIGHTS					*/	"\0All Rights Reserved"
/*		102		IDS_DEFAULT_FILTER_TEXT			*/	"\0Text (*.*)|*.*|"
/*		103		IDS_NEW_FILE					*/	"\0new file"
/*		104		IDS_MACRO_LENGTH_ERROR			*/	"\0Selection is larger than maximum quick buffer length."
/*		111		IDS_RECOVERY_LATER				*/	"\0&Not now"
/*		114		IDD_GOTO						*/	"\0Go To Line"
/*		128		IDD_FAV_NAME					*/	"\0Add Favorite"
/*		199		IDS_ERROR						*/	"\0Error"
/*		200		IDS_ERROR_MSG					*/	"\0\nError 0x%08X"
/*		201		IDS_UNICODE_SAVE_TRUNCATION		*/	"\0Some characters in this text cannot be saved in the selected encoding!\n\nWould you like to save this file as UTF-8?"
/*		202		IDS_UNICODE_LOAD_ERROR			*/	"\0Error converting file to Unicode."
/*		203		IDS_UNICODE_LOAD_TRUNCATION		*/	"\0Detected unsupported or invalid code points.\n\nData will be lost if this file is saved!"
/*		204		IDS_BINARY_FILE_WARNING_SAFE	*/	"\0This is a binary file. Load anyway?\nNull terminators will be preserved unless the File Format is changed."
/*		205		IDS_LARGE_FILE_WARNING			*/	"\0This file is very large (>16 MB). Loading it may take a long time.\nLoad anyway?"
/*		206		IDS_UNICODE_CONV_ERROR			*/	"\0Error converting string to Unicode"
/*		207		IDS_ESCAPE_ERROR				*/	"\0%s in '%s' near:\n"
/*		208		IDS_ESCAPE_BADCHARS				*/	"\0Invalid characters in base-%d string"
/*		209		IDS_ESCAPE_BADALIGN				*/	"\0The base-%d string is not a multiple of %d characters"
/*		210		IDS_ESCAPE_EXPECTED				*/	"\0Expected base-%d string"
/*		211		IDS_ESCAPE_CTX_FIND				*/	"\0Find what"
/*		212		IDS_ESCAPE_CTX_REPLACE			*/	"\0Replace with"
/*		213		IDS_ESCAPE_CTX_INSERT			*/	"\0Insert Text"
/*		214		IDS_ESCAPE_CTX_CLIPBRD			*/	"\0Clipboard"
/*		215		IDS_ESCAPE_CTX_MACRO			*/	"\0Macro"
/*		216		IDS_ESCAPE_CTX_QUOTE			*/	"\0Quote string"
/*		217		IDS_LARGE_PASTE_WARNING			*/	"\0About to insert %s characters of text.\nThis may take a very long time!\nContinue?"
/*		218		IDS_ITEMS_REPLACED_ITER			*/	"\0Replaced %s item(s) in %s iteration(s)."
/*		219		IDS_ENC_REINTERPRET				*/	"\0Reinterpret the current text as %s?"
/*		220		IDS_LFMT_MIXED					*/	"\0This text has mixed line endings.\nYou can normalize the line endings in the File > File Format menu."
/*		221		IDS_LFMT_FIXED					*/	"\0Mixed line endings have been normalized.\nYou can change the line endings in the File > File Format menu."
/*		222		IDS_SETDEF_FORMAT_WARN			*/	"\0Note that all files without a Byte-Order Mark will now be interpreted as %s!"
/*		223		IDS_ENC_BAD						*/	"\0This code page is not available on your system."
/*		224		IDS_ENC_FAILED					*/	"\0Error converting to the selected code page!\nThe data was instead saved as ANSI."
/*		225		IDS_FILE_SAVING					*/	"\0Saving file..."
/*		226		IDS_LFMT_NORMALIZE				*/	"\0Normalize line endings now?"
/*		227		IDS_RESTART_SCROLLBARS			*/	"\0The change in \"Always show scrollbars\" will be reflected upon restarting the program."
/*		228		IDS_TB_ZOOMIN					*/	"\0Zoom In"
/*		229		IDS_TB_ZOOMOUT					*/	"\0Zoom Out"
/*		230		IDS_TB_ZOOMRESET				*/	"\0Restore Default Zoom"
/*		231		IDS_ZOOM_PERCENT				*/	"\0%d%%"
/*		232		IDS_CHANGED_QUESTION			*/	"\0Reload %s?"
/*		233		IDS_CHANGED_DETAILS				*/	"\0The file was changed outside this window."
/*		234		IDS_CHANGED_DETAILS_UNSAVED		*/	"\0The file was changed outside this window. If you reload it, you lose your unsaved changes."
/*		235		IDS_CHANGED_RELOAD				*/	"\0&Reload"
/*		236		IDS_CHANGED_REPLACE_QUESTION	*/	"\0Replace %s?"
/*		237		IDS_CHANGED_REPLACE_DETAILS		*/	"\0The file was changed outside this window. If you replace it, those changes are lost."
/*		238		IDS_CHANGED_REPLACE				*/	"\0&Replace"
/*		239		IDS_CHANGED_SAVEAS				*/	"\0Save &As..."
/*		240		IDS_MATCHES_FOUND				*/	"\0Found %s match(es)."
/*		241		IDS_RECOVERED_FILE				*/	"\0Your changes to %s were recovered"
/*		242		IDS_RECOVERED_TEXT				*/	"\0Your unsaved text was recovered"
/*		243		IDS_RECOVERED_DETAILS			*/	"\0Metapad X stopped before you saved. This is the text as it was on %s at %s.\n\nTo keep it, save it. To discard it, press Ctrl+N."
/*		244		IDS_STATFMT_CHARS				*/	"\0 Characters: %s "
/*		245		IDS_TB_TAIL						*/	"\0Tail: follow the end of the file"
/*		246		IDS_TAIL_QUESTION				*/	"\0Tail %s?"
/*		247		IDS_TAIL_DETAILS				*/	"\0Tail mode shows the file as it is saved, and follows its end as it grows. If you turn it on, you lose your unsaved changes."
/*		248		IDS_TAIL_DISCARD				*/	"\0&Tail"
/*		249		IDS_FULL_REPLACE_ENDLESS		*/	"\0Full Replace would never finish, because the replacement text contains the text to find.\nUse Replace All to replace each match once."
/*		250		IDS_FULL_REPLACE_STOPPED		*/	"\0Full Replace stopped after %s iterations, because it might never finish.\nNothing was replaced."
/*		441		IDS_DECODEBASE_BADLEN			*/	"\0Invalid code string length!"
/*		442		IDS_DECODEBASE_BADCHAR			*/	"\0Invalid code characters!"
/*		490		IDS_MIGRATED					*/	"\0Migration to INI completed."
/*		491		IDS_STATFMT_BYTES				*/	"\0 Bytes: %s "
/*		492		IDS_STATFMT_LINES				*/	"\0 Lines: %s "
/*		493		IDS_STATFMT_SEL					*/	"\0 Selected %s:%d  ->  %s:%d  %s  %s"
/*		495		IDS_STATFMT_COL					*/	"\0 Col: %d"
/*		496		IDS_STATFMT_CARETLINE			*/	"\0 Line: %s"
/*		497		IDS_STATFMT_WORDS				*/	"\0 Words: %s "
/*	R	498		IDS_STATFMT_INS					*/	"\0 INS"
/*	R	499		IDS_STATFMT_OVR					*/	"\0OVR"
/*		500		STR_METAPAD						*/	"\0" VI_NAME
/*		501		STR_CAPTION_FILE				*/	"\0 - " VI_NAME " "
/*	!	502		STR_ABOUT						*/	"\0Version " VI_VER " (" VI_ARCH ")"
/*		503		STR_ABOUT_TITLE					*/	"\0About " VI_NAME
/*		504		STR_ABOUT_OWNER					*/	"\0" VI_COPY_OWNER
/*		505		STR_URL_COMPANY					*/	"\0<a href=\"" VI_URL_COMPANY "\">12noon.com</a>"
/*		506		STR_FAV_FILE					*/	"\0metafav.ini"
/*		507		STR_INI_FILE					*/	"\0" VI_FILENAME ".ini"
/*		508		STR_URL							*/	"\0<a href=\"" VI_URL_PRODUCT "\">12noon.com/apps/metapad-x</a>"
/*		509		STR_REGKEY						*/	"\0SOFTWARE\\12noon\\" VI_NAME
/*		510		STR_FAV_APPNAME					*/	"\0Favourites"
/*		511		STR_OPTIONS						*/	"\0Options"
/*		512		STR_COPYRIGHT					*/	"\0Based on metapad\n" VI_COPY_ORIGINAL
/*		513		IDS_PLUGIN_ERRFIND				*/	"\0Could not find the language plugin."
/*		514		IDS_PLUGIN_ERR					*/	"\0Temporarily reverting language to Default (English)\n\nCheck the language plugin setting."
/*		515		STR_ABOUT_LICENSE				*/	"\0" VI_NAME " is free software: you can redistribute it and/or modify it under the terms of the <a href=\"https://www.gnu.org/licenses/gpl-3.0.html\">GNU General Public License</a>, version 3 or later. It comes with ABSOLUTELY NO WARRANTY."
/*		518		IDS_FILTER_EXEC					*/	"\0Executable Files (*.exe)|*.exe|All Files (*.*)|*.*|"
/*		519		IDS_FILTER_PLUGIN				*/	"\0metapad language plugins (*.lng, *.dll)|*.lng;*.dll|All Files (*.*)|*.*|"
/*		520		IDS_LOADLNG_ERROR				*/	"\0Error loading language plugin on line %s: ID number missing or out of range or invalid escape sequence"
/*		600		IDSS_WSTATE						*/	"\0w_WindowState"
/*		601		IDSS_WLEFT						*/	"\0w_Left"
/*		602		IDSS_WTOP						*/	"\0w_Top"
/*		603		IDSS_WWIDTH						*/	"\0w_Width"
/*		604		IDSS_WHEIGHT					*/	"\0w_Height"
/*		605		IDSS_MRU						*/	"\0mru_%d"
/*		606		IDSS_MRUTOP						*/	"\0mru_Top"
/*		607		IDSS_SHOWGOTOOFFSET				*/	"\0bShowGotoOffset"
/*		608		IDSS_SYSTEMCOLOURS				*/	"\0bSystemColours"
/*		609		IDSS_SYSTEMCOLOURS2				*/	"\0bSystemColours2"
/*		610		IDSS_SMARTHOME					*/	"\0bSmartHome"
/*		611		IDSS_AUTOSAVEEXT				*/	"\0bAutoSaveExt"
/*		612		IDSS_CONTEXTCURSOR				*/	"\0bContextCursor"
/*		613		IDSS_CURRENTFINDFONT			*/	"\0bCurrentFindFont"
/*		614		IDSS_PRINTWITHSECONDARYFONT		*/	"\0bPrintWithSecondaryFont"
/*		615		IDSS_SAVEHISTORY				*/	"\0bSaveHistory"
/*		616		IDSS_FINDAUTOSELECT				*/	"\0bFindAutoSelect"
/*		617		IDSS_RECENTONOWN				*/	"\0bRecentOnOwn"
/*		618		IDSS_INSERTTIME					*/	"\0bInsertTime"
/*		619		IDSS_WARNINGPROMPTS				*/	"\0bWarningPrompts"
"\0"
/*		621		IDSS_STICKYWINDOW				*/	"\0bStickyWindow"
/*		622		IDSS_READONLYMENU				*/	"\0bReadOnlyMenu"
/*		623		IDSS_SELECTIONMARGINWIDTH		*/	"\0nSelectionMarginWidth"
/*		624		IDSS_MAXMRU						*/	"\0nMaxMRU"
/*		625		IDSS_FORMAT						*/	"\0nFormat"
/*		626		IDSS_TRANSPARENTPCT				*/	"\0nTransparentPct"
/*		627		IDSS_CAPTIONDIR					*/	"\0bCaptionDir"
/*		628		IDSS_AUTOINDENT					*/	"\0bAutoIndent"
/*		629		IDSS_INSERTSPACES				*/	"\0bInsertSpaces"
/*		630		IDSS_FINDAUTOWRAP				*/	"\0bFindAutoWrap"
/*		631		IDSS_QUICKEXIT					*/	"\0bQuickExit"
/*		632		IDSS_SAVEWINDOWPLACEMENT		*/	"\0bSaveWindowPlacement"
/*		633		IDSS_SAVEMENUSETTINGS			*/	"\0bSaveMenuSettings"
/*		634		IDSS_SAVEDIRECTORY				*/	"\0bSaveDirectory"
/*		635		IDSS_LAUNCHCLOSE				*/	"\0bLaunchClose"
/*		636		IDSS_FAVES						*/	"\0bFaves"
"\0\0"
/*	R	639		IDSS_LINKDOUBLECLICK			*/	"\0bLinkDoubleClick"
/*	R	640		IDSS_ALWAYSSHOWSCROLLBARS		*/	"\0bAlwaysShowScrollbars"
/*	R	641		IDSS_UNDOBUFFERPROMPT			*/	"\0bUndoBufferPrompt"
/*		642		IDSS_LAUNCHSAVE					*/	"\0nLaunchSave"
/*		643		IDSS_TABSTOPS					*/	"\0nTabStops"
/*		644		IDSS_NPRIMARYFONT				*/	"\0nPrimaryFont"
/*		645		IDSS_NSECONDARYFONT				*/	"\0nSecondaryFont"
#ifdef UNICODE
/*	!	648		IDSS_PRIMARYFONT				*/	"\0PrimaryFontU"
/*	!	649		IDSS_SECONDARYFONT				*/	"\0SecondaryFontU"
#else
/*	!	648		IDSS_PRIMARYFONT				*/	"\0PrimaryFont"
/*	!	649		IDSS_SECONDARYFONT				*/	"\0SecondaryFont"
#endif
/*		650		IDSS_BROWSER					*/	"\0szBrowser"
/*		651		IDSS_BROWSER2					*/	"\0szBrowser2"
/*		652		IDSS_LANGPLUGIN					*/	"\0szLangPlugin"
/*		653		IDSS_FAVDIR						*/	"\0szFavDir"
/*		654		IDSS_ARGS						*/	"\0szArgs"
/*		655		IDSS_ARGS2						*/	"\0szArgs2"
/*		656		IDSS_QUOTE						*/	"\0szQuote"
/*		657		IDSS_CUSTOMDATE					*/	"\0szCustomDate"
/*		658		IDSS_CUSTOMDATE2				*/	"\0szCustomDate2"
/*		659		IDSS_MACROARRAY					*/	"\0szMacroArray%d"
/*		660		IDSS_BACKCOLOUR					*/	"\0BackColour"
/*		661		IDSS_FONTCOLOUR					*/	"\0FontColour"
/*		662		IDSS_BACKCOLOUR2				*/	"\0BackColour2"
/*		663		IDSS_FONTCOLOUR2				*/	"\0FontColour2"
/*		664		IDSS_MARGINS					*/	"\0rMargins"
/*		665		IDSS_WORDWRAP					*/	"\0m_WordWrap"
/*		666		IDSS_FONTIDX					*/	"\0m_PrimaryFont"
/*		667		IDSS_SMARTSELECT				*/	"\0m_SmartSelect"
/*	R	668		IDSS_HYPERLINKS					*/	"\0m_Hyperlinks"
/*		669		IDSS_SHOWSTATUS					*/	"\0m_ShowStatus"
/*		670		IDSS_SHOWTOOLBAR				*/	"\0m_ShowToolbar"
/*		671		IDSS_ALWAYSONTOP				*/	"\0m_AlwaysOnTop"
/*		672		IDSS_TRANSPARENT				*/	"\0m_Transparent"
/*		673		IDSS_CLOSEAFTERFIND				*/	"\0bCloseAfterFind"
/*		674		IDSS_CLOSEAFTERREPLACE			*/	"\0bCloseAfterReplace"
/*		675		IDSS_CLOSEAFTERINSERT			*/	"\0bCloseAfterInsert"
/*		676		IDSS_ESCAPESEQUENCES			*/	"\0bEscapeSequences"
/*		677		IDSS_FILEFILTER					*/	"\0FileFilter"
/*		678		IDSS_FINDARRAY					*/	"\0szFindArray%d"
/*		679		IDSS_REPLACEARRAY				*/	"\0szReplaceArray%d"
/*		680		IDSS_INSERTARRAY				*/	"\0szInsertArray%d"
/*		681		IDSS_LASTDIRECTORY				*/	"\0szLastDirectory"
/*		682		IDSS_DIGITGRP					*/	"\0bDigitGrp"
/*		683		IDSS_LINENUMBERS				*/	"\0m_LineNumbers"
/*		684		IDSS_APPTHEME					*/	"\0nAppTheme"
/*		685		IDSS_KEEPRECOVERY				*/	"\0bKeepRecovery"
/*		686		IDSS_BOOKMARKS					*/	"\0Bookmarks"
/*		756		IDSD_QUOTE						*/	"\0> "
/*		757		IDSD_CUSTOMDATE					*/	"\0yyyyMMdd-HHmmss "
/*		1001	IDC_OK							*/	"\0OK"
/*		1002	IDC_CANCEL						*/	"\0Cancel"
/*		1013	IDC_BUTTON_BROWSE				*/	"\0\1"
/*		1015	IDC_BUTTON_BROWSE2				*/	"\0..."
/*		1037	ID_SMARTSELECT					*/	"\0S&mart Select\tCtrl+M"
/*		1040	IDC_FIND_MATCH_WORD				*/	"\0Match &whole word only"
/*		1041	IDC_FIND_MATCH_CASE				*/	"\0Match &case"
/*		1043	IDC_OFFSET_TEXT					*/	"\0&Offset:"
/*		1045	IDC_RADIO_SELECTION				*/	"\0&Selection"
/*		1046	IDC_RADIO_WHOLE					*/	"\0Wh&ole file"
/*		1076	IDC_CLOSE_AFTER_FIND			*/	"\0C&lose dialog after find"
/*		1078	IDC_NAME						*/	"\0&Favorite name:"
/*		1086	IDC_RADIO_LANG_DEFAULT			*/	"\0&Default (English)"
/*		1087	IDC_RADIO_LANG_PLUGIN			*/	"\0&Language plugin:"
/*		1088	IDC_TEXT_MACRO					*/	"\0Alt + &%d:"
/*		1089	IDC_CLOSE_AFTER_INSERT			*/	"\0C&lose dialog after insert"
/*		1090	IDC_CLOSE_AFTER_REPLACE			*/	"\0C&lose after replace all"
/*		1091	IDC_TEXT_FIND					*/	"\0Fi&nd what:"
/*		1092	IDC_TEXT_REPLACE				*/	"\0Re&place with:"
/*		1540	IDD_FIND						*/	"\0Find"
/*		1541	IDD_REPLACE						*/	"\0Replace"
/*		1546	IDD_PAGE_SETUP					*/	"\0Page Setup"
/*		1550	IDD_ABOUT_PLUGIN				*/	"\0Language Plugin"
/*		1551	IDD_INSERT						*/	"\0Insert"
/*		1552	IDD_CP							*/	"\0Enter code page number"
/*		1553	IDD_SETTINGS_GENERAL	*/	"\0General"
/*		1554	IDD_SETTINGS_APPEARANCE	*/	"\0Appearance"
/*		1555	IDD_SETTINGS_EDITING	*/	"\0Editing"
/*		1556	IDD_SETTINGS_INSERT	*/	"\0Insert"
/*		1557	IDD_SETTINGS_FIND	*/	"\0Find"
/*		1558	IDD_SETTINGS_FILES	*/	"\0Files"
/*		1559	IDD_SETTINGS_VIEWERS	*/	"\0Viewers"
/*		2039	FC_LFMT_DOS						*/	"\0DOS"
/*		2040	FC_LFMT_UNIX					*/	"\0Unix"
/*		2048	FC_LFMT_MAC						*/	"\0Mac"
/*		2049	FC_LFMT_MIXED					*/	"\0RAW"
/*		2089	FC_ENC_UTF16					*/	"\0Unicode"
/*		2090	FC_ENC_UTF16BE					*/	"\0Unicode BE"
/*		2109	FC_ENC_UTF8						*/	"\0UTF-8"
/*		2111	FC_ENC_ANSI						*/	"\0ANSI"
/*		2112	FC_ENC_BIN						*/	"\0Binary"
/*		2118	FC_ENC_CODEPAGE					*/	"\0CP%d"
/*		24001	IDDC_FIND_BASE+IDOK				*/	"\0\7"
/*		24002	IDDC_FIND_BASE+IDCANCEL			*/	"\0\7"
/*		24027	IDDC_FIND_BASE+27				*/	"\0C&ount"
/*		24056	IDDC_FIND_BASE+56				*/	"\0&Up"
/*		24057	IDDC_FIND_BASE+57				*/	"\0&Down"
/*		24072	IDDC_FIND_BASE+72				*/	"\0Direction"
/*		24094	IDDC_FIND_BASE+94				*/	"\0&Replace..."
/*		24101	IDDC_REPLACE_BASE+IDOK			*/	"\0&Find Next"
/*		24102	IDDC_REPLACE_BASE+IDCANCEL		*/	"\0Close"
/*		24124	IDDC_REPLACE_BASE+24			*/	"\0&Replace"
/*		24125	IDDC_REPLACE_BASE+25			*/	"\0Replace &All"
/*		24126	IDDC_REPLACE_BASE+26			*/	"\0F&ull Replace"
/*		24602	IDDC_PAGE_SETUP_BASE+2			*/	"\0&Left:"
/*		24603	IDDC_PAGE_SETUP_BASE+3			*/	"\0&Right:"
/*		24604	IDDC_PAGE_SETUP_BASE+4			*/	"\0&Top:"
/*		24605	IDDC_PAGE_SETUP_BASE+5			*/	"\0&Bottom:"
/*		24675	IDDC_PAGE_SETUP_BASE+75			*/	"\0Margins"
"\0\0\0"
/*		25101	IDDC_INSERT_BASE+IDOK			*/	"\0&Insert"
/*		25102	IDDC_INSERT_BASE+IDCANCEL		*/	"\0Close"
/*		25310	IDDC_SETTINGS_GENERAL_BASE+IDC_CHECK_QUICKEXIT%100	*/	"\0Close " VI_NAME " with the &Esc key"
/*		25311	IDDC_SETTINGS_GENERAL_BASE+IDC_CHECK_SAVEWINDOWPLACEMENT%100	*/	"\0Remember the window's &position and size"
/*		25313	IDDC_SETTINGS_GENERAL_BASE+IDC_BUTTON_BROWSE%100	*/	"\0&Browse..."
/*		25338	IDDC_SETTINGS_GENERAL_BASE+IDC_CHECK_SAVEMENUSETTINGS%100	*/	"\0Remember the &options on the View and Tools menus"
/*		25342	IDDC_SETTINGS_GENERAL_BASE+IDC_CAPTION_DIR%100	*/	"\0Show the &folder in the title bar"
/*		25347	IDDC_SETTINGS_GENERAL_BASE+IDC_STICKY_WINDOW%100	*/	"\0Use a fi&xed window position:"
/*		25348	IDDC_SETTINGS_GENERAL_BASE+IDC_BUTTON_STICK%100	*/	"\0Sa&ve Current Position"
/*		25358	IDDC_SETTINGS_GENERAL_BASE+IDC_FAVES%100	*/	"\0Show the F&avorites menu"
/*		25360	IDDC_SETTINGS_GENERAL_BASE+IDC_READONLY_MENU%100	*/	"\0Show &Read-Only on the File menu"
/*		25386	IDDC_SETTINGS_GENERAL_BASE+IDC_RADIO_LANG_DEFAULT%100	*/	"\0&Default (English)"
/*		25387	IDDC_SETTINGS_GENERAL_BASE+IDC_RADIO_LANG_PLUGIN%100	*/	"\0&Language plugin:"
/*		25418	IDDC_SETTINGS_APPEARANCE_BASE+IDC_FONT_PRIMARY%100	*/	"\0S&ystem fixed width"
/*		25419	IDDC_SETTINGS_APPEARANCE_BASE+IDC_FONT_SECONDARY%100	*/	"\0ANSI fi&xed width"
/*		25420	IDDC_SETTINGS_APPEARANCE_BASE+IDC_FONT_PRIMARY_2%100	*/	"\0&Custom:"
/*		25421	IDDC_SETTINGS_APPEARANCE_BASE+IDC_FONT_SECONDARY_2%100	*/	"\0Cust&om:"
/*		25423	IDDC_SETTINGS_APPEARANCE_BASE+IDC_BTN_FONT1%100	*/	"\0Font &1"
/*		25424	IDDC_SETTINGS_APPEARANCE_BASE+IDC_BTN_FONT2%100	*/	"\0Font &2"
/*		25425	IDDC_SETTINGS_APPEARANCE_BASE+IDC_THEME_SYSTEM%100	*/	"\0Follow &Windows"
/*		25426	IDDC_SETTINGS_APPEARANCE_BASE+IDC_THEME_LIGHT%100	*/	"\0&Light"
/*		25427	IDDC_SETTINGS_APPEARANCE_BASE+IDC_THEME_DARK%100	*/	"\0&Dark"
/*		25449	IDDC_SETTINGS_APPEARANCE_BASE+IDC_SECONDARY_PRINT_FONT%100	*/	"\0Use for &printing"
/*		25450	IDDC_SETTINGS_APPEARANCE_BASE+IDC_SYSTEM_COLOURS%100	*/	"\0&Use system colors"
/*		25453	IDDC_SETTINGS_APPEARANCE_BASE+IDC_SYSTEM_COLOURS2%100	*/	"\0Us&e system colors"
/*		25456	IDDC_SETTINGS_APPEARANCE_BASE+IDC_STAT_WIND%100	*/	"\0Background:"
/*		25457	IDDC_SETTINGS_APPEARANCE_BASE+IDC_STAT_FONT%100	*/	"\0Text:"
/*		25458	IDDC_SETTINGS_APPEARANCE_BASE+IDC_STAT_WIND2%100	*/	"\0Background:"
/*		25459	IDDC_SETTINGS_APPEARANCE_BASE+IDC_STAT_FONT2%100	*/	"\0Text:"
/*		25462	IDDC_SETTINGS_APPEARANCE_BASE+IDC_SHOW_SCROLLBARS%100	*/	"\0Always show scroll&bars"
/*		25467	IDDC_SETTINGS_APPEARANCE_BASE+IDC_DIGITGRP%100	*/	"\0Use digit &grouping"
/*		25481	IDDC_SETTINGS_APPEARANCE_BASE+IDC_STAT_TRANS%100	*/	"\0&Transparency:"
/*		25534	IDDC_SETTINGS_EDITING_BASE+IDC_AUTO_INDENT%100	*/	"\0A&uto-indent new lines"
/*		25535	IDDC_SETTINGS_EDITING_BASE+IDC_INSERT_SPACES%100	*/	"\0Insert tabs as &spaces"
/*		25553	IDDC_SETTINGS_EDITING_BASE+IDC_SMARTHOME%100	*/	"\0Smart &Home key"
/*		25555	IDDC_SETTINGS_EDITING_BASE+IDC_UNDO_PROMPT%100	*/	"\0&Warn before emptying the undo buffer"
/*		25568	IDDC_SETTINGS_EDITING_BASE+IDC_LINK_DC%100	*/	"\0Open hyperlinks with a &double-click"
/*		25570	IDDC_SETTINGS_EDITING_BASE+IDC_CONTEXT_CURSOR%100	*/	"\0&Right-click moves the cursor"
/*		25651	IDDC_SETTINGS_INSERT_BASE+IDC_INSERT_TIME%100	*/	"\0Include the &time with the date (F6, F7)"
/*		25733	IDDC_SETTINGS_FIND_BASE+IDC_FIND_AUTO_WRAP%100	*/	"\0&Wrap around without asking"
/*		25746	IDDC_SETTINGS_FIND_BASE+IDC_CURRENT_FIND_FONT%100	*/	"\0Use the editor's &font"
/*		25750	IDDC_SETTINGS_FIND_BASE+IDC_SHOW_GOTO_OFFSET%100	*/	"\0Show the &Offset box"
/*		25757	IDDC_SETTINGS_FIND_BASE+IDC_SAVE_HISTORY%100	*/	"\0&Remember search history"
/*		25761	IDDC_SETTINGS_FIND_BASE+IDC_FIND_SELECT%100	*/	"\0&Start with the word at the cursor"
/*		25772	IDDC_SETTINGS_FIND_BASE+IDC_BUTTON_CLEAR_FIND%100	*/	"\0&Clear History..."
/*		25841	IDDC_SETTINGS_FILES_BASE+IDC_CHECK_SAVEDIRECTORY%100	*/	"\0Remember the last &folder"
/*		25842	IDDC_SETTINGS_FILES_BASE+IDC_RECENT%100	*/	"\0Show Recent on the &menu bar"
/*		25852	IDDC_SETTINGS_FILES_BASE+IDC_WARNING_PROMPTS%100	*/	"\0&Warn about large text, binary files, and mixed line endings"
/*		25854	IDDC_SETTINGS_FILES_BASE+IDC_AUTO_SAVE_EXTENSIONS%100	*/	"\0&Add a file name extension when saving"
/*		25873	IDDC_SETTINGS_FILES_BASE+IDC_BUTTON_CLEAR_RECENT%100	*/	"\0&Clear Recent Files..."
/*		25874	IDDC_SETTINGS_FILES_BASE+IDC_BUTTON_FORMAT%100	*/	"\0Set &Default File Format...  "
/*		25893	IDDC_SETTINGS_FILES_BASE+IDC_KEEP_RECOVERY%100	*/	"\0&Keep unsaved text to recover after a crash"
/*		25913	IDDC_SETTINGS_VIEWERS_BASE+IDC_BUTTON_BROWSE%100	*/	"\0&Browse..."
/*		25915	IDDC_SETTINGS_VIEWERS_BASE+IDC_BUTTON_BROWSE2%100	*/	"\0Br&owse..."
/*		25916	IDDC_SETTINGS_VIEWERS_BASE+IDC_CHECK_LAUNCH_CLOSE%100	*/	"\0E&xit " VI_NAME " after launching the viewer"
/*		25930	IDDC_SETTINGS_VIEWERS_BASE+IDC_LAUNCH_SAVE0%100	*/	"\0Prompt to sa&ve changes"
/*		25931	IDDC_SETTINGS_VIEWERS_BASE+IDC_LAUNCH_SAVE1%100	*/	"\0Automatica&lly save changes"
/*		25932	IDDC_SETTINGS_VIEWERS_BASE+IDC_LAUNCH_SAVE2%100	*/	"\0&Discard changes"
/*		31301	IDDP_ABORT_PRINT_BASE+1			*/	"\0Now printing"
/*		31400	IDDP_GOTO_BASE+0				*/	"\0&Line #:"
/*		34109	IDDP_REPLACE_BASE+9				*/	"\0Replace all in"
/*		35001	IDDP_ABOUT_PLUGIN_BASE+1		*/	"\0Language:"
/*		35003	IDDP_ABOUT_PLUGIN_BASE+3		*/	"\0Release:"
/*		35005	IDDP_ABOUT_PLUGIN_BASE+5		*/	"\0Translator:"
/*		35007	IDDP_ABOUT_PLUGIN_BASE+7		*/	"\0Contact:"
/*		35100	IDDP_INSERT_BASE+0				*/	"\0&Text:"
/*		35103	IDDP_INSERT_BASE+3				*/	"\0&Repeat:"
/*		35105	IDDP_INSERT_BASE+5				*/	"\0time(s)"
/*		35300	IDDP_SETTINGS_GENERAL_BASE+0	*/	"\0Window"
/*		35306	IDDP_SETTINGS_GENERAL_BASE+6	*/	"\0Menus"
/*		35310	IDDP_SETTINGS_GENERAL_BASE+10	*/	"\0Language for menus, dialogs, and messages"
/*		35400	IDDP_SETTINGS_APPEARANCE_BASE+0	*/	"\0Theme"
/*		35404	IDDP_SETTINGS_APPEARANCE_BASE+4	*/	"\0Primary font"
/*		35413	IDDP_SETTINGS_APPEARANCE_BASE+13	*/	"\0Secondary font"
/*		35423	IDDP_SETTINGS_APPEARANCE_BASE+23	*/	"\0Window"
/*		35424	IDDP_SETTINGS_APPEARANCE_BASE+24	*/	"\0&Selection margin:"
/*		35426	IDDP_SETTINGS_APPEARANCE_BASE+26	*/	"\0pixels"
/*		35429	IDDP_SETTINGS_APPEARANCE_BASE+29	*/	"\0%"
/*		35500	IDDP_SETTINGS_EDITING_BASE+0	*/	"\0Tabs and indents"
/*		35501	IDDP_SETTINGS_EDITING_BASE+1	*/	"\0&Tab size:"
/*		35506	IDDP_SETTINGS_EDITING_BASE+6	*/	"\0Mouse"
/*		35509	IDDP_SETTINGS_EDITING_BASE+9	*/	"\0Undo"
/*		35600	IDDP_SETTINGS_INSERT_BASE+0	*/	"\0Quick buffers"
/*		35601	IDDP_SETTINGS_INSERT_BASE+1	*/	"\0Select text and press Alt+Shift+number to put it in a buffer. Press Alt+number to insert the buffer's text."
/*		35622	IDDP_SETTINGS_INSERT_BASE+22	*/	"\0Quote and date"
/*		35623	IDDP_SETTINGS_INSERT_BASE+23	*/	"\0&Quote with:"
/*		35626	IDDP_SETTINGS_INSERT_BASE+26	*/	"\0Custom date (&F12):"
/*		35628	IDDP_SETTINGS_INSERT_BASE+28	*/	"\0Custom date (&Ctrl+F12):"
/*		35700	IDDP_SETTINGS_FIND_BASE+0	*/	"\0Find and Replace"
/*		35706	IDDP_SETTINGS_FIND_BASE+6	*/	"\0Go To"
/*		35800	IDDP_SETTINGS_FILES_BASE+0	*/	"\0Opening and saving"
/*		35806	IDDP_SETTINGS_FILES_BASE+6	*/	"\0Recent files"
/*		35807	IDDP_SETTINGS_FILES_BASE+7	*/	"\0Remember the &last"
/*		35809	IDDP_SETTINGS_FILES_BASE+9	*/	"\0files"
/*		35900	IDDP_SETTINGS_VIEWERS_BASE+0	*/	"\0Primary viewer (Ctrl+L)"
/*		35901	IDDP_SETTINGS_VIEWERS_BASE+1	*/	"\0&Program:"
/*		35904	IDDP_SETTINGS_VIEWERS_BASE+4	*/	"\0&Arguments:"
/*		35906	IDDP_SETTINGS_VIEWERS_BASE+6	*/	"\0Secondary viewer (Ctrl+J)"
/*		35907	IDDP_SETTINGS_VIEWERS_BASE+7	*/	"\0P&rogram:"
/*		35910	IDDP_SETTINGS_VIEWERS_BASE+10	*/	"\0Argu&ments:"
/*		35912	IDDP_SETTINGS_VIEWERS_BASE+12	*/	"\0When launching a viewer"
/*		40002	ID_HELP_ABOUT					*/	"\0&About..."
/*		40003	ID_MYFILE_OPEN					*/	"\0&Open...\tCtrl+O"
/*		40004	ID_MYFILE_EXIT					*/	"\0E&xit\tAlt+F4"
/*		40009	ID_MYFILE_SAVEAS				*/	"\0Save &As...\tCtrl+Shift+S"
/*		40011	ID_EDIT_WORDWRAP				*/	"\0&Word Wrap\tCtrl+W"
/*		40012	ID_MYFILE_NEW					*/	"\0&New\tCtrl+N"
/*		40013	ID_MYFILE_SAVE					*/	"\0&Save\tCtrl+S"
/*		40017	ID_FILE_LAUNCHVIEWER			*/	"\0Launch &Primary Viewer\tCtrl+L"
/*		40020	ID_VIEW_OPTIONS					*/	"\0&Settings...\tCtrl+,"
/*		40021	ID_DATE_TIME					*/	"\0&Short Format\tF6"
/*		40023	ID_FONT_PRIMARY					*/	"\0&Primary Font\tCtrl+R"
/*		40026	ID_FIND							*/	"\0&Find...\tCtrl+F"
/*		40027	ID_REPLACE						*/	"\0R&eplace...\tCtrl+H"
/*		40028	ID_FIND_NEXT					*/	"\0Find Ne&xt\tF3"
/*		40029	ID_MYEDIT_UNDO					*/	"\0&Undo\tCtrl+Z"
/*		40030	ID_MYEDIT_CUT					*/	"\0Cu&t\tCtrl+X"
/*		40031	ID_MYEDIT_COPY					*/	"\0&Copy\tCtrl+C"
/*		40032	ID_MYEDIT_PASTE					*/	"\0&Paste\tCtrl+V"
/*		40033	ID_MYEDIT_SELECTALL				*/	"\0Select &All\tCtrl+A"
/*		40035	ID_PRINT						*/	"\0&Print...\tCtrl+P"
/*		40036	ID_EDIT_SELECTWORD				*/	"\0&Select Word\tCtrl+Space"
/*		40037	ID_GOTOLINE						*/	"\0&Go To Line...\tCtrl+G"
/*		40038	ID_FIND_PREV					*/	"\0Find Pre&vious\tShift+F3"
/*		40039	ID_LFMT_DOS						*/	"\0&DOS (CR+LF)\tCtrl+1"
/*		40040	ID_LFMT_UNIX					*/	"\0&Unix (LF)\tCtrl+2"
/*		40041	ID_INDENT						*/	"\0&Indent\tTab"
/*		40043	ID_UNINDENT						*/	"\0&Unindent\tShift+Tab"
/*		40048	ID_LFMT_MAC						*/	"\0Old &Mac (CR)"
/*		40049	ID_LFMT_MIXED					*/	"\0Unmana&ged"
/*		40051	ID_LFMT_UNKNOWN					*/	"\0Line Endings:"
/*		40052	ID_ENC_UNKNOWN					*/	"\0Text Encoding:"
/*		40053	ID_RELOAD_CURRENT				*/	"\0&Refresh/Revert\tF5"
/*	R	40054	ID_MYEDIT_REDO					*/	"\0&Redo\tCtrl+Y"
/*		40055	ID_READONLY						*/	"\0R&ead-Only\tCtrl+E"
/*		40057	ID_SHOWSTATUS					*/	"\0Status &Bar\tCtrl+B"
/*		40058	ID_DATE_TIME_LONG				*/	"\0&Long Format\tF7"
/*		40059	ID_FIND_NEXT_WORD				*/	"\0Find Next &Word\tCtrl+F3"
/*		40062	ID_STRIPCHAR					*/	"\0S&trip First Character\tAlt+Z"
/*		40063	ID_MAKE_OEM						*/	"\0&OEM/DOS Encoding\tShift+F11"
/*		40064	ID_MAKE_ANSI					*/	"\0&ANSI/Windows Encoding\tCtrl+F11"
/*		40065	ID_COMMIT_WORDWRAP				*/	"\0Co&mmit Word Wrap\tCtrl+F9"
/*	R	40067	ID_SHOWHYPERLINKS				*/	"\0Hyperlin&ks\tCtrl+K"
/*		40071	ID_PAGESETUP					*/	"\0Page Se&tup..."
/*		40072	ID_MAKE_UPPER					*/	"\0&Uppercase\tAlt+U"
/*		40073	ID_MAKE_LOWER					*/	"\0&Lowercase\tAlt+L"
/*		40074	ID_STRIP_CR						*/	"\0Un&wrap Lines\tF9"
/*		40075	ID_SHOWTOOLBAR					*/	"\0&Toolbar\tCtrl+T"
/*		40078	ID_TABIFY						*/	"\0Ta&bified\tF8"
/*		40079	ID_UNTABIFY						*/	"\0U&ntabified\tCtrl+F8"
/*		40081	ID_NEW_INSTANCE					*/	"\0New &Window\tCtrl+I"
/*		40082	ID_ALWAYSONTOP					*/	"\0&Always On Top\tAlt+Home"
/*		40084	ID_STRIP_CR_SPACE				*/	"\0Unwrap Lines (w/ S&pace)\tAlt+F9"
/*		40087	ID_LAUNCH_ASSOCIATED_VIEWER		*/	"\0Launch &Default Viewer\tCtrl+Shift+D"
/*		40088	ID_STRIP_TRAILING_WS			*/	"\0&Strip Trailing Whitespace\tAlt+W"
/*		40089	ID_ENC_UTF16					*/	"\0Un&icode\tCtrl+3"
/*		40090	ID_ENC_UTF16BE					*/	"\0Unicode (&Big Endian)\tCtrl+4"
/*		40091	ID_MYEDIT_DELETE				*/	"\0&Delete"
/*		40092	ID_FAV_ADD						*/	"\0&Add to Favorites..."
/*		40093	ID_FAV_EDIT						*/	"\0&Edit Favorites"
/*		40094	ID_FAV_RELOAD					*/	"\0&Reload Favorites"
/*		40095	ID_QUOTE						*/	"\0&Quote\tAlt+Q"
/*		40096	ID_MAKE_INVERSE					*/	"\0&Inverted Case\tAlt+I"
/*		40097	ID_MAKE_SENTENCE				*/	"\0&Sentence Case\tAlt+S"
/*		40098	ID_MAKE_TITLE					*/	"\0&Title Case\tAlt+T"
/*		40099	ID_ESCAPE_NEWLINE				*/	"\0Newline"
/*		40100	ID_INSERT_FILE					*/	"\0&Insert File...\tAlt+D"
/*		40101	ID_ESCAPE_BACKSLASH				*/	"\0Backslash"
/*		40105	ID_LAUNCH_SECONDARY_VIEWER		*/	"\0Launch Se&condary Viewer\tCtrl+J"
/*		40109	ID_ENC_UTF8						*/	"\0UTF-&8\tCtrl+8"
/*		40110	ID_ESCAPE_TAB					*/	"\0Tab"
/*		40111	ID_ENC_ANSI						*/	"\0&ANSI\tCtrl+7"
/*		40112	ID_ENC_BIN						*/	"\0Bi&nary (Preserve NULLs)\tCtrl+5"
/*		40118	ID_ENC_CODEPAGE					*/	"\0Code Page %d"
/*		40119	ID_ENC_CUSTOM					*/	"\0Enter &Code Page...\tCtrl+9"
/*		40204	ID_DATE_TIME_CUSTOM				*/	"\0Custom Format &1\tF12"
/*		40205	ID_DATE_TIME_CUSTOM2			*/	"\0Custom Format &2\tCtrl+F12"
/*		40206	ID_PASTE_MUL					*/	"\0Paste Mu&ltiple...\tCtrl+Shift+V"
/*		40207	ID_INSERT_TEXT					*/	"\0Insert Text..."
/*		40208	ID_COPY_HEX						*/	"\0&Copy As Hex\tCtrl+Alt+C"
/*		40209	ID_PASTE_HEX					*/	"\0&Paste As Hex\tCtrl+Alt+V"
/*		40210	ID_CLEAR_CLIPBRD				*/	"\0Clear clipboard"
/*		40211	ID_ESCAPE_HEX					*/	"\0Hex Value"
/*		40212	ID_ESCAPE_DEC					*/	"\0Decimal Value"
/*		40213	ID_ESCAPE_OCT					*/	"\0Octal Value"
/*		40214	ID_ESCAPE_BIN					*/	"\0Binary Value"
/*		40215	ID_ESCAPE_HEXU					*/	"\0Hex Value (Unicode)"
/*		40216	ID_ESCAPE_HEXS					*/	"\0Hex String"
/*		40217	ID_ESCAPE_HEXSU					*/	"\0Hex String (Unicode)"
/*		40218	ID_ESCAPE_B64S					*/	"\0Base-64 String"
/*		40219	ID_ESCAPE_B64SU					*/	"\0Base-64 String (Unicode)"
/*		40220	ID_COPY_B64						*/	"\0Copy As B&ase-64\tCtrl+Alt+Shift+C"
/*		40221	ID_PASTE_B64					*/	"\0Paste As &Base-64\tCtrl+Alt+Shift+V"
/*		40223	ID_ESCAPE_ANY					*/	"\0Any 1 Character"
/*		40224	ID_ESCAPE_RAND					*/	"\0Random Character"
/*		40225	ID_ESCAPE_WILD0					*/	"\0Any 0+ Characters"
/*		40226	ID_ESCAPE_WILD1					*/	"\0Any 1+ Characters"
/*		40227	ID_ESCAPE_REP0					*/	"\0""0+ of Preceding Character"
/*		40228	ID_ESCAPE_REP1					*/	"\0""1+ of Preceding Character"
/*		40229	ID_SCROLLTO_SELA				*/	"\0Go To Selection"
/*		40230	ID_SCROLLTO_SELE				*/	"\0Go To Caret"
/*		40231	ID_SHOWLINENUMBERS				*/	"\0&Line Numbers"
/*		40232	ID_BOOKMARK_TOGGLE				*/	"\0&Toggle Bookmark\tCtrl+F2"
/*		40233	ID_BOOKMARK_NEXT				*/	"\0&Next Bookmark\tF2"
/*		40234	ID_BOOKMARK_PREV				*/	"\0&Previous Bookmark\tShift+F2"
/*		40235	ID_BOOKMARK_CLEAR				*/	"\0&Clear Bookmarks\tCtrl+Shift+F2"
/*		40236	ID_ZOOM_IN						*/	"\0Zoom &In\tCtrl+Plus"
/*		40237	ID_ZOOM_OUT						*/	"\0Zoom &Out\tCtrl+Minus"
/*		40238	ID_ZOOM_RESET					*/	"\0Restore Default &Zoom\tCtrl+0"
/*		40239	ID_ESCAPE_ENABLE				*/	"\0Use Escape Sequences"
/*		40240	ID_LINES_DUPLICATE				*/	"\0&Duplicate Lines\tCtrl+D"
/*		40241	ID_LINES_UP						*/	"\0&Move Lines Up\tAlt+Up"
/*		40242	ID_LINES_DOWN					*/	"\0Move Lines Dow&n\tAlt+Down"
/*		40243	ID_LINES_SORT					*/	"\0S&ort Lines"
/*		40244	ID_LINES_UNIQUE					*/	"\0&Remove Duplicate Lines"
/*		40245	ID_FILE_LOCATION				*/	"\0Open File &Location"
/*		40246	ID_FILE_COPYPATH				*/	"\0&Copy Path"
/*		40247	ID_LINES_DELETE					*/	"\0Delete &Line\tShift+Del"
/*		40248	ID_GOTO_CLOSING					*/	"\0Go To Closing Bracket\tCtrl+]"
/*		40249	ID_GOTO_OPENING					*/	"\0Go To Opening Bracket\tCtrl+["
/*		40250	ID_TAIL							*/	"\0Tail (Follow File En&d)"
/*		41110	IDM_FILE						*/	"\0&File"
/*		41112	IDM_FILE_FORMAT					*/	"\0F&ile Format"
/*		41113	IDM_FILE_RECENT					*/	"\0Recent &Files"
/*		41120	IDM_EDIT						*/	"\0&Edit"
/*		41121	IDM_EDIT_ENCODED				*/	"\0E&ncoded text"
/*		41122	IDM_EDIT_BLOCK					*/	"\0&Block"
/*		41123	IDM_EDIT_CONVERT				*/	"\0C&onvert Selected"
/*		41124	IDM_EDIT_DATE					*/	"\0Insert &Date/Time"
/*		41125	IDM_EDIT_BOOKMARKS				*/	"\0Boo&kmarks"
/*		41130	IDM_FAVORITES					*/	"\0Fa&vorites"
/*		41150	IDM_HELP						*/	"\0&Help"
/*		41160	IDM_VIEW						*/	"\0&View"
/*		41170	IDM_TOOLS						*/	"\0T&ools"
/*		41211	IDM_POPUP_BASE+11				*/	"\0&Make"
/*		41212	IDM_POPUP_BASE+12				*/	"\0&Insert Date"
/*		44200	ID_TRANSPARENT					*/	"\0T&ransparent Mode"
"";
/* Excel:
	Import:	\n->\n/*\t		(~A->\t~A)		~A\t->		~B\t->\t\t\t*\/\t"\\0		\n->"\n		`->		(*\/->\t*\/)	(\t*\/->*\/)
	Export:
*/
static WORD stringsidx[] = {0,0,0,0,0,0,2,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,1,1,1,2,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,1,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,6,2,13,70,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,190,0,47,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,2,0,0,79,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,2,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,69,0,243,0,10,1,21,2,0,1,1,0,29,1,7,0,0,0,0,0,0,447,0,4,3,0,0,0,0,0,0,0,0,0,479,0,7,0,39,0,18,1,0,5,21882,0,24,28,0,14,21,6,0,21,0,0,475,0,0,0,69,0,0,0,422,0,207,0,1,24,3,4,0,9,1,25,0,30,0,0,0,1,0,0,0,0,21,0,2,2,0,0,0,2,4,13,52,0,17,1,12,1,80,81,12,3,6,3,10,68,0,9,1,18,0,18,19,1,0,13,0,0,5368,98,2708,891,1,1,1,92,2,1,194,5,3,89,3,8,9,0,1,2,70,0,4,2,90,0,20,0,2,1,71,5,93,5,0,1,90,0,2,1,0,2,1,4089,0,0,4,1,0,0,3,2,0,1,2,0,0,0,0,0,0,0,1,0,0,0,0,0,0,1,4,0,1,0,0,0,0,1,0,0,2,0,0,0,1,3,0,0,0,0,2,0,1,0,1,2,0,0,0,0,0,0,0,0,0,0,0,0,0,0,3,3,0,0,0,5,0,84,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,859,1,0,6,0,0,0,0,0,4,19,9,9,40,0,2987};

static LPTSTR pstrings = NULL;
static WORD *pstringsidx = NULL, *pstringsofs = NULL;




BOOL EncodeWithEscapeSeqs(TCHAR* szText) {                     
	TCHAR szStore[MAX(MAXMACRO,MAXSTRING)];
	INT i,j;
	for (i = 0, j = 0; i < MAXMACRO && szText[i]; ++i) {
		switch (szText[i]) {
		case _T('\n'):
			break;
		case _T('\r'):
			szStore[j++] = _T('\\');
			szStore[j++] = _T('n');
			break;
		case _T('\t'):
			szStore[j++] = _T('\\');
			szStore[j++] = _T('t');
			break;
		case _T('\\'):
			szStore[j++] = _T('\\');
			szStore[j++] = _T('\\');
			break;
		default:
			szStore[j++] = szText[i];
		}
		if (j >= MAXMACRO - 1) {
			return FALSE;
		}
	}
	szStore[j] = _T('\0');
	StringCchCopy(szText, MAXMACRO, szStore);
	return TRUE;
}

BOOL ParseForEscapeSeqs(LPTSTR buf, LPBYTE* specials, LPCTSTR errContext) {
	LPTSTR op = buf, bout, end, szErr, szErr2, szErr3, dbuf = NULL;
	INT l, m, base = 0, mul = 3, uni = 0, str, expl = 0, dbufalloc = 0, spi = 0;
	DWORD p = 0;
	WORD enc = (nFormat >> 31 ? FC_ENC_CODEPAGE : (WORD)nFormat);
#ifdef UNICODE
	const TCHAR spsub[] = {_T('\x332'), _T('\xFFFD'), _T('\xD7'), _T('\x2014'), _T('\x2026'), _T('\xFFFC')};
#endif

	if (!SCNUL(buf)[0]) return TRUE;
	if (specials) FREE(*specials);
	for (bout = buf; *buf; buf++, base = uni = expl = spi = 0, p++) {
		if (*buf == _T('\\')) {
			switch(*++buf){
			case _T('n'):
				*bout++ = _T('\r');
				continue;
			case _T('R'): *bout++ = _T('\r'); continue;
			case _T('N'): *bout++ = _T('\n'); continue;
			case _T('t'): *bout++ = _T('\t'); continue;
			case _T('a'): *bout++ = _T('\a'); continue;
			case _T('e'): *bout++ = _T('\x1e'); continue;
			case _T('f'): *bout++ = _T('\f'); continue;
			case _T('v'): *bout++ = _T('\v'); continue;
			case _T('_'): if (!spi) spi = 1;
			case _T('?'): if (!spi) spi = 2;
			case _T('*'): if (!spi) spi = 3;
			case _T('-'): if (!spi) spi = 4;
			case _T('+'): if (!spi) spi = 5;
			case _T('$'): if (!spi) spi = 6;
				if (specials) {
					if (!*specials) *specials = (LPBYTE)HeapAlloc(globalHeap, HEAP_ZERO_MEMORY, lstrlen(op)+1);
					(*specials)[p] = spi;
				}
				if (spi == 6){
#ifdef UNICODE
					if (enc == FC_ENC_UTF16 || enc == FC_ENC_UTF16BE)
						*bout++ = RAND()%0xffe0+0x20;
					else
#endif
						*bout++ = RAND()%0x60+0x20;
					continue;
				}
#ifdef UNICODE
				*bout++ = spsub[spi-1];
				continue;
#endif
				break;
			case _T('U'):
			case _T('u'): uni = 1; 
			case _T('X'):
			case _T('x'): if (!base) { base = 16; mul = 2; } if (!uni) uni = 2;
			case _T('W'):
			case _T('w'): if (!uni) uni = 1;
			case _T('S'): 
			case _T('s'): if (!base) { base = 64; mul = 4; }
			case _T('B'):
			case _T('b'): if (!base) { base = 2; mul = 8; }
			case _T('D'):
			case _T('d'): if (!base) base = 10;
			case _T('O'):
			case _T('o'): buf++; expl = 1;
			default:	  if (!base) base = 8;
				str = (expl && (*(buf-1) & _T('_')) == *(buf-1));
				end = buf;
				if (uni == 1) mul *= 2;
				if (sizeof(TCHAR) >= 2 && uni != 1) {
					if (!dbufalloc) {
						dbuf = (LPTSTR)HeapAlloc(globalHeap, 0, (MAXFIND + 2) * sizeof(TCHAR));
						dbufalloc = 1;
					}
				} else
					dbuf = bout;
				l = DecodeBase(base, buf, (LPBYTE)dbuf, str ? -1 : mul, 1, str && base != 64 ? 0 : 1, FALSE, &end);
				if (l > 0) {
					m = l;
					if (sizeof(TCHAR) >= 2 && uni == 1){
						while (m % sizeof(TCHAR))
							*((LPBYTE)(dbuf)+(m++)) = 0;
						m /= sizeof(TCHAR);
					}
					buf = end;
					if (str && *buf && *buf != '\\') 
						l = -1;
#ifdef UNICODE
					else if (sizeof(TCHAR) >= 2 && uni != 1 && !(m = MultiByteToWideChar(CP_ACP, 0, (LPCSTR)dbuf, m, bout, m * sizeof(TCHAR))))
						l = -3;
#endif
					else if (str && uni == 1 && l % sizeof(TCHAR))
						l = -2;
#ifdef UNICODE
					else if (uni == 1 && l >= 2 && enc != FC_ENC_UTF16BE)
						ReverseBytes((LPBYTE)bout, l * 2);
#endif
					if (!str) buf--;
				} else if (l == -2 && str && *end && *end != '\\') l = -1;
				if (l > 0) {
					p += m - 1;
#ifdef UNICODE
					for (; m; m--, bout++) {
						if (*bout == _T('\0'))
							*bout = _T('\x2400');
					}
#else
					bout += m;
#endif
					// A base string ends at the terminator or at the next escape's backslash: step back
					// so the loop's buf++ lands on it. (At a backslash, that escape was skipped.)
					if (str) buf--;
					continue;
				}
				if (l == 0 && !expl) break;
				if (!errContext) return FALSE;
				szErr2 = (LPTSTR)HeapAlloc(globalHeap, 0, (MAXSTRING * 2 + 32) * sizeof(TCHAR));
				szErr3 = szErr2 + MAXSTRING * 2;
				StringCchCopy(szErr3, 32, errContext);
				switch(l) {
					case 0: szErr = (LPTSTR)GetString(IDS_ESCAPE_EXPECTED); break;
					case -1: szErr = (LPTSTR)GetString(IDS_ESCAPE_BADCHARS); break;
					case -2: szErr = (LPTSTR)GetString(IDS_ESCAPE_BADALIGN); break;
					case -3: szErr = (LPTSTR)GetString(IDS_UNICODE_CONV_ERROR); break;
					default: szErr = (LPTSTR)GetString(IDS_ERROR); break;
				}
				StringCchPrintf(szErr2, MAXSTRING, szErr, base, mul);
				szErr = szErr2 + MAXSTRING;
				StringCchPrintf(szErr, MAXSTRING, GetString(IDS_ESCAPE_ERROR), szErr2, szErr3);
				StringCchCat(szErr, MAXSTRING, _T("\n'"));
				StringCchCopyN(szErr3, 32, &op[MAX(0, end-op-15)], MIN(end-op, 15));
				StringCchCat(szErr, MAXSTRING, szErr3);
				StringCchCat(szErr, MAXSTRING, _T(" *** "));
				StringCchCopyN(szErr3, 32, end, 15);
				StringCchCat(szErr, MAXSTRING, szErr3);
				StringCchCat(szErr, MAXSTRING, _T("'"));
				ERROROUT(szErr);
				FREE(szErr2);
				if (dbufalloc) FREE(dbuf);
				return FALSE;
			}
		}
		if (*buf)	*bout++ = *buf;
		else		*buf--;
	}
	*bout = _T('\0');
	if (dbufalloc) FREE(dbuf);
	return TRUE;
	// abcdefghijklmnopqrstuvwxyz _?*-+$
	// xM Mxx       XM  XMxMxMM  M123456
}






BOOL LoadLng(LPTSTR filename, LPTSTR* str, WORD** stridx, WORD** strofs){
	LPTSTR os, ds, np = NULL;
	TCHAR c, pc = _T(' '), err[MAXSTRING];
	LONG st, l, ct=0, smax=ARRLEN(stringsidx), lin=1;
	FREE(*str);
	FREE(*stridx);
	FREE(*strofs);
	if (!LoadFile(filename, FALSE, FALSE, FALSE, 0, str) || !*str || !**str) return FALSE;
	*stridx = (WORD*)HeapAlloc(globalHeap, HEAP_ZERO_MEMORY, smax * sizeof(WORD));
	*strofs = (WORD*)HeapAlloc(globalHeap, HEAP_ZERO_MEMORY, smax * sizeof(WORD));
	for (st=0, os=ds=*str; *os && ct < smax; os++, pc=c) {
		if (st == 9) {
			StringCchPrintf(err, ARRLEN(err), GetString(IDS_LOADLNG_ERROR), FormatNumber(lin, options.bDigitGrp, 0));
			ERROROUT(err);
			return FALSE;
		}
		if ((c = *os) == _T('\r') || c == _T('\n')) {
			if (pc == c || (pc != _T('\r') && pc != _T('\n'))) lin++;
			if (st == 4) {
				*ds++ = 0;
				ct++;
				if (!ParseForEscapeSeqs(np, NULL, _T(""))) { st = 9; continue; }
				ds = np+lstrlen(np)+1;
				//if ((*stridx)[ct++] == upto) break;
			}
			st = 0;
			continue;
		}
		switch(st){
			case 0:
				if (c == _T('\t') || c == _T(' ')) continue;
				else if (c == _T('#') || c == _T('/')) { st = 1; continue; }
				else if (c >= _T('0') && c <= _T('9')) { np = os; st = 2; continue; }
				st = 9;
				break;
			case 2:
				if (c >= _T('0') && c <= _T('9')) continue;
				st = 3;
				l = _ttol(np);
				if (l <= 0 || l >= 0xffff) {
					st = 9; break;
				}
				(*stridx)[ct] = (WORD)l;
				if ((l = (LONG)(ds-*str)) > 0xffff) { st = 9; break; }
				(*strofs)[ct] = (WORD)l;
				os--;
				continue;
			case 3:
				if (c == _T('\t') || c == _T(' ')) continue;
				np = ds;
				st = 4;
				os--;
				continue;
			case 4:
				if (c == _T('`')) continue;
				*ds++ = *os;
				continue;
		}
	}
	for ( ; ct < smax; (*stridx)[ct++] = 0xffff) ;
	return TRUE;
}

BOOL HaveLanguagePlugin(){
	return pstringsidx || (hinstLang && hinstThis != hinstLang);
}
void UnloadLanguagePlugin(){
	FREE(pstrings);
	FREE(pstringsidx);
	FREE(pstringsofs);
	if (hinstLang && hinstLang != hinstThis)
		FreeLibrary(hinstLang);
	hinstLang = NULL;
}
/**
 * Load and verify a language plugin.
 *
 * @param szPlugin Path to language plugin. 
 */
BOOL LoadAndVerifyLanguagePlugin(LPCTSTR szPlugin, BOOL checkver, HINSTANCE* hinstTemp){
	TCHAR plugVer[16] = {0}, szErr[MAXSTRING];
	LPCTSTR thisVer, pplugVer = (LPCTSTR)plugVer;
	LPTSTR pstr = NULL;
	WORD dlen = ARRLEN(stringsidx), *pstridx = NULL, *pstrofs = NULL;
	BOOL dll;
	if (dll = (szPlugin[lstrlen(szPlugin)-1] == _T('l')))
		*hinstTemp = LoadLibrary(szPlugin);
	else
		*hinstTemp = (HINSTANCE)(INT_PTR)LoadLng((LPTSTR)szPlugin, &pstr, &pstridx, &pstrofs);
	if (!*hinstTemp) {
		if (!dll) { FREE(pstr); FREE(pstridx); }
		ERROROUT(GetString(IDS_INVALID_PLUGIN_ERROR));
		return FALSE;
	}
	if (dll)
		LoadString(*hinstTemp, IDS_VERSION_SYNCH, plugVer, 16);
	else
		pplugVer = GetStringEx(IDS_VERSION_SYNCH, dlen, NULL, pstridx, pstrofs, pstr, &dlen, NULL);
	if (!pplugVer || !*pplugVer) {
		if (!dll) { FREE(pstr); FREE(pstridx); }
		else FreeLibrary(*hinstTemp);
		ERROROUT(GetString(IDS_BAD_STRING_PLUGIN_ERROR));
		return FALSE;
	}
	if (checkver && !g_bDisablePluginVersionChecking && lstrcmpi((thisVer = GetString(IDS_VERSION_SYNCH)), pplugVer) != 0) {
		StringCchPrintf(szErr, ARRLEN(szErr), GetString(IDS_PLUGIN_MISMATCH_ERROR), plugVer, thisVer);
		ERROROUT(szErr);
	}
	if (!dll) {
		*hinstTemp = 0;
		if (!checkver) {
			UnloadLanguagePlugin();
			pstrings = pstr;
			pstringsofs = pstrofs;
			pstringsidx = pstridx;
		}
	} else if (checkver) FreeLibrary(*hinstTemp);
	return TRUE;
}

/**
 * Find and load a language plugin.
 *
 * @note Plugin's path is stored in options.szLangPlugin.
 * @note Default to english if unable to load a plugin.
 */
void FindAndLoadLanguagePlugin(void) {
	WIN32_FIND_DATA FileData;
	HANDLE hSearch;
	HINSTANCE hinstTemp;
	UnloadLanguagePlugin();
	if (!SCNUL(options.szLangPlugin)[0])
		return;
	hSearch = FindFirstFile(options.szLangPlugin, &FileData);
	if (hSearch == INVALID_HANDLE_VALUE) {
		ERROROUT(GetString(IDS_PLUGIN_ERRFIND));
		goto badplugin;
	} else
		FindClose(hSearch);
	if (LoadAndVerifyLanguagePlugin(options.szLangPlugin, FALSE, &hinstTemp)) {
		if (hinstTemp) hinstLang = hinstTemp;
		return;
	}
badplugin:
	ERROROUT(GetString(IDS_PLUGIN_ERR));
}



#ifdef _DEBUG
/*void _printids(){
	LPTSTR buf=NULL;
	TCHAR s[16];
	LONG i, l;
	SSTRCPYA(buf, _T(" "), 1024*1024);
	for (i=l=0; i <   ; i++){
		StringCchPrintf(s, ARRLEN(s), _T("\n%d"),  );
		StringCchCopy(buf+l, 1024*1024+1-l, s);
		l += lstrlen(s);
	}
	DUMP(buf, 1024*1024, NULL);
}*/
#endif

LPTSTR AlterMenuAccelText(LPCTSTR src, LPCTSTR tgt, LPTSTR buf, DWORD cch){
	BOOL dif=FALSE;
	LPTSTR pch;
	if (src != buf) StringCchCopy(buf, cch, src);
	pch = lstrchr(buf, _T('\t'));
	if (pch) { *pch = '\0'; dif = TRUE; }
	if (tgt && *tgt) pch = lstrchr(tgt, _T('\t'));
	if (pch) { StringCchCat(buf, cch, pch); dif = TRUE; }
	if (dif) return buf;
	return (LPTSTR)src;
}


LPCTSTR GetStringEx(WORD uID, WORD total, const LPSTR dict, WORD* dictidx, WORD* dictofs, LPTSTR dictcache, WORD* ofspop, LPCTSTR def){
	WORD i, j, idx;
	LPSTR sp;
	LPTSTR cp;
	if (dictidx[0]>=dictidx[1])
		ExpandDifMap(dictidx, sizeof(*dictidx), total);
	for (i=0, j=total, idx=total/2; i<j; idx = ((j-i)/2)+i){
		if (dictidx[idx] > uID)
			j = idx; 
		else if (dictidx[idx] < uID)
			i = idx+1;
		else break;
	}
	if (i >= j) return def;
	while(1) {
		for (i = *ofspop, j = dictofs[i], sp = dict+j, cp = dictcache+j; i <= idx; i++) {
			for (j=1; *sp; j++)
				*cp++ = (BYTE)*sp++;
			*cp++ = *sp++;
			if (i+1 < total) dictofs[i+1] = dictofs[i] + j;
		}
		*ofspop = MAX(*ofspop, idx+1);
		if (dict && *(dict + dictofs[idx]) && (BYTE)*(dict + dictofs[idx]) < ' ' && !*(dict + dictofs[idx] + 1)){
			idx += *(dict + dictofs[idx]);
			continue;
		}
		return dictcache + dictofs[idx];
	}
}

LPCTSTR GetString(WORD uID) {
	static WORD l = ARRLEN(stringsidx), ofs[ARRLEN(stringsidx)] = {0}, ofspop = 0;
	static TCHAR strcache[sizeof(strings)];
	static LPTSTR szRsrc = NULL;
	LPTSTR sz = NULL;
	if (hinstLang && hinstThis != hinstLang && uID > IDS_VERSION_SYNCH && (uID < NONLOCALIZED_BASE || uID > NONLOCALIZED_END) && LoadString(hinstLang, uID, (LPTSTR)&sz, 0)) {
		if (!szRsrc) szRsrc = (LPTSTR)HeapAlloc(globalHeap, 0, MAXSTRING * sizeof(TCHAR));
		LoadString(hinstLang, uID, szRsrc, MAXSTRING);
		return szRsrc;
	}
	if (pstringsidx && uID > IDS_VERSION_SYNCH && (uID < NONLOCALIZED_BASE || uID > NONLOCALIZED_END) && (sz = (LPTSTR)GetStringEx(uID, l, NULL, pstringsidx, pstringsofs, pstrings, &l, NULL)) && *sz) {
		if (uID < IDC_BASE) return sz;
		if (!szRsrc) szRsrc = (LPTSTR)HeapAlloc(globalHeap, 0, MAXSTRING * sizeof(TCHAR));
		return AlterMenuAccelText(sz, GetStringEx(uID, l, (LPSTR)strings, stringsidx, ofs, strcache, &ofspop, _T("")), szRsrc, MAXSTRING);
	}
	return GetStringEx(uID, l, (LPSTR)strings, stringsidx, ofs, strcache, &ofspop, _T(""));
}


/**
 * Finds a submenu's name in a language plugin's menu. Plugins (.dll) are made for metapad 3.7, whose
 * submenus have no IDs: a submenu's ID is the number its position gives it there (IDM_, resource.h).
 * @param pm The plugin's menu, or one of its submenus.
 * @param id The submenu's ID.
 * @param pos The number of pm's first submenu.
 * @param depth What each submenu of pm adds to the number: 10 on the menu bar, 1 below it.
 * @param buf Receives the name.
 * @param cch buf's room, in characters.
 * @return Whether the plugin has the submenu.
 */
static BOOL GetPluginMenuName(HMENU pm, WORD id, WORD pos, WORD depth, LPTSTR buf, int cch) {
	HMENU psub;
	int i, ct;

	for (i = 0, ct = GetMenuItemCount(pm); i < ct; i++) {
		if (!(psub = GetSubMenu(pm, i)))
			continue;
		if (pos == id)
			return GetMenuString(pm, i, buf, cch, MF_BYPOSITION) > 0;
		if (GetPluginMenuName(psub, id, pos + depth/10, depth/10, buf, cch))
			return TRUE;
		pos += depth;
	}
	return FALSE;
}

/**
 * Gives a menu's items the names that their IDs have in the string table or in the language plugin.
 * @param m The menu.
 * @param pm The language plugin's (.dll) whole menu, where a command is found wherever it is, or NULL.
 * @param base The number of the whole menu's first submenu (see GetPluginMenuName).
 * @param pos The ID of m's first submenu, if it has none of its own.
 * @param depth What each submenu of m adds to pos.
 * @param tpbuf Room for MAXSTRING characters, if pm isn't NULL.
 */
static void LocalizeMenuItems(HMENU m, HMENU pm, WORD base, WORD pos, WORD depth, LPTSTR tpbuf) {
	MENUITEMINFO mio;
	LPCTSTR ts;
	TCHAR tbuf[2];
	WORD cmd;
	BOOL translated;
	int i, ct;

	mio.cbSize = sizeof(MENUITEMINFO);
	for (i = 0, ct = GetMenuItemCount(m); i < ct; i++) {
		tbuf[0] = _T('\0');
		mio.fMask = MIIM_STRING | MIIM_ID | MIIM_SUBMENU;
		mio.cch = ARRLEN(tbuf);
		mio.dwTypeData = tbuf;
		if (!GetMenuItemInfo(m, i, TRUE, &mio))
			continue;
		if (mio.hSubMenu) {
			cmd = (mio.wID > IDM_BASE && mio.wID < IDM_BASE + 1000) ? (WORD)mio.wID : pos;
			LocalizeMenuItems(mio.hSubMenu, pm, base, pos + depth/10, depth/10, tpbuf);
			pos += depth;
		} else
			cmd = mio.wID <= 0xffff ? (WORD)mio.wID : 0;	//0: a separator. Windows takes an item without text for one too.
		//An item with text of its own keeps it. One character below a space is the item's state.
		if (!cmd || tbuf[0] >= _T(' '))
			continue;
		ts = GetString(cmd);
		if (!*ts)
			continue;
		translated = pm && (mio.hSubMenu ? GetPluginMenuName(pm, cmd, base, 10, tpbuf, MAXSTRING) :
			GetMenuString(pm, cmd, tpbuf, MAXSTRING, MF_BYCOMMAND) > 0);
		mio.fMask = MIIM_FTYPE | MIIM_STRING | MIIM_STATE;
		mio.fType = MFT_STRING;
		mio.fState = tbuf[0] ? tbuf[0] : MFS_ENABLED;
		mio.dwTypeData = translated ? AlterMenuAccelText(tpbuf, ts, tpbuf, MAXSTRING) : (LPTSTR)ts;
		SetMenuItemInfo(m, i, TRUE, &mio);
	}
}

HMENU LocalizeMenu(WORD mID) {
	HMENU menu, pmenu = NULL;
	LPTSTR pbuf = NULL;
	WORD base = IDM_BASE+(mID-IDR_BASE)*100+10;
	if (!(menu = LoadMenu(hinstThis, MAKEINTRESOURCE(mID))))
		return menu;
	if (hinstLang && hinstThis != hinstLang && (pmenu = LoadMenu(hinstLang, MAKEINTRESOURCE(mID))))
		pbuf = (LPTSTR)HeapAlloc(globalHeap, 0, MAXSTRING * sizeof(TCHAR));
	LocalizeMenuItems(menu, pbuf ? pmenu : NULL, base, base, 10, pbuf);
	if (pmenu) {
		FREE(pbuf);
		DestroyMenu(pmenu);
	}
	return menu;
}


#define MAXDLGCONTROLS 48
typedef struct {
	WORD cct, gpos, cgpos[MAXDLGCONTROLS];
	HWND parent, ctl[MAXDLGCONTROLS];
	TCHAR tbuf[MAXSTRING];
} LDCList;
typedef struct {
	WORD dID, cnum;
	HWND parent;
	LDCList *plist;
} LDCState;

BOOL CALLBACK LocalizeDialogGather(HWND hwnd, LPARAM lParam){
	INT i;
	TCHAR tbuf[16];
	LDCList *list = (LDCList*)lParam;
	if (!list || GetParent(hwnd) != list->parent || list->cct >= MAXDLGCONTROLS) return TRUE;
	GetClassName(hwnd, tbuf, 16);
	if (!lstrcmpi(tbuf, WC_COMBOBOX) || !lstrcmpi(tbuf, WC_EDIT)) return TRUE;
	i = GetDlgCtrlID(hwnd);
	if (i < 0 || i == (WORD)IDC_STATIC) i = 0;
	else if (i < IDC_BASE) i+= IDC_BASE;
	GetWindowText(hwnd, tbuf, 2);
	if (*tbuf >= _T(' ')) {
		list->cgpos[list->cct] = i ? i : list->gpos;
		list->ctl[list->cct++] = hwnd;
	}
	if (!i) list->gpos++;
	return TRUE;
}
BOOL CALLBACK LocalizeDialogItems(HWND hwnd, LPARAM lParam){
	/* Escape string definitions (in .rc file):
		\1: Don't use IDDC_ string for this control (handles some conflicting IDs grandfathered in from 3.6-)
		\2: External lang. DLL handling - localize by-position if by-command localization failed - for controls which didn't have specific ID assigned in 3.6-
		\3: External lang. DLL handling - force localize by-position - for controls whose ID has changed since 3.6-
	*/
	INT i, j;
	LPCTSTR ts=NULL;
	TCHAR tbuf[16];
	LDCState *state = (LDCState*)lParam;
	if (!state || GetParent(hwnd) != state->parent) return TRUE;
	state->cnum++;
	GetClassName(hwnd, tbuf, 16);
	if (!lstrcmpi(tbuf, WC_COMBOBOX) || !lstrcmpi(tbuf, WC_EDIT)) return TRUE;
	i = GetDlgCtrlID(hwnd);
	if (i < 0 || i == (WORD)IDC_STATIC) i = 0;
	else if (i < IDC_BASE) i+= IDC_BASE;
	GetWindowText(hwnd, tbuf, 2);
	if (state->plist) {
		for (j = 0; i && j < state->plist->cct; j++) {
			if (state->plist->cgpos[j] == i)
				break;
		}
		if ((!i || (BYTE)*tbuf == 2 || (BYTE)*tbuf == 3) && (!i || j >= state->plist->cct)) {
			for (j = 0; j < state->plist->cct; j++) {
				if (((BYTE)*tbuf == 3 && state->plist->cgpos[j] != 0xffff) || state->plist->cgpos[j] == state->plist->gpos)
					break;
			}
			if ((BYTE)*tbuf != 3)
				state->plist->gpos++;
		} else if (*tbuf)
			state->plist->gpos++;
		if (j < state->plist->cct && state->plist->ctl[j]) {
			ts = state->plist->tbuf;
			GetWindowText(state->plist->ctl[j], (LPTSTR)ts, MAXSTRING);
			state->plist->ctl[j] = NULL;
			state->plist->cgpos[j] = 0xffff;
		}
	}
	if (*tbuf < _T(' ')) {
		if (ts && *ts >= _T(' ')) ;
		else if ((BYTE)*tbuf != 1 && (ts = GetString(IDDC_BASE + (state->dID%100)*100 + i%100)) && *ts) ;
		else if ((ts = GetString(IDDP_BASE + (state->dID%100)*100 + state->cnum-1)) && *ts) ;
		else if ((ts = GetString(i)) && *ts) ;
		if (ts && *ts) {
#ifdef UNICODE
			if (*ts == _T('\x200f'))
				SetWindowLongPtr(hwnd, GWL_EXSTYLE, GetWindowLongPtr(hwnd, GWL_EXSTYLE) | WS_EX_LAYOUTRTL);
#endif
			SetWindowText(hwnd, ts);
		}
	}
	return TRUE;
}

void LocalizeDialog(WORD dID, HWND dlg) {
	HWND pdlg = NULL;
	LPCTSTR ts = NULL;
	TCHAR tbuf[2];
	LDCState state = {0};
	state.dID = dID;
	state.parent = dlg;
	if (hinstLang && hinstLang != hinstThis && (pdlg = CreateDialog(hinstLang, MAKEINTRESOURCE(dID), dlg, NULL))) {
		state.plist = (LDCList*)HeapAlloc(globalHeap, HEAP_ZERO_MEMORY, sizeof(LDCList));
		state.plist->parent = pdlg;
		EnumChildWindows(pdlg, LocalizeDialogGather, (LPARAM)state.plist);
		state.plist->gpos = 0;
	}
	GetWindowText(dlg, tbuf, 2);
	if (*tbuf < _T(' ')) {
		if (pdlg && GetWindowText(pdlg, state.plist->tbuf, MAXSTRING) && *state.plist->tbuf >= _T(' ')) ts = state.plist->tbuf;
		else if ((ts = GetString(dID)) && *ts) ;
		else ts = GetString(STR_METAPAD);
		if (ts) SetWindowText(dlg, ts);
	}
	EnumChildWindows(dlg, LocalizeDialogItems, (LPARAM)&state);
	ApplyDialogFont(dlg);	//DPI-scaled, and kept so when the dialog moves to a monitor with another DPI
	FREE(state.plist);
	if (pdlg) DestroyWindow(pdlg);
}