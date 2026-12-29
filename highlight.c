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
 * @file highlight.c
 * @brief While the Find or Replace dialog is open, every match of its text is highlighted, as in
 *        Windows Notepad and Visual Studio Code. So is every match of Ctrl+F3's word.
 *
 * The highlights follow the dialog: its text as it is typed, Match Case, Whole Word, and the
 * escape sequences. They go when it closes.
 *
 * Find as you type: as the text to find (or Match Case, or Whole Word) changes, the first match
 * from where you were is selected and scrolled into view, a moment later, as in Visual Studio Code
 * and web browsers. Each change searches again from the same place (home), so that a longer text
 * finds the same match or a later one, and Backspace an earlier one again. With no match, or no
 * text, the selection goes back home. Home is where the selection was when the search started, or
 * after Find Next, a click in the text, or an edit: wherever you put it yourself. In the Replace
 * dialog with Replace in Selection, the selection stays, for it is what is replaced.
 *
 * Find Next Word and Find Previous Word (Ctrl+F3, Ctrl+Shift+F3) highlight the word's matches too,
 * without a dialog. They stay while you go from match to match with F3 and its combinations, or
 * scroll with the mouse; any other key, a click, or an edit takes them away. If the Find or Replace
 * dialog is open, the highlights stay its own.
 *
 * Only the text in view is searched, so the cost is the same in a short file and a long one: a
 * moment after the text scrolls, changes, or the window is resized, the matches in view are found
 * again. The highlight is the Rich Edit control's temporary formatting (tomApplyTmp), which is not
 * part of the text: it isn't saved or copied, and doesn't make the document unsaved. Rich Edit
 * would put it in the undo buffer, and tell of it as of an edit (EN_CHANGE), so undo is suspended
 * and EN_CHANGE is off while it is applied (Quietly, Loudly). Rich Edit may also scroll by a row
 * when text at the top of the view is formatted, so the view is put back (HoldView, RestoreView).
 * That is no scrolling to follow (IgnoreEditor): the line numbers would flicker, and the matches in
 * view would be found again, which scrolls again, without end.
 */

#include "pch.h"
#include <ole2.h>
#include <richole.h>
#include <tom.h>

#define HIGHLIGHT_DELAY 40		//milliseconds after the view changes until the matches in view are found
#define SLICE_MARGIN 4096		//characters looked at beyond those in view, on a line too long to search whole

static ITextRange* lit = NULL;	//the text searched last, whose matches are highlighted: it follows edits
static BOOL bActive = FALSE;	//whether there is something to highlight (the Find or Replace dialog has text, or bWord)
static BOOL bWord = FALSE;		//whether Ctrl+F3's word (szFindText) is highlighted, without a dialog

typedef struct {
	LONG first;		//the first character in view
	int x;			//the horizontal scroll position
	RECT rc;		//the editor's size
} EditorView;
static EditorView seen;			//the view when its matches were found

typedef struct {
	LONG ch;		//a character in the view's first row
	POINTL pt;		//where it was
} HeldView;

static BOOL bSeek = FALSE;		//the text to find changed: select its first match from home (Seek)
static BOOL bPlaced = FALSE;	//whether placed is the selection Seek made
static CHARRANGE home;			//where you were, from where Seek searches
static CHARRANGE placed;		//the selection Seek made last: when the selection is another, you moved it

static void GetView(EditorView* view)
{
	POINTL pt = {0, 0};

	GetClientRect(client, &view->rc);
	pt.x = view->rc.left;
	pt.y = view->rc.top;
	view->first = (LONG)SendMessage(client, EM_CHARFROMPOS, 0, (LPARAM)&pt);
	view->x = GetScrollPos(client, SB_HORZ);
}

/**
 * Gives text a background colour that is not part of it (temporary formatting), or with
 * tomDefault, takes its temporary formatting away. (A temporary background of tomAutoColor is
 * black.)
 */
static void SetTemporaryBackColor(ITextRange* range, long color)
{
	ITextFont* font = NULL;

	if (FAILED(range->lpVtbl->GetFont(range, &font)) || !font)
		return;
	font->lpVtbl->Reset(font, tomApplyTmp);
	if (color == tomDefault)
		font->lpVtbl->Reset(font, tomDefault);
	else
		font->lpVtbl->SetBackColor(font, color);
	font->lpVtbl->Reset(font, tomApplyNow);
	font->lpVtbl->Release(font);
}

/** The highlight's colour, for the theme. */
static long HighlightColor(void)
{
	return IsDarkTheme() ? RGB(0x6B, 0x55, 0x12) : RGB(0xFF, 0xE5, 0x6E);
}

/** Whether the Find or Replace dialog is open: the highlights are its own then. */
static BOOL FindIsOpen(void)
{
	return hdlgFind && (frDlgId == ID_FIND || frDlgId == ID_REPLACE);
}

/**
 * The Find or Replace dialog's text, as Find would look for it, and its options; without the
 * dialog, Ctrl+F3's word.
 * @return FALSE if there is none, or an escape sequence in it isn't finished.
 */
static BOOL GetFindText(LPTSTR text, int cch, LPBYTE* spec, BOOL* matchCase, BOOL* wholeWord)
{
	if (!FindIsOpen()) {
		if (!bWord || !SCNUL(szFindText)[0])
			return FALSE;
		*wholeWord = bWholeWord;
		*matchCase = bMatchCase;
		return SUCCEEDED(StringCchCopy(text, cch, szFindText));
	}
	if (!GetDlgItemText(hdlgFind, IDC_DROP_FIND, text, cch))
		return FALSE;
	*wholeWord = IsDlgButtonChecked(hdlgFind, 0x410) == BST_CHECKED;	//chx1: Match Whole Word Only
	*matchCase = IsDlgButtonChecked(hdlgFind, 0x411) == BST_CHECKED;	//chx2: Match Case
	if (bEscapeSequences && !ParseForEscapeSeqs(text, spec, NULL))
		return FALSE;
	return text[0] != _T('\0');
}

/**
 * Before temporary formatting: undo is suspended, and EN_CHANGE off, for a highlight is no edit.
 * Nothing follows the editor's scrolling until Loudly.
 * In tail mode the editor is read-only, and Rich Edit formats nothing then, so it isn't meanwhile.
 * @return The editor's event mask, for Loudly.
 */
static LRESULT Quietly(ITextDocument* doc)
{
	LRESULT mask = SendMessage(client, EM_GETEVENTMASK, 0, 0);

	IgnoreEditor(TRUE);
	SendMessage(client, EM_SETEVENTMASK, 0, mask & ~ENM_CHANGE);
	if (IsTailing())
		SendMessage(client, EM_SETREADONLY, FALSE, 0);
	if (doc)
		doc->lpVtbl->Undo(doc, tomSuspend, NULL);
	return mask;
}

/** After temporary formatting: undo, EN_CHANGE, and read-only as they were. */
static void Loudly(ITextDocument* doc, LRESULT mask)
{
	if (doc)
		doc->lpVtbl->Undo(doc, tomResume, NULL);
	if (IsTailing())
		SendMessage(client, EM_SETREADONLY, TRUE, 0);
	IgnoreEditor(FALSE);
	SendMessage(client, EM_SETEVENTMASK, 0, mask);	//after which the gutter and the highlights look at the editor again
}

/** Where the text is in the editor, before temporary formatting, which may scroll it (RestoreView). */
static void HoldView(HeldView* held)
{
	held->ch = MAX((LONG)SendMessage(client, EM_LINEINDEX, SendMessage(client, EM_GETFIRSTVISIBLELINE, 0, 0), 0), 0);
	SendMessage(client, EM_POSFROMCHAR, (WPARAM)&held->pt, held->ch);
}

/** Scrolls the text back to where it was, if temporary formatting moved it. */
static void RestoreView(const HeldView* held)
{
	POINTL now;
	POINT pos;

	SendMessage(client, EM_POSFROMCHAR, (WPARAM)&now, held->ch);
	if (now.x == held->pt.x && now.y == held->pt.y)
		return;
	SendMessage(client, EM_GETSCROLLPOS, 0, (LPARAM)&pos);
	pos.x += now.x - held->pt.x;
	pos.y += now.y - held->pt.y;
	SendMessage(client, EM_SETSCROLLPOS, 0, (LPARAM)&pos);
}

/** Takes the highlights away from the text searched last. The caller makes it quiet. */
static void Unlight(void)
{
	HeldView held;

	if (!lit)
		return;
	HoldView(&held);
	SetTemporaryBackColor(lit, tomDefault);
	RestoreView(&held);
	lit->lpVtbl->Release(lit);
	lit = NULL;
}

/** Takes the highlights away. */
void ClearHighlights(void)
{
	ITextDocument* doc;
	LRESULT mask;

	KillTimer(hwnd, IDT_HIGHLIGHT);
	bActive = bWord = FALSE;
	bSeek = bPlaced = FALSE;
	if (!lit)
		return;
	doc = GetEditorDocument();
	mask = Quietly(doc);
	Unlight();
	Loudly(doc, mask);
	if (doc)
		doc->lpVtbl->Release(doc);
}

/** Finds the matches in view a moment from now: the Find dialog, or the text, changed. */
void ScheduleHighlights(void)
{
	if (hwnd && (hdlgFind || bWord || lit))
		SetTimer(hwnd, IDT_HIGHLIGHT, HIGHLIGHT_DELAY, NULL);
}

/** Highlights the matches of szFindText, the word Ctrl+F3 looked for, unless Find or Replace is open. */
void HighlightWord(void)
{
	if (FindIsOpen())
		return;
	bWord = TRUE;
	ScheduleHighlights();
}

/**
 * The text changed. An edit takes the word's highlights away, a moment later, for the editor is
 * still busy with it. What tail mode adds is no edit: its matches are highlighted too.
 */
void HighlightsTextChanged(void)
{
	if (!IsTailing())
		bWord = FALSE;
	ScheduleHighlights();
}

/**
 * Before a message is handled: a click, or a key other than F3, takes the word's highlights away.
 * Shift, Ctrl, and Alt by themselves don't, for they begin Ctrl+F3 and the like.
 * @return Whether that was all the message was for: Escape, which might close Metapad X otherwise.
 */
BOOL HighlightsBeforeInput(const MSG* msg)
{
	if (!bWord)
		return FALSE;
	switch (msg->message) {
	case WM_KEYDOWN:
	case WM_SYSKEYDOWN:
		if (msg->wParam == VK_F3 || msg->wParam == VK_SHIFT || msg->wParam == VK_CONTROL || msg->wParam == VK_MENU)
			return FALSE;
		break;
	case WM_LBUTTONDOWN:
	case WM_RBUTTONDOWN:
	case WM_MBUTTONDOWN:
		break;
	default:
		return FALSE;
	}
	ClearHighlights();
	return msg->message == WM_KEYDOWN && msg->wParam == VK_ESCAPE;
}

/** After a message to the editor (GutterEditProc): if it scrolled, or changed size, the matches in view are found again. */
void HighlightsFollowEditor(void)
{
	EditorView now;

	if (!bActive)
		return;
	GetView(&now);
	if (now.first != seen.first || now.x != seen.x || !EqualRect(&now.rc, &seen.rc))
		ScheduleHighlights();
}

/** The text to find, Match Case, or Whole Word changed: its first match is selected a moment from now. */
void FindAsYouType(void)
{
	bSeek = TRUE;
	ScheduleHighlights();
}

/** Selects the first match from home, or goes back home if there is none (find as you type). */
static void Seek(void)
{
	TCHAR text[MAXFIND];
	LPBYTE spec = NULL;
	BOOL matchCase = FALSE, wholeWord = FALSE;
	BOOL down = frDlgId != ID_FIND || IsDlgButtonChecked(hdlgFind, 0x421) == BST_CHECKED;	//rad2: Down
	CHARRANGE now = GetSelection(), r;
	LPCTSTR buffer;
	LONG len;

	bSeek = FALSE;
	if (!hdlgFind || (frDlgId == ID_REPLACE && IsDlgButtonChecked(hdlgFind, IDC_RADIO_SELECTION) == BST_CHECKED))
		return;
	if (!bPlaced || now.cpMin != placed.cpMin || now.cpMax != placed.cpMax)
		home = now;
	text[0] = _T('\0');
	if (GetFindText(text, ARRLEN(text), &spec, &matchCase, &wholeWord) && (buffer = GetShadowBuffer(&len)) != NULL)
		r = SearchFromHome(buffer, len, text, home, down, wholeWord, matchCase, spec);
	else if (!text[0])
		r.cpMin = -1;		//no text: back home
	else {
		FREE(spec);			//an escape sequence isn't finished: wait for the rest
		return;
	}
	FREE(spec);
	if (r.cpMin < 0)
		r = home;
	if (r.cpMin != now.cpMin || r.cpMax != now.cpMax) {
		SelectFound(r);
		QueueUpdateStatus();
	}
	placed = r;
	bPlaced = TRUE;
}

/** Highlights the matches in view (IDT_HIGHLIGHT), and takes the highlights from what is no longer in view. */
void RefreshHighlights(void)
{
	TCHAR text[MAXFIND + 1];	//a word may have MAXFIND characters (SelectWord)
	LPBYTE spec = NULL;
	BOOL matchCase = FALSE, wholeWord = FALSE;
	ITextDocument* doc;
	ITextRange* range;
	TEXTRANGE tr;
	CHARRANGE r = {-1, -1};
	HeldView held;
	POINTL pt;
	LONG first, last, from, len;
	long color = HighlightColor();
	LRESULT mask;

	KillTimer(hwnd, IDT_HIGHLIGHT);
	if (bSeek)
		Seek();		//first, for it may scroll
	bActive = FALSE;
	if ((doc = GetEditorDocument()) == NULL)
		return;
	mask = Quietly(doc);
	Unlight();
	GetView(&seen);
	if (!GetFindText(text, ARRLEN(text), &spec, &matchCase, &wholeWord)) {
		Loudly(doc, mask);
		doc->lpVtbl->Release(doc);
		FREE(spec);
		return;
	}
	bActive = TRUE;

	// Whole lines, so that a match isn't cut off at the edge of the view, unless a line is very long.
	pt.x = seen.rc.right;
	pt.y = seen.rc.bottom;
	last = (LONG)SendMessage(client, EM_CHARFROMPOS, 0, (LPARAM)&pt);
	first = MAX(LineStartChar(LineFromChar(seen.first)), seen.first - SLICE_MARGIN);
	last = MIN(LineEndChar(LineFromChar(last)), last + SLICE_MARGIN);
	tr.lpstrText = NULL;
	if (last > first && (tr.lpstrText = (LPTSTR)HeapAlloc(globalHeap, 0, (last - first + 1) * sizeof(TCHAR))) != NULL) {
		tr.chrg.cpMin = first;
		tr.chrg.cpMax = last;
		len = (LONG)SendMessage(client, EM_GETTEXTRANGE, 0, (LPARAM)&tr);
		if (FAILED(doc->lpVtbl->Range(doc, first, last, &lit)))
			lit = NULL;
		HoldView(&held);
		for (from = 0; from < len; from = MAX(r.cpMax, from + 1)) {
			r = SearchText(tr.lpstrText, len, text, from, from, TRUE, wholeWord, matchCase, FALSE, spec);
			if (r.cpMin < 0)
				break;
			if (SUCCEEDED(doc->lpVtbl->Range(doc, first + r.cpMin, first + r.cpMax, &range))) {
				SetTemporaryBackColor(range, color);
				range->lpVtbl->Release(range);
			}
		}
		RestoreView(&held);
	}
	FREE(tr.lpstrText);
	FREE(spec);
	Loudly(doc, mask);
	doc->lpVtbl->Release(doc);
}
