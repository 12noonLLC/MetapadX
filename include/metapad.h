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

#ifndef METAPAD_H
#define METAPAD_H

#ifdef _DEBUG
#include <stdio.h>
#endif

#include <richedit.h>
#include <commdlg.h>
//The Rich Edit 4.1+ control (RICHEDIT50W), part of Windows. Loaded from System32 only.
#define STR_RICHDLL _T("msftedit.dll")
#ifndef UNICODE
extern long _ttol(const TCHAR*);
extern int _ttoi(const TCHAR*);
#endif
#ifdef UNICODE
#define lstrchr wcschr
#define lstrrchr wcsrchr
#define _CF_TEXT CF_UNICODETEXT
#define _SF_TEXT (SF_TEXT | SF_UNICODE)
#define TM_ENCODING TM_MULTICODEPAGE
#else
#define lstrchr strchr
#define lstrrchr strrchr
#define _CF_TEXT CF_TEXT
#define _SF_TEXT SF_TEXT
#define TM_ENCODING TM_SINGLECODEPAGE
#endif

#include "consts.h"
#include "resource.h"


///// Typedefs /////

#include <pshpack1.h>
typedef struct DLGTEMPLATEEX
{
	WORD dlgVer;
	WORD signature;
	DWORD helpID;
	DWORD exStyle;
	DWORD style;
	WORD cDlgItems;
	short x;
	short y;
	short cx;
	short cy;
} DLGTEMPLATEEX, *LPDLGTEMPLATEEX;
#include <poppack.h>


typedef BOOL (WINAPI *SLWA)(HWND hwnd, COLORREF crKey, BYTE bAlpha, DWORD dwFlags);
typedef BOOL (WINAPI *SWT)(HWND hwnd, LPTSTR textSubAppName, LPTSTR textSubIdList);

typedef struct tag_options {
	BOOL bQuickExit;
	BOOL bSaveWindowPlacement;
	BOOL bSaveMenuSettings;
	BOOL bSaveDirectory;
	BOOL bLaunchClose;
	int nTabStops;
	int nPrimaryFont;
	int nSecondaryFont;
	int nLaunchSave;
	RECT rMargins;
	LOGFONT PrimaryFont, SecondaryFont;
	LPTSTR szBrowser;
	LPTSTR szArgs;
	LPTSTR szBrowser2;
	LPTSTR szArgs2;
	LPTSTR szQuote;
	BOOL bFindAutoWrap;
	BOOL bAutoIndent;
	BOOL bInsertSpaces;
	BOOL bCaptionDir;
	BOOL bShowGotoOffset;
	BOOL bRecentOnOwn;
	BOOL bInsertTime;
	BOOL bWarningPrompts;
	BOOL bStickyWindow;
	BOOL bReadOnlyMenu;
//	UINT nStatusFontWidth;
	UINT nSelectionMarginWidth;
	UINT nMaxMRU;
	DWORD nFormat;
	UINT nTransparentPct;
	BOOL bSystemColours;
	BOOL bSystemColours2;
	COLORREF BackColour, FontColour;
	COLORREF BackColour2, FontColour2;
	BOOL bSmartHome;
	BOOL bAutoSaveExt;
	BOOL bContextCursor;
	BOOL bCurrentFindFont;
	BOOL bUndoBufferPrompt;
	BOOL bLinkDoubleClick;
	BOOL bAlwaysShowScrollbars;
	BOOL bFaves;
	BOOL bPrintWithSecondaryFont;
	BOOL bSaveHistory;
	BOOL bFindAutoSelect;
	BOOL bKeepRecovery;	//keep a copy of unsaved text, to recover after a crash (recovery.c)
	BOOL bDigitGrp;
	UINT nAppTheme;	//APPTHEME_SYSTEM, APPTHEME_LIGHT, or APPTHEME_DARK
	LPTSTR szLangPlugin;
	LPTSTR MacroArray[10];
	LPTSTR szFavDir;
	LPTSTR szCustomDate;
	LPTSTR szCustomDate2;
} option_struct;




///// Prototypes /////

// chrome.c //
int GetStatusHeight(void);
int GetToolbarHeight(void);
void CreateToolbar(void);
void CreateStatusbar(void);
void SetStatusbarFont(void);
void SetEditorMargins(void);
void SyncEditorZoom(void);
void KeepEditorZoom(void);
int GetZoom(void);
void SetZoom(int nPercent);
void ZoomBy(int nSteps);
int ScaleForEditorZoom(int n);
void RefreshChrome(void);
void SetMainWindowIcon(void);
void FreeChrome(void);
void UpdateWindowText(void);
void UpdateCaption(void);
void QueueUpdateStatus(void);
void UpdateStatus(BOOL refresh);


// dialogs.c //
void CenterWindow(HWND hwndCenter);
BOOL CALLBACK AboutDialogProc(HWND hwndDlg, UINT uMsg, WPARAM wParam, LPARAM lParam);
BOOL CALLBACK AboutPluginDialogProc(HWND hwndDlg, UINT uMsg, WPARAM wParam, LPARAM lParam);
BOOL CALLBACK GotoDialogProc(HWND hwndDlg, UINT uMsg, WPARAM wParam, LPARAM lParam);
BOOL CALLBACK AddFavDialogProc(HWND hwndDlg, UINT uMsg, WPARAM wParam, LPARAM lParam);
BOOL CALLBACK CPDialogProc(HWND hwndDlg, UINT uMsg, WPARAM wParam, LPARAM lParam);
int AskAboutFile(WORD question, WORD details, const WORD* ids, int n, TASKDIALOG_COMMON_BUTTON_FLAGS flags);


// editor.c //
void SwitchReadOnly(BOOL bNewVal);
void CreateClient(HWND hParent, LPCTSTR szText, BOOL bWrap);
LRESULT APIENTRY EditProc(HWND hwndEdit, UINT uMsg, WPARAM wParam, LPARAM lParam);
BOOL SelectWord(LPTSTR* target, BOOL bSmart, BOOL bAutoSelect);
void SetFont(HFONT* phfnt, BOOL bPrimary);
BOOL SetClientFont(BOOL bPrimary);
void SetTabStops(void);
struct ITextDocument;
struct ITextDocument* GetEditorDocument(void);
void SetEditorColors(void);
void GotoLine(LONG lLine, LONG lOffset);


// gutter.c //
void CreateGutter(void);
void LayoutEditor(void);
void GutterFontChanged(void);
void FreeGutter(void);
void IgnoreEditor(BOOL ignore);
LRESULT APIENTRY GutterEditProc(HWND hwndEdit, UINT uMsg, WPARAM wParam, LPARAM lParam);


// lines.c //
LONG LineFromChar(LONG cp);
LONG LineStartChar(LONG line);
LONG LineEndChar(LONG line);
LONG CountLines(void);
BOOL IsLineStart(LONG cp);
void LinesTextChanged(void);
void FreeLines(void);


// find_dialog.c //
LRESULT APIENTRY FindProc(HWND hwndFind, UINT uMsg, WPARAM wParam, LPARAM lParam);


// menus.c //
BOOL GetCheckedState(HMENU hmenu, UINT nID, BOOL bToggle);
HMENU FindSubMenu(HMENU hmenu, UINT id);
void SaveMRUInfo(LPCTSTR szFullPath);
void PopulateFavourites(void);
void PopulateMRUList(void);
void FixReadOnlyMenu(void);
void FixMRUMenus(void);
BOOL CreateMainMenu(HWND hwnd);


// metapad.c //
void ReportError(UINT);
void ReportLastError(void);
LRESULT WINAPI MainWndProc(HWND hwndMain, UINT Msg, WPARAM wParam, LPARAM lParam);
int WINAPI _tWinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPTSTR lpCmdLine, int nCmdShow);


// bookmarks.c //
BOOL HasBookmarks(void);
BOOL IsBookmarkOnLine(LONG cpStart, LONG cpEnd);
void ToggleBookmark(void);
void GoToBookmark(BOOL bNext);
void ClearBookmarks(void);
void FreeBookmarks(void);
void BookmarksBeforeSetText(void);
void BookmarksMoveLines(LONG first, LONG count, const LONG* moved, LONG added);
void BookmarksAfterSetText(void);
void BookmarksTextChanged(void);
void SaveBookmarks(void);
void BookmarksDocumentSaved(void);
void RestoreBookmarks(void);

// bookmark_store.c //
typedef struct {	//where the person was in a file, all counted from 0
	LONG line, column;	//the caret's, or where the selection starts
	LONG top;			//the first line in view
} FilePosition;
LONG* LoadSavedBookmarks(LPCTSTR szName, int* pnLines, FilePosition* position);
void SaveBookmarkLines(LPCTSTR szName, const LONG* lines, int nLines, const FilePosition* position);

// line_edit.c //
CHARRANGE WholeLines(LPCTSTR text, LONG len, CHARRANGE cr);
void EditLines(WORD command);

// tail.c //
BOOL IsTailing(void);
BOOL TailBlocksEdits(void);
BOOL TailBlocksCommand(WORD id);
void TailGrayCommands(HMENU menu);
DWORD TailBytesToKeep(const BYTE* buf, DWORD len, WORD enc, WORD lfmt);
void TailFileChanged(void);
void TailTimer(void);
void TailFileLoaded(BOOL sameFile, DWORD bytes);
void StartTail(void);
void StopTail(void);
void ToggleTail(void);

// highlight.c //
void ClearHighlights(void);
void ScheduleHighlights(void);
void HighlightsFollowEditor(void);
void RefreshHighlights(void);
void FindAsYouType(void);
void HighlightWord(void);
void HighlightsTextChanged(void);
BOOL HighlightsBeforeInput(const MSG* msg);

// brackets.c //
LONG FindClosingBracket(LPCTSTR text, LONG len, LONG caret);
LONG FindOpeningBracket(LPCTSTR text, LONG len, LONG caret);
void GoToBracket(BOOL toClosing);

// recovery.c //
void RecoveryTextChanged(void);
void RecoveryTimer(void);
void RecoveryDocumentSaved(void);
void RecoveryBeforeShutdown(void);
void RecoveryOptionChanged(void);
void FreeRecovery(void);
BOOL RecoverFrom(LPCTSTR path);
void OpenUnsavedText(void);
void TellRecovered(void);

// file_watch.c //
typedef struct {
	DWORD sizeHigh, sizeLow;
	FILETIME written;
} FileStamp;
BOOL StampOpenFile(HANDLE file, FileStamp* stamp);
void WatchFile(const FileStamp* stamp);
void WatchFileSince(const FILETIME* when);
void StopWatchingFile(void);
BOOL WatchedFileChanged(void);
void CheckWatchedFile(void);
void WatchedFileChecked(void);
void OfferReload(void);
int ConfirmReplaceFile(void);

// theme.c //
enum {	//the colours of ThemeColor
	TC_CHROME, TC_CHROME_TEXT, TC_CHROME_TEXT_DISABLED, TC_CHROME_HOT, TC_CHROME_PRESSED, TC_CHROME_CHECKED, TC_CHROME_LINE,
	TC_EDITOR, TC_EDITOR_TEXT, TC_GUTTER, TC_GUTTER_TEXT, TC_GUTTER_TEXT_CARET, TC_BOOKMARK
};
BOOL UpdateTheme(void);
BOOL IsDarkTheme(void);
COLORREF ThemeColor(int color);
void FillThemeColor(HDC dc, const RECT* rc, int color);
BOOL GetEditorColors(BOOL bPrimary, COLORREF* back, COLORREF* text);
void ThemeWindowFrame(HWND hwndFrame);
LRESULT ThemeToolbarCustomDraw(LPARAM lParam);
void ThemeStatusbar(HWND hwndStatus);
void ThemeEditorFrame(HWND hwndEdit);
void ApplyTheme(void);


// print.c //
LRESULT APIENTRY PageSetupProc(HWND hwndDlg, UINT uMsg, WPARAM wParam, LPARAM lParam);
BOOL CALLBACK AbortDlgProc(HDC hdc, int nCode);
LRESULT CALLBACK AbortPrintJob(HWND hwndDlg, UINT message, WPARAM wParam, LPARAM lParam);
void PrintContents(void);


// settings_dialog.c //
BOOL CALLBACK GeneralPageProc(HWND hwndDlg, UINT uMsg, WPARAM wParam, LPARAM lParam);
BOOL CALLBACK AppearancePageProc(HWND hwndDlg, UINT uMsg, WPARAM wParam, LPARAM lParam);
BOOL CALLBACK EditingPageProc(HWND hwndDlg, UINT uMsg, WPARAM wParam, LPARAM lParam);
BOOL CALLBACK InsertPageProc(HWND hwndDlg, UINT uMsg, WPARAM wParam, LPARAM lParam);
BOOL CALLBACK FindPageProc(HWND hwndDlg, UINT uMsg, WPARAM wParam, LPARAM lParam);
BOOL CALLBACK FilesPageProc(HWND hwndDlg, UINT uMsg, WPARAM wParam, LPARAM lParam);
BOOL CALLBACK ViewersPageProc(HWND hwndDlg, UINT uMsg, WPARAM wParam, LPARAM lParam);
int CALLBACK SheetInitProc(HWND hwndDlg, UINT uMsg, LPARAM lParam);


// language_plugin.c //



// external_viewers.c //
BOOL ExecuteProgram(LPCTSTR lpExecutable, LPCTSTR lpCommandLine);
void LaunchInViewer(BOOL bCustom, BOOL bSecondary);
void LaunchExternalViewer(int);
void OpenFileLocation(void);
void CopyFilePath(void);


// file_load.c //
BOOL LoadFile(LPTSTR szFilename, BOOL bCreate, BOOL bMRU, BOOL insert, DWORD format, LPTSTR* textOut);
void ReloadFile(void);
BOOL LoadFileFromMenu(WORD wMenu, BOOL bMRU);
BOOL BrowseFile(HWND owner, LPCTSTR defExt, LPCTSTR defDir, LPCTSTR filter, BOOL load, BOOL bMRU, BOOL insert, LPTSTR* fileName);


// file_save.c //
BOOL SaveCurrentFileAs(void);
BOOL SaveCurrentFile(void);
BOOL SaveIfDirty(void);


// file_utils.c //
#define CLIPBOARD_WAIT_MS 1000
BOOL OpenClipboardWhenFree(HWND owner);
void SetFileFormat(DWORD format, WORD reinterp);
void MakeNewFile(void);
LPTSTR FixFilterString(LPTSTR szIn);
BOOL FixShortFilename(LPCTSTR szSrc, LPTSTR* szTgt);
BOOL GetReadableFilename(LPCTSTR lfn, LPTSTR* dst);

LPCTSTR GetShadowBuffer(DWORD* len);
LPCTSTR GetShadowRange(LONG min, LONG max, LONG line, DWORD* len, CHARRANGE* linecr);
LPCTSTR GetShadowSelection(DWORD* len, CHARRANGE* pcr);
LPCTSTR GetShadowLine(LONG line, LONG cp, DWORD* len, LONG* lineout, CHARRANGE* pcr);
LPCTSTR GetShadowRow(LONG row, LONG cp, DWORD* len, CHARRANGE* pcr);
DWORD GetColNum(LONG cp, LONG line, DWORD* lineLen, LONG* lineout, CHARRANGE* pcr);
DWORD GetCharIndex(DWORD col, LONG line, LONG cp, DWORD* lineLen, LONG* lineout, CHARRANGE* pcr);

DWORD GetTextChars(LPCTSTR szText);
DWORD CalcTextSize(LPCTSTR* szText, CHARRANGE* range, DWORD estBytes, DWORD format, BOOL inclBOM, DWORD* numChars);
CHARRANGE GetSelection();
LRESULT SetSelection(CHARRANGE cr);
void RestoreClientView(WORD index, BOOL restore, BOOL sel, BOOL scroll);
BOOL IsSelectionVisible();
void SelectFound(CHARRANGE cr);

void UpdateSavedInfo();
CHARRANGE SearchText(LPCTSTR szBuffer, LONG lSize, LPCTSTR szText, LONG lStart, LONG lEnd, BOOL bDown, BOOL bWholeWord, BOOL bCase, BOOL bFromTop, LPBYTE pbFindSpec);
CHARRANGE SearchFromHome(LPCTSTR szBuffer, LONG lSize, LPCTSTR szText, CHARRANGE home, BOOL bDown, BOOL bWholeWord, BOOL bCase, LPBYTE pbFindSpec);
BOOL SearchFile(LPCTSTR szText, BOOL bCase, BOOL bDown, BOOL bWholeWord, LPBYTE pbFindSpec);
DWORD StrReplace(LPCTSTR szIn, LPTSTR* szOut, DWORD* bufLen, LPCTSTR szFind, LPCTSTR szRepl, LPBYTE pbFindSpec, LPBYTE pbReplSpec, BOOL bCase, BOOL bWholeWord, DWORD maxMatch, DWORD maxLen, BOOL matchLen);
BOOL ReplacementIsAMatch(LPCTSTR szFind, LPCTSTR szRepl, LPBYTE pbFindSpec, LPBYTE pbReplSpec, BOOL bCase, BOOL bWholeWord);
DWORD ReplacePasses(LPCTSTR szIn, LPTSTR* szOut, DWORD* len, DWORD nOps, DWORD recur, LPCTSTR* szFind, LPCTSTR* szRepl, LPBYTE* pbFindSpec, LPBYTE* pbReplSpec, BOOL bCase, BOOL bWholeWord, DWORD maxMatch, DWORD maxLen, BOOL matchLen, DWORD* passes, BOOL* stopped);
DWORD ReplaceAll(HWND owner, DWORD nOps, DWORD recur, LPCTSTR* szFind, LPCTSTR* szRepl, LPBYTE* pbFindSpec, LPBYTE* pbReplSpec, LPTSTR szMsgBuf, BOOL selection, BOOL bCase, BOOL bWholeWord, DWORD maxMatch, DWORD maxLen, BOOL matchLen, LPCTSTR header, LPCTSTR footer);
DWORD CountMatches(LPCTSTR text, DWORD len, LPCTSTR szFind, LPBYTE pbFindSpec, BOOL bCase, BOOL bWholeWord);
DWORD CountWords(LPCTSTR text, DWORD len);
DWORD CountFileChars(LPCTSTR text, DWORD len, WORD lfmt);


// settings_load.c //
void LoadWindowPlacement(int* left, int* top, int* width, int* height, int* nShow);
void LoadOptionString(HKEY hKey, LPCTSTR name, LPTSTR* lpData, DWORD cbData);
void LoadOptionStringDefault(HKEY hKey, LPCTSTR name, LPTSTR* lpData, DWORD cbData, LPCTSTR);
void LoadOptions(void);
BOOL LoadOptionNumeric(HKEY hKey, LPCTSTR name, LPBYTE lpData, DWORD cbData);
void LoadMenusAndData(void);


// settings_save.c //
BOOL SaveOption(HKEY hKey, LPCTSTR name, DWORD dwType, CONST LPBYTE lpData, DWORD cbData);
void SaveWindowPlacement(HWND hWndSave);
void SaveOptions(void);
void SaveMenusAndData(void);


// strings.c //
BOOL EncodeWithEscapeSeqs(TCHAR* szText);
BOOL ParseForEscapeSeqs(LPTSTR buf, LPBYTE* specials, LPCTSTR errContext);

BOOL HaveLanguagePlugin();
void UnloadLanguagePlugin();
BOOL LoadAndVerifyLanguagePlugin(LPCTSTR szPlugin, BOOL checkver, HINSTANCE* hinstTemp);
void FindAndLoadLanguagePlugin(void);

LPCTSTR GetString(WORD uID);
LPCTSTR GetStringEx(WORD uID, WORD total, const LPSTR dict, WORD* dictidx, WORD* dictofs, LPTSTR dictcache, WORD* ofspop, LPCTSTR def);
LPTSTR AlterMenuAccelText(LPCTSTR src, LPCTSTR tgt, LPTSTR buf, DWORD cch);
HMENU LocalizeMenu(WORD mID);
void LocalizeDialog(WORD dID, HWND dlg);


#endif

