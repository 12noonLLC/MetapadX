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
 * @file bookmarks.c
 * @brief Bookmarks: lines marked to come back to (Edit > Bookmarks).
 *
 * Each bookmark is a Text Object Model range on the first character of its line (on an empty
 * line, its line break). The editor keeps a range on the same text as text before it is added or
 * deleted, as Word keeps its bookmarks, so a bookmark stays with its line through editing. Text
 * typed at the start of the line joins the range, at its start, so the bookmark goes by the
 * range's last character, the line's first character before the typing: a line break typed at
 * the start of the line moves the bookmark down with the line's text. After each change, a range
 * goes back to the first character of its bookmark's line. A bookmark whose line is deleted moves
 * to the line after it, and becomes one with that line's bookmark, if it has one.
 *
 * Lines are counted as the status bar, the gutter, and Go To Line count them (lines.c): a line
 * that word wrap puts on several rows is one line, so a bookmark stays on its line, and on the
 * line's first row, however wide the window is.
 *
 * The bookmarks of a file in the recent files list or the favorites are kept for the next time it
 * is opened (bookmark_store.c), as they are when it is saved and when another document takes its
 * place. So is the position in it: the caret's, and the first line in view. The gutter shows them (gutter.c).
 */

#include "pch.h"
#include <ole2.h>
#include <richole.h>
#include <tom.h>

static ITextRange** marks = NULL;	//the bookmarks, in no order
static int nMarks = 0, nMarksMax = 0;
static LONG* savedLines = NULL;		//the bookmarks' lines while the editor's text is replaced (WM_SETTEXT)
static int nReplacing = 0;			//how many BookmarksBeforeSetText are waiting for their BookmarksAfterSetText
static LPTSTR szMarksFile = NULL;	//the file the bookmarks are of, as the recent files list names it, once it is opened or saved

/**
 * Where a bookmark is: its range's last character, or, if the character it was on was deleted,
 * where that character was.
 */
static LONG MarkPosition(int i)
{
	long start = 0, end = 0;

	marks[i]->lpVtbl->GetStart(marks[i], &start);
	marks[i]->lpVtbl->GetEnd(marks[i], &end);
	return end > start ? end - 1 : start;
}

/** Puts a bookmark on the first character of the line that starts at cp. */
static void PlaceMark(int i, LONG cp)
{
	marks[i]->lpVtbl->SetRange(marks[i], cp, cp + 1);
}

static LONG LineOf(LONG cp)
{
	return LineFromChar(cp);
}

/** The position where the line starts, or -1 if there is no such line. */
static LONG LineStart(LONG line)
{
	return LineStartChar(line);
}

/** The line Toggle Bookmark marks, and Next and Previous Bookmark go from: where the selection starts. */
static LONG CaretLine(void)
{
	CHARRANGE cr;

	SendMessage(client, EM_EXGETSEL, 0, (LPARAM)&cr);
	return LineOf(cr.cpMin);
}

static void RemoveMark(int i)
{
	marks[i]->lpVtbl->Release(marks[i]);
	marks[i] = marks[--nMarks];
}

static BOOL AddMark(LONG cp)
{
	ITextDocument* doc;
	ITextRange* range = NULL;

	if (nMarks == nMarksMax) {
		int max = nMarksMax ? nMarksMax * 2 : 16;
		ITextRange** more = (ITextRange**)(marks ? HeapReAlloc(globalHeap, 0, marks, max * sizeof(*marks)) : HeapAlloc(globalHeap, 0, max * sizeof(*marks)));

		if (!more)
			return FALSE;
		marks = more;
		nMarksMax = max;
	}
	if ((doc = GetEditorDocument()) == NULL)
		return FALSE;
	if (FAILED(doc->lpVtbl->Range(doc, cp, cp + 1, &range)))
		range = NULL;
	doc->lpVtbl->Release(doc);
	if (!range)
		return FALSE;
	marks[nMarks++] = range;
	return TRUE;
}

BOOL HasBookmarks(void)
{
	return nMarks > 0;
}

/**
 * Whether a bookmark is on the line that starts at cpStart.
 *
 * @param[in] cpEnd Where the next line starts, or -1 if this is the last line.
 */
BOOL IsBookmarkOnLine(LONG cpStart, LONG cpEnd)
{
	LONG cp;
	int i;

	for (i = 0; i < nMarks; i++) {
		cp = MarkPosition(i);
		if (cp >= cpStart && (cpEnd < 0 || cp < cpEnd))
			return TRUE;
	}
	return FALSE;
}

/** Bookmarks came or went: the gutter shows them, and is wider while there are any. */
static void BookmarksChanged(void)
{
	LayoutEditor();
}

/** Bookmarks the line where the selection starts, or removes its bookmark. */
void ToggleBookmark(void)
{
	LONG line, start, end, cp;
	BOOL bRemoved = FALSE;
	int i;

	if (!client)
		return;
	line = CaretLine();
	if ((start = LineStart(line)) < 0)
		return;
	end = LineStart(line + 1);
	for (i = nMarks - 1; i >= 0; i--) {	//RemoveMark moves the last bookmark, which has been looked at, to i
		cp = MarkPosition(i);
		if (cp >= start && (end < 0 || cp < end)) {
			RemoveMark(i);
			bRemoved = TRUE;
		}
	}
	if (!bRemoved && !AddMark(start))
		MessageBeep(MB_ICONWARNING);
	BookmarksChanged();
}

/**
 * Puts the caret at the start of the next bookmarked line after the caret's, or the previous one
 * before it. From the last bookmark, Next goes round to the first, and Previous from the first to
 * the last.
 */
void GoToBookmark(BOOL bNext)
{
	CHARRANGE cr;
	LONG caret, line, found = -1, wrap = -1;
	int i;

	if (!client || !nMarks)
		return;
	caret = CaretLine();
	for (i = 0; i < nMarks; i++) {
		line = LineOf(MarkPosition(i));
		if (bNext) {
			if (line > caret && (found < 0 || line < found)) found = line;
			if (wrap < 0 || line < wrap) wrap = line;
		} else {
			if (line < caret && (found < 0 || line > found)) found = line;
			if (wrap < 0 || line > wrap) wrap = line;
		}
	}
	cr.cpMin = cr.cpMax = LineStart(found >= 0 ? found : wrap);
	if (cr.cpMin < 0)
		return;
	SendMessage(client, EM_EXSETSEL, 0, (LPARAM)&cr);
	SendMessage(client, EM_SCROLLCARET, 0, 0);
	QueueUpdateStatus();
}

static void RemoveAllMarks(void)
{
	while (nMarks)
		RemoveMark(nMarks - 1);
	FREE(marks);
	nMarksMax = 0;
	FREE(savedLines);
}

/** Removes the bookmarks without redrawing: when the editor goes away. */
void FreeBookmarks(void)
{
	RemoveAllMarks();
	FREE(szMarksFile);
}

/** Removes all the bookmarks: Edit > Bookmarks > Clear Bookmarks, and another document. */
void ClearBookmarks(void)
{
	BOOL bHad = nMarks > 0;

	RemoveAllMarks();
	if (bHad)
		BookmarksChanged();
}

/** The document's file name as the recent files list has it, or NULL if it has none. Free with FREE. */
static LPTSTR DocumentName(void)
{
	LPTSTR name = NULL;

	if (!SCNUL(szFile)[0])
		return NULL;
	GetReadableFilename(szFile, &name);
	return name;
}

/** Where the person is in the document. */
static void GetPosition(FilePosition* position)
{
	CHARRANGE cr = GetSelection();
	LONG row = (LONG)SendMessage(client, EM_GETFIRSTVISIBLELINE, 0, 0);

	position->line = LineOf(cr.cpMin);
	position->column = cr.cpMin - MAX(LineStart(position->line), 0);
	position->top = LineOf(MAX((LONG)SendMessage(client, EM_LINEINDEX, row, 0), 0));
}

/**
 * Goes back to where the person was in the document, which has just been opened. If it has fewer
 * lines, or the line is shorter, than it was, goes to the end of them.
 */
static void GoToPosition(const FilePosition* position)
{
	CHARRANGE cr;
	LONG lines = CountLines(), line, row;

	line = MIN(position->line, lines - 1);
	if ((cr.cpMin = LineStart(line)) < 0)
		return;
	cr.cpMin = cr.cpMax = position->line < lines ? MIN(cr.cpMin + position->column, LineEndChar(line)) : LineEndChar(line);
	SetSelection(cr);
	SendMessage(client, EM_SCROLLCARET, 0, 0);
	if (position->top >= lines)
		return;
	row = (LONG)SendMessage(client, EM_EXLINEFROMCHAR, 0, LineStart(position->top));	//a wrapped line has several rows
	SendMessage(client, EM_LINESCROLL, 0, row - (LONG)SendMessage(client, EM_GETFIRSTVISIBLELINE, 0, 0));
}

/**
 * Keeps the bookmarks and the position for the next time the document's file is opened, if it is
 * in the recent files list or the favorites: before another document takes its place. Unsaved
 * changes are left out: a document whose text isn't its file's (its changes are being discarded)
 * leaves what was kept before, which goes with the file's lines. So does a file named but not yet opened
 * (on the command line, at startup): the editor doesn't have its bookmarks yet.
 */
void SaveBookmarks(void)
{
	LPTSTR name;
	LONG* lines = NULL;
	LONG line;
	FilePosition position;
	int i, j, n = 0;

	if (!client || bDirtyFile || (name = DocumentName()) == NULL)
		return;
	if (!szMarksFile || lstrcmpi(name, szMarksFile) != 0) {
		FREE(name);
		return;
	}
	if (nMarks && (lines = (LONG*)HeapAlloc(globalHeap, 0, nMarks * sizeof(LONG))) == NULL) {
		FREE(name);
		return;
	}
	for (i = 0; i < nMarks; i++) {	//the lines in order, each once
		line = LineOf(MarkPosition(i));
		for (j = 0; j < n && lines[j] < line; j++)
			;
		if (j < n && lines[j] == line)
			continue;
		MoveMemory(lines + j + 1, lines + j, (n - j) * sizeof(LONG));
		lines[j] = line;
		n++;
	}
	GetPosition(&position);
	SaveBookmarkLines(name, lines, n, &position);
	FREE(lines);
	FREE(name);
}

/** The document was saved to its file, perhaps under a new name: keeps its bookmarks and position for that file. */
void BookmarksDocumentSaved(void)
{
	FREE(szMarksFile);
	szMarksFile = DocumentName();
	SaveBookmarks();
}

/** Puts back the bookmarks and the position kept for the document's file: when it has been opened. */
void RestoreBookmarks(void)
{
	LPTSTR name;
	LONG* lines;
	LONG cp;
	FilePosition position;
	int i, n;
	BOOL bAdded = FALSE;

	FREE(szMarksFile);
	if (!client || (name = DocumentName()) == NULL)
		return;
	SSTRCPY(szMarksFile, name);
	lines = LoadSavedBookmarks(name, &n, &position);
	for (i = 0; i < n; i++) {	//a line the file no longer has is left out
		if ((cp = LineStart(lines[i])) >= 0 && !IsBookmarkOnLine(cp, LineStart(lines[i] + 1)) && AddMark(cp))
			bAdded = TRUE;
	}
	FREE(lines);
	FREE(name);
	if (bAdded)
		BookmarksChanged();
	if ((position.line || position.column || position.top) && GetSelection().cpMin == 0)	//a .LOG file is already at its end
		GoToPosition(&position);
}

/**
 * The editor's text is about to be replaced, all of it, by the same text in another form (its
 * line endings changed, say): the bookmarks keep their lines. A new document clears them first.
 *
 * A replacement can be made of others: the text emptied, then put back (as SetTabStops does). Then
 * only the outer one counts, and the bookmarks keep the lines they had before it, though the empty
 * text has none of them.
 */
void BookmarksBeforeSetText(void)
{
	int i;

	if (nReplacing++)
		return;
	FREE(savedLines);
	if (!nMarks || (savedLines = (LONG*)HeapAlloc(globalHeap, 0, nMarks * sizeof(LONG))) == NULL)
		return;
	for (i = 0; i < nMarks; i++)
		savedLines[i] = LineOf(MarkPosition(i));
}

/**
 * Between BookmarksBeforeSetText and BookmarksAfterSetText: some of the lines will be in another
 * place, and their bookmarks go with them.
 *
 * @param[in] first The first of those lines.
 * @param[in] count How many of them there are.
 * @param[in] moved Where each of them goes, from the first one's place.
 * @param[in] added How many lines more, or if negative, fewer, there will be.
 */
void BookmarksMoveLines(LONG first, LONG count, const LONG* moved, LONG added)
{
	int i;

	for (i = 0; savedLines && i < nMarks; i++) {
		if (savedLines[i] >= first + count)
			savedLines[i] += added;
		else if (savedLines[i] >= first)
			savedLines[i] = first + moved[savedLines[i] - first];
	}
}

/** The editor's text was replaced: moves each bookmark back to its line, if the text still has it. */
void BookmarksAfterSetText(void)
{
	LONG cp;
	int i, before = nMarks;

	if (nReplacing && --nReplacing)	//within another replacement, which isn't over
		return;
	if (!savedLines)
		return;
	for (i = nMarks - 1; i >= 0; i--) {	//RemoveMark moves the last bookmark, which has been put back, to i
		cp = LineStart(savedLines[i]);
		if (cp < 0)
			RemoveMark(i);
		else
			PlaceMark(i, cp);
	}
	FREE(savedLines);
	if (nMarks != before)
		BookmarksChanged();
}

/**
 * The editor's text changed (EN_CHANGE): puts each range back on the first character of its
 * bookmark's line. If that line has a bookmark already, the two become one.
 */
void BookmarksTextChanged(void)
{
	long start, end;
	LONG line, cpLine;
	int i, j;

	if (savedLines)	//the whole text is being replaced: BookmarksAfterSetText puts them back
		return;
	for (i = nMarks - 1; i >= 0; i--) {	//RemoveMark moves the last bookmark, which has been looked at, to i
		start = end = 0;
		marks[i]->lpVtbl->GetStart(marks[i], &start);
		marks[i]->lpVtbl->GetEnd(marks[i], &end);
		line = LineOf(MarkPosition(i));
		cpLine = LineStart(line);
		if (cpLine < 0 || (start == cpLine && end == cpLine + 1))
			continue;
		for (j = 0; j < nMarks && (j == i || LineOf(MarkPosition(j)) != line); j++)
			;
		if (j < nMarks)
			RemoveMark(i);
		else
			PlaceMark(i, cpLine);
	}
}
