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
 * @file bookmarks_tested.c
 * @brief bookmarks.c, for BookmarksTests, and the editor functions it calls.
 *
 * stubs.c has its own BookmarksBeforeSetText, BookmarksMoveLines, BookmarksAfterSetText, and
 * ClearBookmarks, which LineEditTests reads what line_edit.c tells the bookmarks from. Here
 * bookmarks.c's own are named Tested..., and the tests call them by those names.
 */

#define BookmarksBeforeSetText TestedBookmarksBeforeSetText
#define BookmarksMoveLines TestedBookmarksMoveLines
#define BookmarksAfterSetText TestedBookmarksAfterSetText
#define ClearBookmarks TestedClearBookmarks

#include "../bookmarks.c"

/** As editor.c has it. */
struct ITextDocument* GetEditorDocument(void)
{
	static const IID iidTextDocument = {0x8CC497C0, 0xA1DF, 0x11CE, {0x80, 0x98, 0x00, 0xAA, 0x00, 0x47, 0xBE, 0x5D}};
	IRichEditOle* reo = NULL;
	ITextDocument* doc = NULL;

	if (client && SendMessage(client, EM_GETOLEINTERFACE, 0, (LPARAM)&reo) && reo) {
		if (FAILED(reo->lpVtbl->QueryInterface(reo, &iidTextDocument, (void**)&doc)))
			doc = NULL;
		reo->lpVtbl->Release(reo);
	}
	return doc;
}

/** The tests have no gutter to lay out. */
void LayoutEditor(void)
{
}
