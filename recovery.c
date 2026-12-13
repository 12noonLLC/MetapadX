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
 * @brief Recovers unsaved text after Metapad X or Windows stops (Settings > Files, "Keep unsaved
 * text to recover after a crash").
 *
 * While the document has changes that aren't saved, Metapad X keeps a copy of its text in a
 * recovery file: a few seconds after the last change, written on a thread of its own. The copy
 * goes away when the document is saved or another one takes its place, and when Metapad X exits:
 * the person was asked about saving the changes, and text they chose not to save is gone. So the
 * copies that are left are of text that nobody was asked about, or that they didn't answer for,
 * because Metapad X or Windows stopped.
 *
 * A Metapad X that starts without a file opens the copies left by those no longer running: the
 * newest in its own window, and each of the others in a new one (/r). The text is unsaved, for the
 * file it was for, and a message says that it was recovered. A Metapad X that starts with a file,
 * or for File > New Window (/n), leaves the copies alone.
 *
 * Copies are kept in %LOCALAPPDATA%\Metapad X\Recovery, or in portable mode in a Recovery
 * folder beside the INI file. Each is named for the process it belongs to: its ID, and when it
 * started. A Metapad X takes a copy over by renaming it.
 */

#include "pch.h"

#define RECOVERY_MAGIC		0x5258504D	//"MPXR"
#define RECOVERY_VERSION	1
#define RECOVERY_DELAY		3000		//ms after the last change before the text is copied
#define RECOVERY_MAX_WAIT	30000		//ms of changes without a pause before it is copied anyway
#define RECOVERY_MAX_OPEN	16			//copies opened at one start

/** The start of a recovery file. The document's path follows it, then its text, in TCHARs. */
typedef struct {
	DWORD magic;
	DWORD version;		//RECOVERY_VERSION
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
static BOOL bOpening = FALSE;			//a copy's text is being put in the editor
static BOOL bTellRecovered = FALSE;		//the document's text was recovered, and the person hasn't been told
static FILETIME ftRecovered;			//when its text was copied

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
	if (!bOpening)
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

/** Metapad X exits: the person saved the changes or chose not to, so there's nothing to recover. */
void FreeRecovery(void)
{
	DeleteOwnCopy();
}

/** Whether the process that a copy is named for (OwnCopy) still runs. */
static BOOL OwnerRuns(LPCTSTR path)
{
	FILETIME created, exited, kernel, user;
	ULARGE_INTEGER started;
	DWORD pid, code = 0;
	LPCTSTR name = lstrrchr(path, _T('\\'));
	LPTSTR end;
	HANDLE process;
	BOOL runs;

	pid = _tcstoul(name ? name + 1 : path, &end, 10);
	if (*end != _T('-'))
		return FALSE;
	started.QuadPart = _tcstoui64(end + 1, &end, 16);
	if (pid == GetCurrentProcessId())
		return TRUE;
	if ((process = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid)) == NULL)
		return GetLastError() == ERROR_ACCESS_DENIED;	//a process we may not look at, perhaps an elevated Metapad X
	runs = GetExitCodeProcess(process, &code) && code == STILL_ACTIVE &&
		GetProcessTimes(process, &created, &exited, &kernel, &user) &&
		created.dwHighDateTime == started.HighPart && created.dwLowDateTime == started.LowPart;
	CloseHandle(process);
	return runs;
}

/** Renames an open file. FALSE if there is a file with that name. */
static BOOL RenameOpenFile(HANDLE file, LPCTSTR path)
{
	DWORD cb = lstrlen(path) * sizeof(TCHAR);
	FILE_RENAME_INFO* info = (FILE_RENAME_INFO*)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(FILE_RENAME_INFO) + cb);
	BOOL ok;

	if (!info)
		return FALSE;
	info->FileNameLength = cb;
	memcpy(info->FileName, path, cb);
	ok = SetFileInformationByHandle(file, FileRenameInfo, info, sizeof(FILE_RENAME_INFO) + cb);
	HeapFree(GetProcessHeap(), 0, info);
	return ok;
}

/**
 * Reads a recovery file whole.
 *
 * @param[in] own The name to take the file over with, or NULL to leave it. Only one Metapad X at a
 * time can have the file open to rename it, so two that start together don't open the same text.
 * @return The contents, which start with a RecoveryHeader that has been checked; free them with
 * HeapFree(GetProcessHeap()). NULL if the file can't be read or taken over, or isn't a recovery file.
 */
static LPBYTE ReadCopy(LPCTSTR path, LPCTSTR own)
{
	HANDLE file;
	LARGE_INTEGER size;
	RecoveryHeader* header;
	LPBYTE data;
	DWORD read = 0;
	ULONGLONG need;

	file = CreateFile(path, GENERIC_READ | (own ? DELETE : 0), FILE_SHARE_READ | (own ? 0 : FILE_SHARE_DELETE), NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
	if (file == INVALID_HANDLE_VALUE)
		return NULL;
	if (!GetFileSizeEx(file, &size) || size.QuadPart < (LONGLONG)sizeof(RecoveryHeader) || size.QuadPart > MAXDWORD ||
			(data = (LPBYTE)HeapAlloc(GetProcessHeap(), 0, (SIZE_T)size.QuadPart)) == NULL) {
		CloseHandle(file);
		return NULL;
	}
	header = (RecoveryHeader*)data;
	need = sizeof(RecoveryHeader);
	if (ReadFile(file, data, (DWORD)size.QuadPart, &read, NULL) && read == (DWORD)size.QuadPart &&
			header->magic == RECOVERY_MAGIC && header->version == RECOVERY_VERSION && header->charSize == sizeof(TCHAR) &&
			header->cchFile < MAX_PATH * 4 &&
			(need += ((ULONGLONG)header->cchFile + header->cchText) * sizeof(TCHAR)) == (ULONGLONG)size.QuadPart &&
			(!own || RenameOpenFile(file, own))) {
		CloseHandle(file);
		return data;
	}
	CloseHandle(file);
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
			WatchFileSince(&header->saved);	//saving asks first if the file has changed since
		}
	}
	bLoading = FALSE;
	FREE(text);
	UpdateCaption();
	UpdateStatus(TRUE);	//the text differs from the new document's: unsaved
}

/**
 * Opens a copy's text in this window, which has a new document (at the start, and for the command
 * line's /r), and takes the copy over.
 * @return FALSE if it isn't a copy that can be read, or another Metapad X has taken it.
 */
BOOL RecoverFrom(LPCTSTR path)
{
	LPBYTE data;
	LPCTSTR own = OwnCopy();

	if (!own || (data = ReadCopy(path, own)) == NULL)
		return FALSE;
	bOpening = TRUE;	//the new document it starts from has no changes, but the copy stays
	PutText((const RecoveryHeader*)data);
	bOpening = FALSE;
	bTellRecovered = TRUE;
	ftRecovered = ((const RecoveryHeader*)data)->saved;
	HeapFree(GetProcessHeap(), 0, data);
	if (!options.bKeepRecovery)
		DeleteOwnCopy();
	return TRUE;
}

/** Once the window shows its text: if it was recovered, tells the person. */
void TellRecovered(void)
{
	TCHAR title[MAX_PATH + 100], text[MAXSTRING], date[80], time[80];
	SYSTEMTIME utc, local;
	LPCTSTR name = lstrrchr(SCNUL(szFile), _T('\\'));

	if (!bTellRecovered)
		return;
	bTellRecovered = FALSE;
	*date = *time = _T('\0');
	if (FileTimeToSystemTime(&ftRecovered, &utc) && SystemTimeToTzSpecificLocalTime(NULL, &utc, &local)) {
		GetDateFormatEx(LOCALE_NAME_USER_DEFAULT, DATE_LONGDATE, &local, NULL, date, ARRLEN(date), NULL);
		GetTimeFormatEx(LOCALE_NAME_USER_DEFAULT, TIME_NOSECONDS, &local, NULL, time, ARRLEN(time));
	}
	if (SCNUL(szFile)[0])
		StringCchPrintf(title, ARRLEN(title), GetString(IDS_RECOVERED_FILE), name ? name + 1 : szFile);
	else
		StringCchCopy(title, ARRLEN(title), GetString(IDS_RECOVERED_TEXT));
	StringCchPrintf(text, ARRLEN(text), GetString(IDS_RECOVERED_DETAILS), date, time);
	UpdateWindow(hwnd);	//the text shows behind the message
	TaskDialog(hwnd, NULL, GetString(STR_METAPAD), title, text, TDCBF_OK_BUTTON, TD_INFORMATION_ICON, NULL);
	SetFocus(client);
}

/** Starts another Metapad X to open a copy's text (/r), for this window has one already. */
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

/**
 * Opens the text that Metapad X processes no longer running left unsaved: the newest in this
 * window, which has started without a file, and each of the others in a new one.
 */
void OpenUnsavedText(void)
{
	TCHAR folder[MAX_PATH + 1], pattern[MAX_PATH + 8], paths[RECOVERY_MAX_OPEN][MAX_PATH + 1];
	FILETIME saved[RECOVERY_MAX_OPEN];
	WIN32_FIND_DATA fd;
	HANDLE find;
	LPBYTE data;
	BOOL opened = FALSE, empty;
	int count = 0, i, j;

	if (!RecoveryFolder(folder, ARRLEN(folder)) || FAILED(StringCchPrintf(pattern, ARRLEN(pattern), _T("%s\\*.mpxr"), folder)))
		return;
	if ((find = FindFirstFile(pattern, &fd)) == INVALID_HANDLE_VALUE)
		return;
	do {
		if (count >= RECOVERY_MAX_OPEN || (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) ||
				FAILED(StringCchPrintf(paths[count], MAX_PATH + 1, _T("%s\\%s"), folder, fd.cFileName)) || OwnerRuns(paths[count]))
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
		if ((data = ReadCopy(paths[j], NULL)) == NULL)
			continue;
		empty = ((const RecoveryHeader*)data)->cchText == 0;
		HeapFree(GetProcessHeap(), 0, data);
		if (empty)
			DeleteFile(paths[j]);	//all the text was deleted: nothing to open
		else if (!opened)
			opened = RecoverFrom(paths[j]);
		else
			RecoverInNewWindow(paths[j]);
	}
}
