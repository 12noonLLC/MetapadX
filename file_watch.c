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
 * @file file_watch.c
 * @brief Notices when the document's file changes outside this window.
 *
 * Another program, or another Metapad X, may write the file while it is open here. When the
 * person comes back to Metapad X, the file's size and time are compared with what they were when
 * it was opened or saved here. If they differ, Metapad X offers to reload the file. Saving checks
 * again, right before the file is written, so the other changes are not replaced by surprise.
 *
 * Coming back only starts the check: it runs on a thread of its own, for a network drive that
 * doesn't answer can take seconds. A file that can't be found is not a change: many programs
 * save by deleting the file and writing it again.
 */

#include "pch.h"

/** A check of the file on its own thread. */
typedef struct {
	HWND window;		//gets WM_FILE_CHECKED
	DWORD id;			//nWatch when the check began
	BOOL found;
	FileStamp stamp;
	TCHAR path[1];		//the whole path
} FileCheck;

static BOOL bWatching = FALSE;	//whether known is the document's file's
static FileStamp known;			//the file as it was opened or saved here
static FileStamp seen;			//the file as it was last found, when that differs from known
static BOOL bAsked = FALSE;		//whether the person was asked about seen
static DWORD nWatch = 0;		//counts the files watched, so that a check of an earlier one is ignored
static FileCheck* check = NULL;	//the check under way

/** A file's size and time, from a handle to it. */
BOOL StampOpenFile(HANDLE file, FileStamp* stamp)
{
	BY_HANDLE_FILE_INFORMATION info;

	if (!GetFileInformationByHandle(file, &info))
		return FALSE;
	stamp->sizeHigh = info.nFileSizeHigh;
	stamp->sizeLow = info.nFileSizeLow;
	stamp->written = info.ftLastWriteTime;
	return TRUE;
}

/** A file's size and time. FALSE if the file can't be found. Programs that have it open are not disturbed. */
static BOOL StampFile(LPCTSTR path, FileStamp* stamp)
{
	HANDLE file;
	BOOL ok;

	file = CreateFile(path, FILE_READ_ATTRIBUTES, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
	if (file == INVALID_HANDLE_VALUE)
		return FALSE;
	ok = StampOpenFile(file, stamp);
	CloseHandle(file);
	return ok;
}

static BOOL SameStamp(const FileStamp* a, const FileStamp* b)
{
	return a->sizeHigh == b->sizeHigh && a->sizeLow == b->sizeLow && CompareFileTime(&a->written, &b->written) == 0;
}

/** The document has no file, or its file isn't open yet. */
void StopWatchingFile(void)
{
	bWatching = bAsked = FALSE;
	nWatch++;
	KillTimer(hwnd, IDT_FILE_CHANGED);
}

/**
 * The document's text is now its file's: changes to the file from here on are someone else's.
 * @param stamp The file's size and time before its text was read, or NULL for those it has now.
 */
void WatchFile(const FileStamp* stamp)
{
	StopWatchingFile();
	if (stamp) {
		known = *stamp;
		bWatching = TRUE;
	} else
		bWatching = SCNUL(szFile)[0] && StampFile(szFile, &known);
}

/**
 * The document's text is for its file as it was at a time in the past: if the file was written
 * after that, it has changed.
 */
void WatchFileSince(const FILETIME* when)
{
	WatchFile(NULL);
	if (bWatching && CompareFileTime(&known.written, when) > 0)
		ZeroMemory(&known, sizeof(known));
}

/**
 * Takes note of the file's size and time.
 * @return Whether the file differs from the one that was opened or saved here.
 */
static BOOL FileFound(const FileStamp* stamp)
{
	if (SameStamp(stamp, &known))
		return FALSE;
	if (!SameStamp(stamp, &seen)) {
		seen = *stamp;
		bAsked = FALSE;
	}
	return TRUE;
}

/** Whether the document's file was changed outside this window since it was opened or saved here. */
BOOL WatchedFileChanged(void)
{
	FileStamp now;

	return bWatching && SCNUL(szFile)[0] && StampFile(szFile, &now) && FileFound(&now);
}

static DWORD WINAPI CheckFile(LPVOID param)
{
	FileCheck* job = (FileCheck*)param;

	job->found = StampFile(job->path, &job->stamp);
	PostMessage(job->window, WM_FILE_CHECKED, 0, 0);
	return 0;
}

/** The person came back to Metapad X: checks the document's file, unless a check is under way. */
void CheckWatchedFile(void)
{
	HANDLE thread;
	size_t cch;

	if (bLoading || !bWatching || check || !SCNUL(szFile)[0])
		return;
	cch = lstrlen(szFile) + 1;
	if ((check = (FileCheck*)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(FileCheck) + cch * sizeof(TCHAR))) == NULL)
		return;
	check->window = hwnd;
	check->id = nWatch;
	StringCchCopy(check->path, cch, szFile);
	if ((thread = CreateThread(NULL, 0, CheckFile, check, 0, NULL)) != NULL)
		CloseHandle(thread);
	else {
		HeapFree(GetProcessHeap(), 0, check);
		check = NULL;
	}
}

/** The check ended (WM_FILE_CHECKED): if the file changed, the person is asked about it in a moment, or in tail mode it loads. */
void WatchedFileChecked(void)
{
	BOOL changed;

	if (!check)
		return;
	changed = bWatching && check->id == nWatch && check->found && FileFound(&check->stamp);
	HeapFree(GetProcessHeap(), 0, check);
	check = NULL;
	if (changed && IsTailing())
		TailFileChanged();	//tail mode follows the file without asking (tail.c)
	else if (changed && !bAsked)
		SetTimer(hwnd, IDT_FILE_CHANGED, 100, NULL);
}

/** Whether the person is in the middle of something a question would break into: a click, a menu, or a dialog. */
static BOOL IsBusy(void)
{
	GUITHREADINFO gti;

	if (!IsWindowEnabled(hwnd) || GetAsyncKeyState(VK_LBUTTON) < 0 || GetAsyncKeyState(VK_RBUTTON) < 0)
		return TRUE;
	gti.cbSize = sizeof(gti);
	return GetGUIThreadInfo(GetCurrentThreadId(), &gti) && (gti.flags & (GUI_INMENUMODE | GUI_INMOVESIZE | GUI_POPUPMENUMODE | GUI_SYSTEMMENUMODE));
}

/** Whether one of Metapad X's own windows is the one in front. */
static BOOL IsActiveApp(void)
{
	DWORD pid = 0;

	GetWindowThreadProcessId(GetForegroundWindow(), &pid);
	return pid == GetCurrentProcessId();
}

/** The file changed (IDT_FILE_CHANGED): offers to reload it, once the person isn't busy. */
void OfferReload(void)
{
	static const WORD ids[] = { IDS_CHANGED_RELOAD, IDS_RECOVERY_LATER };
	static const WORD idsDirty[] = { IDS_RECOVERY_LATER, IDS_CHANGED_RELOAD };

	if (bLoading || IsBusy())
		return;	//the timer comes again
	KillTimer(hwnd, IDT_FILE_CHANGED);
	if (!IsActiveApp())
		return;	//the person left again: coming back checks again
	if (!bWatching || bAsked)
		return;
	bAsked = TRUE;
	UpdateStatus(TRUE);	//bDirtyFile is worked out with the status bar
	if (AskAboutFile(IDS_CHANGED_QUESTION, bDirtyFile ? IDS_CHANGED_DETAILS_UNSAVED : IDS_CHANGED_DETAILS,
			bDirtyFile ? idsDirty : ids, ARRLEN(ids), 0) == IDS_CHANGED_RELOAD)
		ReloadFile();
}

/**
 * Asks before the document replaces changes made to its file outside this window.
 * @return IDYES to save (the file didn't change, or the person chose to replace it), IDNO to save
 * to another file, or IDCANCEL.
 */
int ConfirmReplaceFile(void)
{
	static const WORD ids[] = { IDS_CHANGED_SAVEAS, IDS_CHANGED_REPLACE };

	if (!WatchedFileChanged())
		return IDYES;
	bAsked = TRUE;	//so that the offer to reload doesn't follow this question
	switch (AskAboutFile(IDS_CHANGED_REPLACE_QUESTION, IDS_CHANGED_REPLACE_DETAILS, ids, ARRLEN(ids), TDCBF_CANCEL_BUTTON)) {
	case IDS_CHANGED_REPLACE:
		return IDYES;
	case IDS_CHANGED_SAVEAS:
		return IDNO;
	default:
		return IDCANCEL;
	}
}
