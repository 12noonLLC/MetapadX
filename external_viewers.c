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

/**
 * @file external_viewers.c
 * @brief External viewers functions.
 */

#include "pch.h"

/**
 * Try to execute a third party program.
 *
 * @param lpExecutable Path to program executable.
 * @param lpCommandLine Command line arguments to pass to program.
 * @return TRUE if successful, FALSE otherwise.
 */
BOOL ExecuteProgram(LPCTSTR lpExecutable, LPCTSTR lpCommandLine)
{
	LPTSTR lpFormat;
	size_t cchCmdLine = lstrlen(lpExecutable)+lstrlen(lpCommandLine)+5;
	LPTSTR szCmdLine = (LPTSTR)HeapAlloc(globalHeap, HEAP_ZERO_MEMORY, cchCmdLine * sizeof(TCHAR));

	if (lpExecutable[0] == _T('"') && lpExecutable[lstrlen(lpExecutable) - 1] == _T('"')) {
		// quotes already present
		lpFormat = _T("%s %s");
	}
	else {
		// executable file must be quoted to conform to Win32 file name specs.
		lpFormat = _T("\"%s\" %s");
	}

	StringCchPrintf(szCmdLine, cchCmdLine, lpFormat, lpExecutable, lpCommandLine);

	if (lstrcmpi(lpExecutable + (lstrlen(lpExecutable) - 4), _T(".exe")) != 0) {
		/// @todo Should this inform about which error happened?
		if ((INT_PTR)ShellExecute(NULL, NULL, lpExecutable, lpCommandLine, szDir, SW_SHOWNORMAL) <= 32) {
			return FALSE;
		}
	} else {
		STARTUPINFO si;
		PROCESS_INFORMATION pi;
		ZeroMemory(&si, sizeof(STARTUPINFO));

		si.cb = sizeof(STARTUPINFO);
		si.wShowWindow = SW_SHOWNORMAL;
		si.dwFlags = STARTF_USESHOWWINDOW;

		if (!CreateProcess(lpExecutable, szCmdLine, NULL, NULL, FALSE, 0, NULL, NULL, &si, &pi)) {
			return FALSE;
		}
		else {
			// We don't use the handles so close them now
			CloseHandle(pi.hProcess);
			CloseHandle(pi.hThread);
		}
	}
	HeapFree(globalHeap, 0, szCmdLine);
	return TRUE;
}

/**
 * Launch the primary external viewer.
 */
void LaunchExternalViewer(int id)
{
	TCHAR szLaunch[MAXFN+MAXARGS+8] = {_T('\0')};
	LPTSTR args = id ? options.szArgs2 : options.szArgs;
	StringCchCat(szLaunch, ARRLEN(szLaunch), SCNUL(args));
	StringCchCat(szLaunch, ARRLEN(szLaunch), _T(" \""));
	StringCchCat(szLaunch, ARRLEN(szLaunch), SCNUL(szFile));
	StringCchCat(szLaunch, ARRLEN(szLaunch), _T("\""));
	if (!ExecuteProgram(SCNUL(id ? options.szBrowser2 : options.szBrowser), szLaunch))
	ERROROUT(GetString(IDS_VIEWER_ERROR));
}

/**
 * Open current file on an external viewer.
 *
 * @param bCustom TRUE to use one of the custom viewers, FALSE to use associated program.
 * @param bSecondary TRUE to use secondary viewer, FALSE to use primary viewer. Ignored if the bCustom is FALSE.
 */
void LaunchInViewer(BOOL bCustom, BOOL bSecondary)
{
	LPTSTR prg = bSecondary ? options.szBrowser2 : options.szBrowser;
	if (bCustom)
		if (!SCNUL(prg)[0]) {
			MessageBox(hwnd, GetString(IDS_VIEWER_MISSING), GetString(STR_METAPAD), MB_OK|MB_ICONEXCLAMATION);
			SendMessage(hwnd, WM_COMMAND, MAKEWPARAM(ID_VIEW_OPTIONS, 0), 0);
			return;
		}

	if (SCNUL(szFile)[0] == _T('\0') || (bDirtyFile && options.nLaunchSave != 2)) {
		int res = IDYES;
		if (options.nLaunchSave == 0) {
			TCHAR szBuffer[MAXFN + MAXSTRING];
			StringCchPrintf(szBuffer, ARRLEN(szBuffer), GetString(IDS_DIRTYFILE), SCNUL8(szCaptionFile)+8);
			res = MessageBox(hwnd, szBuffer, GetString(STR_METAPAD), MB_ICONEXCLAMATION | MB_YESNOCANCEL);
		}
		if (res == IDCANCEL)
			return;
		else if (res == IDYES) {
			if (!SaveCurrentFile())
				return;
		}
	}
	if (SCNUL(szFile)[0] != _T('\0')) {
		if (bCustom)
			LaunchExternalViewer((int)bSecondary);
		else {
			INT_PTR ret = (INT_PTR)ShellExecute(NULL, _T("open"), szFile, NULL, SCNUL(szDir), SW_SHOW);
			if (ret <= 32) {
				switch (ret) {
				case SE_ERR_NOASSOC:
					ERROROUT(GetString(IDS_NO_DEFAULT_VIEWER));
					break;
				default:
					ERROROUT(GetString(IDS_VIEWER_ERROR));
				}
			}
		}
	}

	if (options.bLaunchClose)
		DestroyWindow(hwnd);
}

/** Opens the folder of the document's file in File Explorer, with the file selected. */
void OpenFileLocation(void)
{
	TCHAR explorer[MAX_PATH + 16], args[MAXFN + 16];
	LPTSTR name = NULL, slash;
	INT_PTR ret;

	if (!SCNUL(szFile)[0])
		return;
	GetReadableFilename(szFile, &name);	//Explorer doesn't take \\?\ names
	if (!name)
		return;
	if (GetFileAttributes(szFile) != INVALID_FILE_ATTRIBUTES) {
		//by its full path, so that no other explorer.exe runs, such as one in the file's folder
		if (!GetWindowsDirectory(explorer, MAX_PATH))
			*explorer = _T('\0');
		StringCchCat(explorer, ARRLEN(explorer), _T("\\explorer.exe"));
		StringCchPrintf(args, ARRLEN(args), _T("/select,\"%s\""), name);
		ret = (INT_PTR)ShellExecute(hwnd, _T("open"), explorer, args, NULL, SW_SHOWNORMAL);
	} else {	//the file is gone, but its folder may not be
		if ((slash = lstrrchr(name, _T('\\'))) != NULL)
			slash[1] = _T('\0');
		ret = (INT_PTR)ShellExecute(hwnd, _T("explore"), name, NULL, NULL, SW_SHOWNORMAL);
	}
	if (ret <= 32)
		ReportLastError();
	FREE(name);
}

/** Puts the full path of the document's file on the clipboard. */
void CopyFilePath(void)
{
	LPTSTR name = NULL, p;
	HGLOBAL mem = NULL;
	SIZE_T cb;

	if (!SCNUL(szFile)[0])
		return;
	GetReadableFilename(szFile, &name);
	if (!name)
		return;
	cb = ((SIZE_T)lstrlen(name) + 1) * sizeof(TCHAR);
	if ((mem = GlobalAlloc(GMEM_MOVEABLE, cb)) != NULL && (p = (LPTSTR)GlobalLock(mem)) != NULL) {
		CopyMemory(p, name, cb);
		GlobalUnlock(mem);
		if (!OpenClipboardWhenFree(hwnd))
			ERROROUT(GetString(IDS_CLIPBOARD_OPEN_ERROR));
		else {
			if (EmptyClipboard() && SetClipboardData(_CF_TEXT, mem))
				mem = NULL;	//the clipboard has it now
			else
				ReportLastError();
			CloseClipboard();
		}
	} else
		ReportLastError();
	if (mem)
		GlobalFree(mem);
	FREE(name);
}
