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
 * @file brackets.c
 * @brief Edit > Go To Closing Bracket (Ctrl+]) and Go To Opening Bracket (Ctrl+[).
 *
 * The brackets are ( ), [ ], { }, and < >. The caret goes just inside a bracket, so that the two
 * commands go back and forth between a pair:
 * - Right after an opening bracket, Ctrl+] goes to its closing bracket, before it.
 * - Right before a closing bracket, Ctrl+[ goes to its opening bracket, after it.
 * - Anywhere else, Ctrl+] goes to the end of the block the caret is in, and Ctrl+[ to its start,
 *   past any whole pairs on the way. Pressed again, they go on to the block around that one.
 *
 * A bracket matches only one of its own kind, and each kind is counted on its own, so a lone < in
 * a comparison doesn't hide the ) after it. -> and => are arrows, and <= and >= comparisons, not
 * brackets.
 */

#include "pch.h"

#define NUMKINDS 4

static const TCHAR opening[NUMKINDS + 1] = _T("([{<");
static const TCHAR closing[NUMKINDS + 1] = _T(")]}>");

/**
 * The kind of bracket at a position (0 to 3), or -1 if there is none there.
 * @param isOpening set to whether it opens.
 */
static int BracketAt(LPCTSTR text, LONG len, LONG i, BOOL* isOpening)
{
	int kind;
	TCHAR c = text[i];

	for (kind = 0; kind < NUMKINDS; kind++) {
		if (c == opening[kind] || c == closing[kind])
			break;
	}
	if (kind == NUMKINDS)
		return -1;
	if (kind == 3) {	//< or >, unless part of an arrow or a comparison
		if (i + 1 < len && text[i+1] == _T('='))
			return -1;
		if (c == _T('>') && i > 0 && (text[i-1] == _T('-') || text[i-1] == _T('=')))
			return -1;
	}
	*isOpening = (c == opening[kind]);
	return kind;
}

/** The closing bracket that matches an opening one of a kind, from a position on; -1 if none. */
static LONG MatchForward(LPCTSTR text, LONG len, LONG from, int kind)
{
	LONG i, depth = 0;
	BOOL isOpening;

	for (i = from; i < len; i++) {
		if (BracketAt(text, len, i, &isOpening) != kind)
			continue;
		if (isOpening)
			depth++;
		else if (!depth--)
			return i;
	}
	return -1;
}

/** The opening bracket that matches a closing one of a kind, from a position back; -1 if none. */
static LONG MatchBackward(LPCTSTR text, LONG len, LONG from, int kind)
{
	LONG i, depth = 0;
	BOOL isOpening;

	for (i = from; i >= 0; i--) {
		if (BracketAt(text, len, i, &isOpening) != kind)
			continue;
		if (!isOpening)
			depth++;
		else if (!depth--)
			return i;
	}
	return -1;
}

/**
 * Where Go To Closing Bracket puts the caret: just before a closing bracket.
 * @return the position, or -1 if the caret stays where it is.
 */
LONG FindClosingBracket(LPCTSTR text, LONG len, LONG caret)
{
	LONG i, depth[NUMKINDS] = {0};
	BOOL isOpening;
	int kind;

	if (!text || caret < 0 || caret > len)
		return -1;
	if (caret > 0 && (kind = BracketAt(text, len, caret - 1, &isOpening)) >= 0 && isOpening) {
		i = MatchForward(text, len, caret, kind);
		if (i != caret)	//an empty pair: on to the end of the block around it
			return i;
	}
	i = caret;
	if (i < len && BracketAt(text, len, i, &isOpening) >= 0 && !isOpening)
		i++;	//the caret is at the end of a block already: on to the end of the one around it
	for (; i < len; i++) {
		if ((kind = BracketAt(text, len, i, &isOpening)) < 0)
			continue;
		if (isOpening)
			depth[kind]++;
		else if (!depth[kind]--)
			return i;
	}
	return -1;
}

/**
 * Where Go To Opening Bracket puts the caret: just after an opening bracket.
 * @return the position, or -1 if the caret stays where it is.
 */
LONG FindOpeningBracket(LPCTSTR text, LONG len, LONG caret)
{
	LONG i, depth[NUMKINDS] = {0};
	BOOL isOpening;
	int kind;

	if (!text || caret < 0 || caret > len)
		return -1;
	if (caret < len && (kind = BracketAt(text, len, caret, &isOpening)) >= 0 && !isOpening) {
		i = MatchBackward(text, len, caret - 1, kind);
		if (i >= 0 && i + 1 != caret)	//an empty pair: on to the start of the block around it
			return i + 1;
		if (i < 0)
			return -1;
	}
	i = caret - 1;
	if (i >= 0 && BracketAt(text, len, i, &isOpening) >= 0 && isOpening)
		i--;	//the caret is at the start of a block already: on to the start of the one around it
	for (; i >= 0; i--) {
		if ((kind = BracketAt(text, len, i, &isOpening)) < 0)
			continue;
		if (!isOpening)
			depth[kind]++;
		else if (!depth[kind]--)
			return i + 1;
	}
	return -1;
}

/** Go To Closing Bracket (closing) or Go To Opening Bracket: moves the caret, if there is a bracket to go to. */
void GoToBracket(BOOL toClosing)
{
	CHARRANGE cr = GetSelection();
	DWORD len = 0;
	LPCTSTR text = GetShadowBuffer(&len);
	LONG to = toClosing ? FindClosingBracket(text, (LONG)len, cr.cpMax) : FindOpeningBracket(text, (LONG)len, cr.cpMin);

	if (to < 0)
		return;
	cr.cpMin = cr.cpMax = to;
	SetSelection(cr);
	SendMessage(client, EM_SCROLLCARET, 0, 0);
}
