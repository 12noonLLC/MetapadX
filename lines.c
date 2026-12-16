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
 * @file lines.c
 * @brief Lines as Metapad X counts them: a line is text up to a line ending (CR, LF, or CRLF).
 *
 * With word wrap on, a line too long for the window takes several rows on screen, and the Rich
 * Edit control counts each row as a line (EM_EXLINEFROMCHAR, EM_LINEINDEX, and EM_GETLINECOUNT).
 * How a line wraps depends on the window's width, so that can't change what Metapad X calls a
 * line: the status bar, the gutter, Go To Line, bookmarks, and the commands that work on whole
 * lines all count lines here.
 *
 * With word wrap off, a row is a line, and these ask the editor. With it on, they look the line
 * up among the line endings, which are found once after each change to the text.
 */

#include "pch.h"

#define LINES_CHUNK	0x8000	//characters read from the editor at a time while finding the line endings

/** A line ending: where it is, and where the line after it starts (after the LF of a CRLF). */
typedef struct {
	LONG end, next;
} LineBreak;

static LineBreak* breaks = NULL;	//the line endings, in order
static LONG nBreaks = 0, nBreaksMax = 0;
static LONG lBreaksChars = -1;		//the text's length when they were found; -1: not found since the text changed
static LPTSTR chunk = NULL;
static BOOL bFinding = FALSE;		//while they're found: the editor's messages may ask for them (the gutter)

/** The editor's text changed: the line endings will be found again when they're needed. */
void LinesTextChanged(void)
{
	lBreaksChars = -1;
}

void FreeLines(void)
{
	FREE(breaks);
	FREE(chunk);
	nBreaks = nBreaksMax = 0;
	lBreaksChars = -1;
}

static BOOL AddBreak(LONG end)
{
	if (nBreaks == nBreaksMax) {
		LONG max = nBreaksMax ? nBreaksMax * 2 : 1024;
		LineBreak* more = (LineBreak*)(breaks ? HeapReAlloc(globalHeap, 0, breaks, max * sizeof(*breaks)) : HeapAlloc(globalHeap, 0, max * sizeof(*breaks)));

		if (!more)
			return FALSE;
		breaks = more;
		nBreaksMax = max;
	}
	breaks[nBreaks].end = end;
	breaks[nBreaks].next = end + 1;
	nBreaks++;
	return TRUE;
}

/** Finds the line endings, if the text changed since they were found. FALSE if it can't. */
static BOOL KnowBreaks(void)
{
	TEXTRANGE tr;
	LONG chars = (LONG)GetTextChars(NULL), cp, n, i;
	TCHAR c, prev = _T('\0');

	if (chars == lBreaksChars)
		return TRUE;
	if (bFinding)
		return FALSE;
	if (!chunk && (chunk = (LPTSTR)HeapAlloc(globalHeap, 0, (LINES_CHUNK + 1) * sizeof(TCHAR))) == NULL)
		return FALSE;
	bFinding = TRUE;
	nBreaks = 0;
	for (cp = 0; cp < chars; cp += n) {
		tr.chrg.cpMin = cp;
		tr.chrg.cpMax = MIN(cp + LINES_CHUNK, chars);
		tr.lpstrText = chunk;
		if ((n = (LONG)SendMessage(client, EM_GETTEXTRANGE, 0, (LPARAM)&tr)) <= 0)
			break;
		for (i = 0; i < n; prev = c, i++) {
			c = chunk[i];
			if (c == _T('\n') && prev == _T('\r'))
				breaks[nBreaks - 1].next = cp + i + 1;	//the LF of a CRLF: one line ending
			else if ((c == _T('\r') || c == _T('\n')) && !AddBreak(cp + i)) {
				bFinding = FALSE;
				return FALSE;
			}
		}
	}
	bFinding = FALSE;
	lBreaksChars = chars;
	return TRUE;
}

static BOOL UseRows(void)
{
	return !bWordWrap || !KnowBreaks();
}

/**
 * Where a row starts (EM_LINEINDEX), or -1 if there is no such row. Right after its text is replaced,
 * the Rich Edit control has laid out only the first rows of a long text, and answers -1 for the
 * others, as it does for a row it hasn't: counting the rows (EM_GETLINECOUNT) lays them all out.
 */
static LONG RowStart(LONG row)
{
	LONG cp = (LONG)SendMessage(client, EM_LINEINDEX, (WPARAM)row, 0);

	if (cp < 0 && row >= 0 && row < (LONG)SendMessage(client, EM_GETLINECOUNT, 0, 0))
		cp = (LONG)SendMessage(client, EM_LINEINDEX, (WPARAM)row, 0);
	return cp;
}

/** The line that the character at cp is on (0 is the first), or, if cp is negative, where the selection starts. */
LONG LineFromChar(LONG cp)
{
	LONG lo = 0, hi, mid;

	if (cp < 0) {
		CHARRANGE cr;

		SendMessage(client, EM_EXGETSEL, 0, (LPARAM)&cr);
		cp = cr.cpMin;
	}
	if (UseRows())
		return (LONG)SendMessage(client, EM_EXLINEFROMCHAR, 0, (LPARAM)cp);
	for (hi = nBreaks; lo < hi; ) {	//the line endings that the line after them starts at or before cp
		mid = lo + (hi - lo) / 2;
		if (breaks[mid].next <= cp)
			lo = mid + 1;
		else
			hi = mid;
	}
	return lo;
}

/** Where a line starts, or -1 if there is no such line. */
LONG LineStartChar(LONG line)
{
	if (UseRows())
		return RowStart(line);
	if (line < 0 || line > nBreaks)
		return -1;
	return line ? breaks[line - 1].next : 0;
}

/** Where a line ends: its line ending, or the end of the text. -1 if there is no such line. */
LONG LineEndChar(LONG line)
{
	LONG start;

	if (UseRows()) {
		if ((start = RowStart(line)) < 0)
			return -1;
		return start + (LONG)SendMessage(client, EM_LINELENGTH, (WPARAM)start, 0);
	}
	if (line < 0 || line > nBreaks)
		return -1;
	return line < nBreaks ? breaks[line].end : lBreaksChars;
}

/** The number of lines: one more than the line endings. */
LONG CountLines(void)
{
	if (UseRows())
		return (LONG)SendMessage(client, EM_GETLINECOUNT, 0, 0);
	return nBreaks + 1;
}

/** Whether cp is where a line starts, and not where the editor wrapped one onto another row. */
BOOL IsLineStart(LONG cp)
{
	return LineStartChar(LineFromChar(cp)) == cp;
}
