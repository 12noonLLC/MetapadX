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
 * @file tail.c
 * @brief Tail mode (File > Tail, the toolbar's Tail button, and /t on the command line): the
 *        document follows its file's end as another program adds to it, as `tail -f` does.
 *
 * In tail mode the document is read-only, so a change to the file never meets unsaved changes:
 * Rich Edit's read-only style stops typing, the commands that change the text are grayed and turned
 * away (TailBlocksCommand), and EditProc turns away the messages that change it (TailBlocksEdits). Once a second the file is checked (file_watch.c, on a thread of its own). When the file has
 * grown, only what was added is read and put at the end of the text, so that a long log doesn't
 * load again each time; when it shrank, was rewritten, or its new text doesn't fit the document's
 * line endings, the whole file loads again. Either way the caret goes to the end.
 *
 * The end of what was added may be the middle of a character, or a CR whose LF isn't written yet:
 * those bytes wait for the next change (TailBytesToKeep).
 *
 * Opening another file, or a new one, turns tail mode off.
 */

#include "pch.h"

#define TAIL_INTERVAL 1000	//how often the file is checked, in milliseconds

static BOOL bTail = FALSE;
static BOOL bWriting = FALSE;	//while tail mode puts what was added at the end
static DWORD nTailBytes = 0;	//how much of the file the document has, in bytes from its start

/** Whether the document is in tail mode. */
BOOL IsTailing(void)
{
	return bTail;
}

/** Whether the editor turns away a change to its text (EditProc): in tail mode, all but tail mode's own. */
BOOL TailBlocksEdits(void)
{
	return bTail && !bWriting;
}

/** The commands that change the text, which tail mode grays and turns away. */
static const WORD editCommands[] = {
	ID_MYEDIT_UNDO, ID_MYEDIT_REDO, ID_MYEDIT_CUT, ID_MYEDIT_PASTE, ID_MYEDIT_DELETE, ID_PASTE_MUL,
	ID_PASTE_HEX, ID_PASTE_B64, ID_REPLACE, ID_DATE_TIME, ID_DATE_TIME_LONG, ID_DATE_TIME_CUSTOM,
	ID_DATE_TIME_CUSTOM2, ID_INSERT_TEXT, ID_INSERT_FILE, ID_INDENT, ID_UNINDENT, ID_QUOTE, ID_STRIPCHAR,
	ID_STRIP_TRAILING_WS, ID_STRIP_CR, ID_STRIP_CR_SPACE, ID_LINES_DUPLICATE, ID_LINES_DELETE,
	ID_LINES_UP, ID_LINES_DOWN, ID_LINES_SORT, ID_LINES_UNIQUE, ID_MAKE_UPPER, ID_MAKE_LOWER,
	ID_MAKE_INVERSE, ID_MAKE_TITLE, ID_MAKE_SENTENCE, ID_MAKE_OEM, ID_MAKE_ANSI, ID_TABIFY, ID_UNTABIFY,
	ID_COMMIT_WORDWRAP, ID_SHIFT_DELETE, ID_SHIFT_ENTER, ID_CONTROL_SHIFT_ENTER,
	ID_MACRO_1, ID_MACRO_2, ID_MACRO_3, ID_MACRO_4, ID_MACRO_5, ID_MACRO_6, ID_MACRO_7, ID_MACRO_8,
	ID_MACRO_9, ID_MACRO_10,
};

/** Whether a command is turned away before it starts: in tail mode, one that changes the text. */
BOOL TailBlocksCommand(WORD id)
{
	int i;

	if (!TailBlocksEdits())
		return FALSE;
	for (i = 0; i < (int)ARRLEN(editCommands); i++) {
		if (editCommands[i] == id)
			return TRUE;
	}
	return FALSE;
}

/** Grays a menu's commands that change the text, in tail mode (WM_INITMENUPOPUP). */
void TailGrayCommands(HMENU menu)
{
	int i;

	if (!bTail)
		return;
	for (i = 0; i < (int)ARRLEN(editCommands); i++)
		EnableMenuItem(menu, editCommands[i], MF_BYCOMMAND | MF_GRAYED);
}

/**
 * How many bytes at the end of some text read from a file must wait for more: the start of a
 * character whose other bytes aren't written yet, or, with Windows line endings, a CR whose LF
 * may be. Decoded now, they would turn into a wrong character or a line ending too many. An ANSI
 * file may be UTF-8 that was all ASCII so far, so the start of a UTF-8 character waits there too.
 * @param enc The file's encoding (FC_ENC_).
 * @param lfmt The document's line endings (FC_LFMT_).
 */
DWORD TailBytesToKeep(const BYTE* buf, DWORD len, WORD enc, WORD lfmt)
{
	DWORD keep = 0, j, need;
	WORD unit;
	BYTE b;

	if (enc == FC_ENC_UTF16 || enc == FC_ENC_UTF16BE) {
		keep = len & 1;	//half a UTF-16 unit
		if (len - keep >= 2) {
			unit = enc == FC_ENC_UTF16 ? (WORD)(buf[len-keep-2] | buf[len-keep-1] << 8) : (WORD)(buf[len-keep-2] << 8 | buf[len-keep-1]);
			if (IS_HIGH_SURROGATE(unit) || (lfmt == FC_LFMT_DOS && unit == _T('\r')))
				keep += 2;
		}
		return keep;
	}
	if (enc == FC_ENC_UTF8 || enc == FC_ENC_ANSI) {
		for (j = 1; j <= 3 && j <= len; j++) {
			b = buf[len - j];
			if ((b & 0xC0) == 0x80)
				continue;	//a continuation byte: its lead byte is further back
			if (b >= 0xC0) {
				need = b >= 0xF0 ? 4 : b >= 0xE0 ? 3 : 2;
				if (need > j)
					keep = j;
			}
			break;
		}
	}
	if (lfmt == FC_LFMT_DOS && len > keep && buf[len - keep - 1] == '\r')
		keep++;
	return keep;
}

/** Puts the caret at the end of the text, and the end in view. */
static void GoToEnd(void)
{
	CHARRANGE cr;

	cr.cpMin = cr.cpMax = (LONG)GetTextChars(NULL);
	SetSelection(cr);
	SendMessage(client, EM_SCROLLCARET, 0, 0);
}

/**
 * Reads what was added to the file since the document has it, and puts it at the end of the text.
 * @return FALSE if the file has to load again instead: it shrank, or its new text doesn't fit.
 */
static BOOL AppendToEnd(void)
{
	HANDLE file;
	FileStamp stamp;
	LPBYTE buf;
	DWORD fmt = nFormat, want, got = 0, use, chars, nCR, nLF, nStrays, nSub;
	WORD enc = (nFormat >> 31) ? FC_ENC_CODEPAGE : (WORD)nFormat, lfmt = (WORD)((nFormat >> 16) & 0xfff), found;
	BOOL binary = FALSE, dirty = TRUE;
	CHARRANGE cr;

	if (enc == FC_ENC_BIN || lfmt == FC_LFMT_MIXED)
		return FALSE;
	file = CreateFile(szFile, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
	if (file == INVALID_HANDLE_VALUE)
		return TRUE;	//gone for a moment, as when a program saves by writing it again: the next check sees
	if (!StampOpenFile(file, &stamp) || stamp.sizeHigh || stamp.sizeLow < nTailBytes) {
		CloseHandle(file);
		return FALSE;
	}
	want = stamp.sizeLow - nTailBytes;
	if (!want) {	//the same size: only its time changed
		CloseHandle(file);
		WatchFile(&stamp);
		return TRUE;
	}
	if ((buf = (LPBYTE)HeapAlloc(globalHeap, 0, want + 2 * sizeof(TCHAR))) == NULL) {
		CloseHandle(file);
		return TRUE;
	}
	if (SetFilePointer(file, (LONG)nTailBytes, NULL, FILE_BEGIN) == INVALID_SET_FILE_POINTER || !ReadFile(file, buf, want, &got, NULL))
		got = 0;
	CloseHandle(file);

	use = got - TailBytesToKeep(buf, got, enc, lfmt);
	if (use && enc == FC_ENC_ANSI) {
		buf[use] = 0;
		if (IsTextUTF8(buf)) {	//UTF-8 in a file that was all ASCII so far: LoadFile finds its encoding again
			FREE(buf);
			return FALSE;
		}
	}
	if (use) {
		chars = DecodeText(&buf, use, &fmt, &dirty);
		if (chars) {
			found = GetLineFmt((LPCTSTR)buf, chars, lfmt, &nCR, &nLF, &nStrays, &nSub, &binary);
			if (binary || ((nCR || nLF) && found != lfmt)) {
				FREE(buf);
				return FALSE;	//another kind of line ending, or a binary file: LoadFile sorts it out
			}
			cr.cpMin = cr.cpMax = (LONG)GetTextChars(NULL);
			SetSelection(cr);
			bWriting = TRUE;
			SendMessage(client, EM_REPLACESEL, FALSE, (LPARAM)buf);	//not undoable: the file has it
			bWriting = FALSE;
		}
		nTailBytes += use;
	}
	FREE(buf);
	WatchFile(&stamp);	//what's kept back waits for the file's next change
	UpdateSavedInfo();
	UpdateStatus(TRUE);
	return TRUE;
}

/**
 * Loads the file again, without the warnings LoadFile gives (a large file, mixed line endings, a
 * binary file): they would stop tail mode with a message, again and again.
 */
static void ReloadQuietly(void)
{
	BOOL warn = options.bWarningPrompts;

	options.bWarningPrompts = FALSE;
	ReloadFile();
	options.bWarningPrompts = warn;
}

/** The file changed (file_watch.c): adds what was added, or loads it again, and goes to the end. */
void TailFileChanged(void)
{
	if (!bTail || bLoading)
		return;
	if (!AppendToEnd())
		ReloadQuietly();
	GoToEnd();
}

/** The tail timer (IDT_TAIL): checks the file. */
void TailTimer(void)
{
	if (bTail)
		CheckWatchedFile();
}

/**
 * The document's file loaded (LoadFile).
 * @param sameFile Whether it is the file the document had: tail mode stays on only for that.
 * @param bytes The file's size as it was read.
 */
void TailFileLoaded(BOOL sameFile, DWORD bytes)
{
	nTailBytes = bytes;
	if (!sameFile)
		StopTail();
}

/**
 * Turns tail mode on: the document is read-only, and the caret goes to the end. A document with
 * unsaved changes, or whose file changed outside the window, loads its file again; otherwise it is
 * the file, and only the file's size is needed.
 */
void StartTail(void)
{
	WIN32_FILE_ATTRIBUTE_DATA data;

	if (bTail || !SCNUL(szFile)[0])
		return;
	UpdateStatus(TRUE);	//bDirtyFile is worked out with the status bar
	if (bDirtyFile || WatchedFileChanged() || !GetFileAttributesEx(szFile, GetFileExInfoStandard, &data) || data.nFileSizeHigh)
		ReloadFile();	//the file as it is, and its size (TailFileLoaded)
	else
		nTailBytes = data.nFileSizeLow;
	if (!SCNUL(szFile)[0])
		return;
	bTail = TRUE;
	SendMessage(client, EM_SETREADONLY, TRUE, 0);
	GoToEnd();
	SetTimer(hwnd, IDT_TAIL, TAIL_INTERVAL, NULL);
	UpdateStatus(TRUE);
}

/** Turns tail mode off: the document can be edited again. */
void StopTail(void)
{
	if (!bTail)
		return;
	bTail = FALSE;
	KillTimer(hwnd, IDT_TAIL);
	SendMessage(client, EM_SETREADONLY, FALSE, 0);
	UpdateStatus(TRUE);
}

/** File > Tail, and the Tail button: turns tail mode on or off. Unsaved changes are given up only if the person says so. */
void ToggleTail(void)
{
	static const WORD ids[] = { IDS_TAIL_DISCARD };

	if (bTail) {
		StopTail();
		return;
	}
	if (!SCNUL(szFile)[0])
		return;
	UpdateStatus(TRUE);
	if (bDirtyFile && AskAboutFile(IDS_TAIL_QUESTION, IDS_TAIL_DETAILS, ids, ARRLEN(ids), TDCBF_CANCEL_BUTTON) != IDS_TAIL_DISCARD)
		return;
	StartTail();
}
