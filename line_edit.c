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
 * @file line_edit.c
 * @brief The Edit > Block commands on whole lines: Duplicate Lines, Delete Line, Move Lines Up and
 *        Down, Sort Lines, and Remove Duplicate Lines.
 *
 * Each command works out which of the lines it changes come where (some twice, or not at all), and
 * puts them in place of the old ones in one step, so that one Undo takes it back. The bookmarks go
 * with their lines.
 *
 * Duplicate, Delete, and Move work on the lines the selection touches, and Sort and Remove Duplicates on
 * the same ones, or on the whole text if nothing is selected. Lines are as lines.c counts them.
 */

#include "pch.h"

typedef struct {
	LPCTSTR text;
	LONG len;
} Line;

typedef int (*CompareLines)(const Line* a, const Line* b);

/**
 * Finds the lines in text, which starts with the document's line first and has count of them.
 * The line endings are looked for here, for asking the editor about each line takes minutes when
 * there are hundreds of thousands. If that finds another number of lines, the editor is asked:
 * with word wrap off, it also ends a line at a few characters that are not line endings.
 */
static void FindLines(LPCTSTR text, LONG first, LONG count, Line* lines)
{
	LPCTSTR p = text;
	LONG i = 0, start;

	for (;;) {
		lines[i].text = p;
		while (*p && *p != _T('\r') && *p != _T('\n'))
			p++;
		lines[i].len = (LONG)(p - lines[i].text);
		i++;
		if (!*p || i == count)
			break;
		p += p[0] == _T('\r') && p[1] == _T('\n') ? 2 : 1;
	}
	if (i == count && !*p)
		return;
	start = LineStartChar(first);
	for (i = 0; i < count; i++) {
		lines[i].text = text + LineStartChar(first + i) - start;
		lines[i].len = LineEndChar(first + i) - LineStartChar(first + i);
	}
}

/** The order of words in the person's language, with the numbers in them in order too: file2, file10. */
static int CompareWords(const Line* a, const Line* b)
{
	int order;

	if (!a->len || !b->len)
		return a->len - b->len;
	order = CompareStringEx(LOCALE_NAME_USER_DEFAULT, SORT_STRINGSORT | SORT_DIGITSASNUMBERS, a->text, a->len, b->text, b->len, NULL, NULL, 0);
	return order ? order - CSTR_EQUAL : 0;
}

/** An order that puts the same lines together, character for character. */
static int CompareText(const Line* a, const Line* b)
{
	return a->len != b->len ? a->len - b->len : memcmp(a->text, b->text, a->len * sizeof(TCHAR));
}

/** Sorts the indexes in order by the lines they name. Equal lines keep their order. */
static void SortOrder(const Line* lines, LONG* order, LONG* spare, LONG n, CompareLines compare)
{
	LONG width, lo, mid, hi, i, j, k;

	for (width = 1; width < n; width *= 2) {
		for (lo = 0; lo + width < n; lo += width * 2) {
			mid = lo + width;
			hi = MIN(mid + width, n);
			if (compare(&lines[order[mid - 1]], &lines[order[mid]]) <= 0)
				continue;	//in order already
			CopyMemory(spare + lo, order + lo, (mid - lo) * sizeof(LONG));
			for (i = lo, j = mid, k = lo; i < mid; )
				order[k++] = j < hi && compare(&lines[spare[i]], &lines[order[j]]) > 0 ? order[j++] : spare[i++];
		}
	}
}

/**
 * Deletes the lines from first to last, with a line ending: the one after them, or if they end the
 * text, the one before them. The caret goes to the line that takes their place, in the same column
 * if that line is long enough. Bookmarks follow, as they do when any text is deleted.
 */
static void DeleteLines(LONG first, LONG last, LONG column)
{
	CHARRANGE cr;
	LONG line;

	if (last + 1 < CountLines()) {
		cr.cpMin = LineStartChar(first);
		cr.cpMax = LineStartChar(last + 1);
	} else {
		cr.cpMin = first > 0 ? LineEndChar(first - 1) : 0;
		cr.cpMax = LineEndChar(last);
	}
	if (cr.cpMin == cr.cpMax)
		return;		//there is no text
	SetSelection(cr);
	SendMessage(client, EM_REPLACESEL, (WPARAM)TRUE, (LPARAM)_T(""));
	LinesTextChanged();
	line = MIN(first, CountLines() - 1);
	cr.cpMin = cr.cpMax = MIN(LineStartChar(line) + column, LineEndChar(line));
	SetSelection(cr);
	SendMessage(client, EM_SCROLLCARET, 0, 0);
	QueueUpdateStatus();
}

/** Tells whether text has a line ending at i; there is none before the text or after it. */
static BOOL IsLineEndAt(LPCTSTR text, LONG len, LONG i)
{
	return i >= 0 && i < len && (text[i] == _T('\r') || text[i] == _T('\n'));
}

/**
 * Widens a selection to the whole lines it touches, for Indent, Unindent, Strip First Character,
 * Strip Trailing Whitespace, and Quote. Without a selection it is the caret's line. A selection
 * that only covers line endings comes back with its end before its start.
 * @param text The editor's text.
 * @param len The length of text.
 * @param cr The selection.
 * @return From the start of the first line to the line ending of the last, both within the text.
 */
CHARRANGE WholeLines(LPCTSTR text, LONG len, CHARRANGE cr)
{
	LONG i;
	if (cr.cpMin == cr.cpMax) {
		cr.cpMin--;
		cr.cpMax++;
	}
	if (cr.cpMin < 0)
		cr.cpMin = 0;
	for (i = cr.cpMin; i < len && IsLineEndAt(text, len, i); i++) ;
	for (; i > 0 && !IsLineEndAt(text, len, i - 1); i--) ;
	cr.cpMin = i;
	for (i = cr.cpMax; i > 0 && IsLineEndAt(text, len, i - 1); i--) ;
	for (; i < len && !IsLineEndAt(text, len, i); i++) ;
	cr.cpMax = min(i, len);
	return cr;
}

/**
 * Runs one of the commands.
 * @param command ID_LINES_DUPLICATE, ID_LINES_DELETE, ID_LINES_UP, ID_LINES_DOWN, ID_LINES_SORT, or ID_LINES_UNIQUE.
 */
void EditLines(WORD command)
{
	const BOOL bRearrange = command == ID_LINES_SORT || command == ID_LINES_UNIQUE;
	CHARRANGE cr = GetSelection(), range;
	HCURSOR hcur;
	TEXTRANGE tr;
	LPTSTR text = NULL, result = NULL, p;
	Line* lines = NULL;
	LONG *order = NULL, *moved = NULL, *spare = NULL;
	LONG first, last, caret, column, block, count, n, len, i, start;

	cr.cpMax = MIN(cr.cpMax, (LONG)GetTextChars(NULL));	//Select All may count the end of the text as a character
	cr.cpMin = MIN(cr.cpMin, cr.cpMax);
	first = caret = LineFromChar(cr.cpMin);
	last = LineFromChar(cr.cpMax);
	column = cr.cpMin - LineStartChar(caret);
	if (bRearrange && cr.cpMin == cr.cpMax) {
		first = 0;
		last = CountLines() - 1;
		if (last > first && LineStartChar(last) == LineEndChar(last))
			last--;		//the empty line after the last line ending stays there
	} else if (last > first && cr.cpMax == LineStartChar(last))
		last--;		//the selection ends with the line before
	if (command == ID_LINES_DELETE) {
		DeleteLines(first, last, column);
		return;
	}
	block = LineStartChar(first);
	if (command == ID_LINES_UP && --first < 0)
		return;
	if (command == ID_LINES_DOWN && ++last >= CountLines())
		return;

	hcur = SetCursor(LoadCursor(NULL, IDC_WAIT));
	count = last - first + 1;
	range.cpMin = start = LineStartChar(first);
	range.cpMax = LineEndChar(last);
	text = (LPTSTR)HeapAlloc(globalHeap, HEAP_ZERO_MEMORY, ((SIZE_T)range.cpMax - start + 1) * sizeof(TCHAR));
	lines = (Line*)HeapAlloc(globalHeap, 0, count * sizeof(Line));
	order = (LONG*)HeapAlloc(globalHeap, 0, (SIZE_T)count * 2 * sizeof(LONG));
	moved = (LONG*)HeapAlloc(globalHeap, 0, count * sizeof(LONG));
	spare = (LONG*)HeapAlloc(globalHeap, 0, count * sizeof(LONG));
	if (!text || !lines || !order || !moved || !spare) {
		ReportLastError();
		goto done;
	}
	tr.chrg = range;
	tr.lpstrText = text;
	SendMessage(client, EM_GETTEXTRANGE, 0, (LPARAM)&tr);
	FindLines(text, first, count, lines);
	for (i = 0; i < count; i++)
		order[i] = moved[i] = i;

	//order: the line that comes at each place. moved: where each line went.
	n = count;
	switch (command) {
	case ID_LINES_DUPLICATE:
		n = count * 2;
		CopyMemory(order + count, order, count * sizeof(LONG));
		break;
	case ID_LINES_UP:
	case ID_LINES_DOWN:
		for (i = 0; i < count; i++)
			order[i] = (i + (command == ID_LINES_UP ? 1 : count - 1)) % count;
		break;
	case ID_LINES_SORT:
		SortOrder(lines, order, spare, count, CompareWords);
		break;
	case ID_LINES_UNIQUE:
		SortOrder(lines, order, spare, count, CompareText);
		for (i = 1; i < count; i++)	//a line like another one goes where the first of them is
			if (CompareText(&lines[order[i - 1]], &lines[order[i]]) == 0)
				moved[order[i]] = moved[order[i - 1]];
		for (i = n = 0; i < count; i++)
			if (moved[i] == i)
				order[n++] = i;
		break;
	}
	for (i = 0; i < n && i < count && order[i] == i; i++)
		;
	if (i == n && n == count)
		goto done;	//nothing to change

	for (i = n - 1; i >= 0; i--)
		spare[order[i]] = i;
	for (i = 0; i < count; i++)
		moved[i] = spare[moved[i]];
	for (i = len = 0; i < n; i++)
		len += lines[order[i]].len + 1;
	if ((result = p = (LPTSTR)HeapAlloc(globalHeap, 0, len * sizeof(TCHAR))) == NULL) {
		ReportLastError();
		goto done;
	}
	for (i = 0; i < n; i++) {
		CopyMemory(p, lines[order[i]].text, lines[order[i]].len * sizeof(TCHAR));
		p += lines[order[i]].len;
		*p++ = _T('\r');	//the editor's line ending
	}
	p[-1] = _T('\0');

	SendMessage(client, WM_SETREDRAW, (WPARAM)FALSE, 0);
	BookmarksBeforeSetText();
	BookmarksMoveLines(first, count, moved, n - count);
	SetSelection(range);
	SendMessage(client, EM_REPLACESEL, (WPARAM)TRUE, (LPARAM)result);
	LinesTextChanged();
	BookmarksAfterSetText();
	if (!bRearrange) {	//the same selection, in the lines' new place
		i = (command == ID_LINES_UP ? start : start + lines[command == ID_LINES_DOWN ? count - 1 : 0].len + 1) - block;
		if (command == ID_LINES_DUPLICATE)
			i = range.cpMax + 1 - start;
		cr.cpMin += i;
		cr.cpMax += i;
	} else if (cr.cpMin == cr.cpMax) {	//the caret stays on its line
		caret = caret < count ? moved[caret] : caret + n - count;
		cr.cpMin = cr.cpMax = LineStartChar(caret) + column;
	} else {
		cr.cpMin = start;
		cr.cpMax = start + len - 1;
	}
	SetSelection(cr);
	SendMessage(client, WM_SETREDRAW, (WPARAM)TRUE, 0);
	SendMessage(client, EM_SCROLLCARET, 0, 0);
	InvalidateRect(client, NULL, TRUE);
	QueueUpdateStatus();
done:
	FREE(text);
	FREE(lines);
	FREE(order);
	FREE(moved);
	FREE(spare);
	FREE(result);
	SetCursor(hcur);
}
