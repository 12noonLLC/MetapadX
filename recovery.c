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
 * @file recovery.c
 * @brief Recovery of unsaved text after a crash (Settings > Files, "Keep unsaved text to
 * recover after a crash").
 *
 * While the document has changes that aren't saved, Metapad X keeps a copy of its text in a
 * recovery file: a few seconds after the last change, written on a thread of its own. The copy
 * goes away when the document is saved, replaced, or closed, and when Metapad X exits.
 *
 * A copy left by a Metapad X that is no longer running (it crashed, or Windows did) is offered
 * the next time Metapad X starts: Recover puts the text in a window, unsaved, for the file it
 * was for; Delete deletes the copy; Not Now keeps it for the next start. A window that starts
 * with a document of its own leaves that alone, and recovers the text into a new window.
 *
 * Copies are kept in %LOCALAPPDATA%\Metapad X\Recovery, or in portable mode in a Recovery
 * folder beside the INI file. Each is named for the process that wrote it.
 */

#include "pch.h"

#define RECOVERY_MAGIC		0x5258504D	//"MPXR"
#define RECOVERY_VERSION	1
#define RECOVERY_DELAY		3000		//ms after the last change before the text is copied
#define RECOVERY_MAX_WAIT	30000		//ms of changes without a pause before it is copied anyway
#define RECOVERY_MAX_OFFER	16			//copies offered at one start

/** The start of a recovery file. The document's path follows it, then its text, in TCHARs. */
typedef struct {
	DWORD magic, version;
	DWORD charSize;		//sizeof(TCHAR) of the Metapad X that wrote it
	DWORD pid;			//the process that wrote it
	FILETIME started;	//when that process started: with pid, whether it still runs
	FILETIME saved;		//when the text was copied
	DWORD format;		//nFormat: the document's encoding and line endings
	DWORD cchFile;		//the length of the document's path (0: a new document)
	DWORD cchText;		//the length of the text
} RecoveryHeader;

/** A copy for the writer thread to write. */
typedef struct {
	TCHAR path[MAX_PATH + 1];
	LPBYTE data;
	DWORD size;
} RecoveryJob;

static TCHAR szOwnCopy[MAX_PATH + 1];	//this process's recovery file, once worked out
static HANDLE hWriter = NULL;			//the thread writing a copy
static BOOL bPending = FALSE;			//a change waits to be copied
static DWORD dwPendingSince;

static void ProcessStartTime(FILETIME* started)
{
	FILETIME exited, kernel, user;

	if (!GetProcessTimes(GetCurrentProcess(), started, &exited, &kernel, &user))
		ZeroMemory(started, sizeof(*started));
}

/** The folder for recovery files, made if need be. */
static BOOL RecoveryFolder(LPTSTR path, size_t cch)
{
	LPTSTR pch;
	DWORD n;

	if (g_bIniMode) {
		if (FAILED(StringCchCopy(path, cch, SCNUL(szMetapadIni))) || (pch = lstrrchr(path, _T('\\'))) == NULL)
			return FALSE;
		pch[1] = _T('\0');
	} else {
		n = GetEnvironmentVariable(_T("LOCALAPPDATA"), path, (DWORD)cch);
		if (!n || n >= cch || FAILED(StringCchCat(path, cch, _T("\\Metapad X"))))
			return FALSE;
		CreateDirectory(path, NULL);
		if (FAILED(StringCchCat(path, cch, _T("\\"))))
			return FALSE;
	}
	if (FAILED(StringCchCat(path, cch, _T("Recovery"))))
		return FALSE;
	CreateDirectory(path, NULL);
	n = GetFileAttributes(path);
	return n != INVALID_FILE_ATTRIBUTES && (n & FILE_ATTRIBUTE_DIRECTORY);
}

/** This process's recovery file, or NULL if there is no folder for it. */
static LPCTSTR OwnCopy(void)
{
	TCHAR folder[MAX_PATH + 1];
	FILETIME started;

	if (!*szOwnCopy) {
		if (!RecoveryFolder(folder, ARRLEN(folder)))
			return NULL;
		ProcessStartTime(&started);
		if (FAILED(StringCchPrintf(szOwnCopy, ARRLEN(szOwnCopy), _T("%s\\%lu-%08lX%08lX.mpxr"), folder,
				GetCurrentProcessId(), started.dwHighDateTime, started.dwLowDateTime)))
			*szOwnCopy = _T('\0');
	}
	return *szOwnCopy ? szOwnCopy : NULL;
}

/** Waits for the copy being written, if any. */
static void WaitForWriter(void)
{
	if (hWriter) {
		WaitForSingleObject(hWriter, INFINITE);
		CloseHandle(hWriter);
		hWriter = NULL;
	}
}

/** Writes a copy to a temporary file, then puts it in place of the last one. */
static DWORD WINAPI WriteCopy(LPVOID param)
{
	RecoveryJob* job = (RecoveryJob*)param;
	TCHAR tmp[MAX_PATH + 8];
	HANDLE file;
	DWORD written = 0;
	BOOL ok = FALSE;

	if (SUCCEEDED(StringCchPrintf(tmp, ARRLEN(tmp), _T("%s.tmp"), job->path))) {
		file = CreateFile(tmp, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
		if (file != INVALID_HANDLE_VALUE) {
			ok = WriteFile(file, job->data, job->size, &written, NULL) && written == job->size && FlushFileBuffers(file);
			CloseHandle(file);
			if (!ok || !MoveFileEx(tmp, job->path, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
				DeleteFile(tmp);
		}
	}
	HeapFree(GetProcessHeap(), 0, job->data);
	HeapFree(GetProcessHeap(), 0, job);
	return 0;
}

/**
 * Copies the editor's text to this process's recovery file.
 *
 * @param[in] bWait Whether to wait until it is written: Windows may end Metapad X next.
 */
static void CopyText(BOOL bWait)
{
	RecoveryHeader header;
	RecoveryJob* job;
	LPCTSTR path = OwnCopy(), text;
	DWORD cchText = 0, cbFile, cbText;

	if (!path || !client)
		return;
	WaitForWriter();
	text = GetShadowBuffer(&cchText);
	if (!text)
		return;
	ZeroMemory(&header, sizeof(header));
	header.magic = RECOVERY_MAGIC;
	header.version = RECOVERY_VERSION;
	header.charSize = sizeof(TCHAR);
	header.pid = GetCurrentProcessId();
	ProcessStartTime(&header.started);
	GetSystemTimeAsFileTime(&header.saved);
	header.format = nFormat & 0x8fffffff;
	header.cchFile = (DWORD)lstrlen(SCNUL(szFile));
	header.cchText = cchText;
	cbFile = header.cchFile * sizeof(TCHAR);
	cbText = cchText * sizeof(TCHAR);
	if (cbText / sizeof(TCHAR) != cchText || cbText > MAXDWORD - sizeof(header) - cbFile)
		return;	//too big to copy
	if ((job = (RecoveryJob*)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(RecoveryJob))) == NULL)
		return;
	job->size = sizeof(header) + cbFile + cbText;
	if ((job->data = (LPBYTE)HeapAlloc(GetProcessHeap(), 0, job->size)) == NULL) {
		HeapFree(GetProcessHeap(), 0, job);
		return;
	}
	StringCchCopy(job->path, ARRLEN(job->path), path);
	memcpy(job->data, &header, sizeof(header));
	if (cbFile) memcpy(job->data + sizeof(header), szFile, cbFile);
	if (cbText) memcpy(job->data + sizeof(header) + cbFile, text, cbText);
	if ((hWriter = CreateThread(NULL, 0, WriteCopy, job, 0, NULL)) == NULL)
		WriteCopy(job);
	else if (bWait)
		WaitForWriter();
}

/** Deletes this process's recovery file: the document has no changes to lose. */
static void DeleteOwnCopy(void)
{
	KillTimer(hwnd, IDT_RECOVERY);
	bPending = FALSE;
	WaitForWriter();
	if (*szOwnCopy)
		DeleteFile(szOwnCopy);
}

/** The editor's text changed (EN_CHANGE): it will be copied once the changes pause. */
void RecoveryTextChanged(void)
{
	if (!options.bKeepRecovery || bLoading)
		return;
	if (!bPending) {
		bPending = TRUE;
		dwPendingSince = GetTickCount();
	}
	if (GetTickCount() - dwPendingSince < RECOVERY_MAX_WAIT)
		SetTimer(hwnd, IDT_RECOVERY, RECOVERY_DELAY, NULL);	//restarts the wait
}

/** IDT_RECOVERY: copies the text if it has changes, or else deletes the copy. */
void RecoveryTimer(void)
{
	KillTimer(hwnd, IDT_RECOVERY);
	bPending = FALSE;
	if (!options.bKeepRecovery || !bDirtyFile)
		DeleteOwnCopy();
	else
		CopyText(FALSE);
}

/** The document matches its file (saved, opened, or new): there's nothing to recover. */
void RecoveryDocumentSaved(void)
{
	DeleteOwnCopy();
}

/** Windows is ending, and may end Metapad X before it saves: copies the text now. */
void RecoveryBeforeShutdown(void)
{
	if (options.bKeepRecovery && bDirtyFile) {
		KillTimer(hwnd, IDT_RECOVERY);
		bPending = FALSE;
		CopyText(TRUE);
	}
}

/** Settings > Files, "Keep unsaved text to recover after a crash", changed. */
void RecoveryOptionChanged(void)
{
	if (!options.bKeepRecovery)
		DeleteOwnCopy();
	else if (bDirtyFile)
		CopyText(FALSE);
}

/** Metapad X exits, with nothing left to save: deletes the copy. */
void FreeRecovery(void)
{
	DeleteOwnCopy();
}

/** Whether the process that wrote a copy still runs. */
static BOOL OwnerRuns(const RecoveryHeader* header)
{
	FILETIME created, exited, kernel, user;
	DWORD code = 0;
	HANDLE process;
	BOOL runs;

	if (header->pid == GetCurrentProcessId())
		return TRUE;
	if ((process = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, header->pid)) == NULL)
		return GetLastError() == ERROR_ACCESS_DENIED;	//a process we may not look at, perhaps an elevated Metapad X
	runs = GetExitCodeProcess(process, &code) && code == STILL_ACTIVE &&
		GetProcessTimes(process, &created, &exited, &kernel, &user) &&
		CompareFileTime(&created, &header->started) == 0;
	CloseHandle(process);
	return runs;
}

/**
 * Reads a recovery file whole.
 *
 * @return The contents, which start with a RecoveryHeader that has been checked; free them with
 * HeapFree(GetProcessHeap()). NULL if the file can't be read or isn't a recovery file.
 */
static LPBYTE ReadCopy(HANDLE file)
{
	LARGE_INTEGER size;
	RecoveryHeader* header;
	LPBYTE data;
	DWORD read = 0;
	ULONGLONG need;

	if (!GetFileSizeEx(file, &size) || size.QuadPart < (LONGLONG)sizeof(RecoveryHeader) || size.QuadPart > MAXDWORD)
		return NULL;
	if ((data = (LPBYTE)HeapAlloc(GetProcessHeap(), 0, (SIZE_T)size.QuadPart)) == NULL)
		return NULL;
	header = (RecoveryHeader*)data;
	need = sizeof(RecoveryHeader);
	if (ReadFile(file, data, (DWORD)size.QuadPart, &read, NULL) && read == (DWORD)size.QuadPart &&
			header->magic == RECOVERY_MAGIC && header->version == RECOVERY_VERSION && header->charSize == sizeof(TCHAR) &&
			header->cchFile < MAX_PATH * 4 &&
			(need += ((ULONGLONG)header->cchFile + header->cchText) * sizeof(TCHAR)) == (ULONGLONG)size.QuadPart)
		return data;
	HeapFree(GetProcessHeap(), 0, data);
	return NULL;
}

/** Puts a copy's text in the editor, unsaved, for the file it was for. */
static void PutText(const RecoveryHeader* header)
{
	LPCTSTR path = (LPCTSTR)(header + 1);
	LPTSTR text, pch;

	if ((text = (LPTSTR)HeapAlloc(globalHeap, 0, ((SIZE_T)header->cchText + 1) * sizeof(TCHAR))) == NULL) {
		ReportLastError();
		return;
	}
	memcpy(text, path + header->cchFile, (SIZE_T)header->cchText * sizeof(TCHAR));
	text[header->cchText] = _T('\0');
	MakeNewFile();
	bLoading = TRUE;
	SetWindowText(client, text);
	SetFileFormat(header->format, 0);
	SendMessage(client, EM_EMPTYUNDOBUFFER, 0, 0);
	if (header->cchFile) {
		FREE(szFile);
		FREE(szDir);
		FREE(szCaptionFile);
		if ((szFile = (LPTSTR)HeapAlloc(globalHeap, 0, ((SIZE_T)header->cchFile + 1) * sizeof(TCHAR))) != NULL) {
			StringCchCopyN(szFile, (SIZE_T)header->cchFile + 1, path, header->cchFile);
			SSTRCPY(szDir, szFile);
			if (szDir && (pch = lstrrchr(szDir, _T('\\'))) != NULL)
				*pch = _T('\0');
			WatchFile(NULL);
		}
	}
	bLoading = FALSE;
	FREE(text);
	UpdateCaption();
	UpdateStatus(TRUE);	//the text differs from the new document's: unsaved
}

/**
 * Recovers the text in a recovery file into this window (command line /r), and takes the file
 * over as this process's copy.
 */
BOOL RecoverFrom(LPCTSTR path)
{
	HANDLE file;
	LPBYTE data;
	LPCTSTR own;

	file = CreateFile(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
	if (file == INVALID_HANDLE_VALUE)
		return FALSE;
	data = ReadCopy(file);
	CloseHandle(file);
	if (!data)
		return FALSE;
	PutText((const RecoveryHeader*)data);
	HeapFree(GetProcessHeap(), 0, data);
	if ((own = OwnCopy()) != NULL && lstrcmpi(own, path) != 0 && !MoveFileEx(path, own, MOVEFILE_REPLACE_EXISTING))
		DeleteFile(path);
	if (!options.bKeepRecovery || !bDirtyFile)
		DeleteOwnCopy();
	return TRUE;
}

/** Starts another Metapad X to recover a copy's text (/r), for this window has a document of its own. */
static BOOL RecoverInNewWindow(LPCTSTR path)
{
	TCHAR exe[MAX_PATH + 1], cmd[MAX_PATH * 2 + 16];
	STARTUPINFO si;
	PROCESS_INFORMATION pi;

	if (!GetModuleFileName(NULL, exe, ARRLEN(exe)) || FAILED(StringCchPrintf(cmd, ARRLEN(cmd), _T("\"%s\" /r \"%s\""), exe, path)))
		return FALSE;
	ZeroMemory(&si, sizeof(si));
	si.cb = sizeof(si);
	if (!CreateProcess(exe, cmd, NULL, NULL, FALSE, 0, NULL, NULL, &si, &pi))
		return FALSE;
	CloseHandle(pi.hThread);
	CloseHandle(pi.hProcess);
	return TRUE;
}

/** Whether this window has a document of its own: a file, or text. */
static BOOL HasDocument(void)
{
	return (szFile && *szFile) || bDirtyFile || GetTextChars(NULL) > 0;
}

#define RECOVER_BUTTON	100
#define DELETE_BUTTON	101
#define LATER_BUTTON	102

/** Asks what to do with a copy: RECOVER_BUTTON, DELETE_BUTTON, or LATER_BUTTON. */
static int AskAboutCopy(const RecoveryHeader* header)
{
	TCHAR name[MAX_PATH + 1], date[80], time[80], content[MAX_PATH + 512];
	TASKDIALOG_BUTTON buttons[3];
	TASKDIALOGCONFIG tdc;
	SYSTEMTIME utc, local;
	LPCTSTR pch;
	int button = LATER_BUTTON;

	if (header->cchFile) {
		StringCchCopyN(name, ARRLEN(name), (LPCTSTR)(header + 1), header->cchFile);
		pch = lstrrchr(name, _T('\\'));
		if (pch)
			StringCchCopy(name, ARRLEN(name), pch + 1);
	} else
		StringCchCopy(name, ARRLEN(name), GetString(IDS_RECOVERY_NEW_DOCUMENT));
	*date = *time = _T('\0');
	if (FileTimeToSystemTime(&header->saved, &utc) && SystemTimeToTzSpecificLocalTime(NULL, &utc, &local)) {
		GetDateFormatEx(LOCALE_NAME_USER_DEFAULT, DATE_LONGDATE, &local, NULL, date, ARRLEN(date), NULL);
		GetTimeFormatEx(LOCALE_NAME_USER_DEFAULT, TIME_NOSECONDS, &local, NULL, time, ARRLEN(time));
	}
	StringCchPrintf(content, ARRLEN(content), GetString(IDS_RECOVERY_DETAILS), name, date, time);

	buttons[0].nButtonID = RECOVER_BUTTON;
	buttons[0].pszButtonText = GetString(IDS_RECOVERY_RECOVER);
	buttons[1].nButtonID = DELETE_BUTTON;
	buttons[1].pszButtonText = GetString(IDS_RECOVERY_DELETE);
	buttons[2].nButtonID = LATER_BUTTON;
	buttons[2].pszButtonText = GetString(IDS_RECOVERY_LATER);
	ZeroMemory(&tdc, sizeof(tdc));
	tdc.cbSize = sizeof(tdc);
	tdc.hwndParent = hwnd;
	tdc.dwFlags = TDF_ALLOW_DIALOG_CANCELLATION | TDF_POSITION_RELATIVE_TO_WINDOW;
	tdc.pszWindowTitle = GetString(STR_METAPAD);
	tdc.pszMainIcon = TD_INFORMATION_ICON;
	tdc.pszMainInstruction = GetString(IDS_RECOVERY_QUESTION);
	tdc.pszContent = content;
	tdc.cButtons = ARRLEN(buttons);
	tdc.pButtons = buttons;
	tdc.nDefaultButton = RECOVER_BUTTON;
	if (FAILED(TaskDialogIndirect(&tdc, &button, NULL, NULL)) || button == IDCANCEL)
		button = LATER_BUTTON;
	return button;
}

/**
 * Offers the copies that Metapad X processes no longer running left behind, newest first.
 * Called a moment after Metapad X starts (IDT_RECOVERY_OFFER), once its document has loaded.
 */
void OfferRecovery(void)
{
	TCHAR folder[MAX_PATH + 1], pattern[MAX_PATH + 8], paths[RECOVERY_MAX_OFFER][MAX_PATH + 1];
	FILETIME saved[RECOVERY_MAX_OFFER];
	WIN32_FIND_DATA fd;
	HANDLE find, file;
	LPBYTE data;
	int count = 0, i, j, button;

	KillTimer(hwnd, IDT_RECOVERY_OFFER);
	if (!IsWindowEnabled(hwnd)) {	//a document is loading: ask once it has
		SetTimer(hwnd, IDT_RECOVERY_OFFER, 500, NULL);
		return;
	}
	if (!RecoveryFolder(folder, ARRLEN(folder)) || FAILED(StringCchPrintf(pattern, ARRLEN(pattern), _T("%s\\*.mpxr"), folder)))
		return;
	if ((find = FindFirstFile(pattern, &fd)) == INVALID_HANDLE_VALUE)
		return;
	do {
		if (count >= RECOVERY_MAX_OFFER || (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) ||
				FAILED(StringCchPrintf(paths[count], MAX_PATH + 1, _T("%s\\%s"), folder, fd.cFileName)) ||
				(*szOwnCopy && lstrcmpi(paths[count], szOwnCopy) == 0))
			continue;
		saved[count] = fd.ftLastWriteTime;
		for (i = count; i > 0 && CompareFileTime(&saved[i - 1], &saved[i]) < 0; i--) {	//newest first
			FILETIME ft = saved[i];
			TCHAR tmp[MAX_PATH + 1];

			saved[i] = saved[i - 1]; saved[i - 1] = ft;
			StringCchCopy(tmp, ARRLEN(tmp), paths[i]);
			StringCchCopy(paths[i], MAX_PATH + 1, paths[i - 1]);
			StringCchCopy(paths[i - 1], MAX_PATH + 1, tmp);
		}
		count++;
	} while (FindNextFile(find, &fd));
	FindClose(find);

	for (j = 0; j < count; j++) {
		// Opened without sharing while it is offered, so that another Metapad X starting now skips it.
		file = CreateFile(paths[j], GENERIC_READ, 0, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
		if (file == INVALID_HANDLE_VALUE)
			continue;
		data = ReadCopy(file);
		if (!data || OwnerRuns((const RecoveryHeader*)data)) {
			CloseHandle(file);
			if (data) HeapFree(GetProcessHeap(), 0, data);
			continue;
		}
		button = AskAboutCopy((const RecoveryHeader*)data);
		CloseHandle(file);
		if (button == RECOVER_BUTTON) {
			if (!HasDocument()) {
				PutText((const RecoveryHeader*)data);
				if (OwnCopy() && !MoveFileEx(paths[j], szOwnCopy, MOVEFILE_REPLACE_EXISTING))
					DeleteFile(paths[j]);
				if (!options.bKeepRecovery || !bDirtyFile)
					DeleteOwnCopy();
			} else if (!RecoverInNewWindow(paths[j]))
				ReportLastError();
		} else if (button == DELETE_BUTTON)
			DeleteFile(paths[j]);
		HeapFree(GetProcessHeap(), 0, data);
	}
}
