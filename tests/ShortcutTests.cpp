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

// Tests for the main window's keyboard shortcuts (accelerators.rc2). The tests' own resources
// (TestResources.rc) include the same table that metapad.rc does.

#include "metapad_api.h"

#include <set>

extern "C" IMAGE_DOS_HEADER __ImageBase;	// this module: the tests' DLL

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace metapad_tests;

namespace metapad_tests
{
	TEST_CLASS(ShortcutTests)
	{
		std::vector<ACCEL> m_table;

		/**
		 * The command a key runs, or 0 if no shortcut has that key.
		 * @param mods FCONTROL, FSHIFT, and FALT, as they are held down with the key.
		 */
		WORD CommandOf(BYTE mods, WORD key) const
		{
			for (const ACCEL& a : m_table) {
				// A shortcut runs only when exactly its own Ctrl, Shift, and Alt are held down.
				if ((a.fVirt & FVIRTKEY) && a.key == key && (a.fVirt & (FCONTROL | FSHIFT | FALT)) == mods)
					return a.cmd;
			}
			return 0;
		}

	public:
		TEST_METHOD_INITIALIZE(LoadTheShortcuts)
		{
			HACCEL accel = LoadAcceleratorsW((HINSTANCE)&__ImageBase, MAKEINTRESOURCEW(IDR_ACCELERATOR));
			Assert::IsNotNull(accel, L"The tests' resources have no IDR_ACCELERATOR");
			int count = CopyAcceleratorTableW(accel, nullptr, 0);
			m_table.resize(count);
			CopyAcceleratorTableW(accel, m_table.data(), count);
			DestroyAcceleratorTable(accel);
			Assert::IsTrue(count > 100, L"The table is the program's, with all its shortcuts");
		}

		TEST_METHOD(CtrlHomeAndCtrlEndAreLeftToTheEditControl)
		{
			// The Rich Edit control moves to the start or end of the document, or selects to it
			// with Shift. A shortcut on these keys would take them from the control.
			Assert::AreEqual(0, (int)CommandOf(FCONTROL, VK_HOME), L"Ctrl+Home");
			Assert::AreEqual(0, (int)CommandOf(FCONTROL, VK_END), L"Ctrl+End");
			Assert::AreEqual(0, (int)CommandOf(FCONTROL | FSHIFT, VK_HOME), L"Ctrl+Shift+Home");
			Assert::AreEqual(0, (int)CommandOf(FCONTROL | FSHIFT, VK_END), L"Ctrl+Shift+End");
		}

		TEST_METHOD(TheMenuKeysAreLeftToWindows)
		{
			// F10 opens the menu bar, and Shift+F10 or the Menu key the context menu.
			Assert::AreEqual(0, (int)CommandOf(0, VK_F10), L"F10");
			Assert::AreEqual(0, (int)CommandOf(FSHIFT, VK_F10), L"Shift+F10");
			Assert::AreEqual(0, (int)CommandOf(0, VK_APPS), L"Menu key");
		}

		TEST_METHOD(HomeAndAltHomeKeepTheirCommands)
		{
			// Home goes to the row's first text (Smart Home), and Alt+Home is Always On Top.
			Assert::AreEqual((int)ID_HOME, (int)CommandOf(0, VK_HOME));
			Assert::AreEqual((int)ID_ALWAYSONTOP, (int)CommandOf(FALT, VK_HOME));
		}

		TEST_METHOD(LinesMoveWithAltAndTheTextScrollsWithCtrl)
		{
			Assert::AreEqual((int)ID_LINES_UP, (int)CommandOf(FALT, VK_UP));
			Assert::AreEqual((int)ID_LINES_DOWN, (int)CommandOf(FALT, VK_DOWN));
			Assert::AreEqual((int)ID_SCROLLUP, (int)CommandOf(FCONTROL, VK_UP));
			Assert::AreEqual((int)ID_SCROLLDOWN, (int)CommandOf(FCONTROL, VK_DOWN));
		}

		TEST_METHOD(CtrlDDuplicatesLines)
		{
			Assert::AreEqual((int)ID_LINES_DUPLICATE, (int)CommandOf(FCONTROL, 'D'));
			Assert::AreEqual((int)ID_LAUNCH_ASSOCIATED_VIEWER, (int)CommandOf(FCONTROL | FSHIFT, 'D'));
		}

		TEST_METHOD(ShiftDelDeletesALineOrCuts)
		{
			// The program picks: Cut with a selection, and Delete Line with none.
			Assert::AreEqual((int)ID_SHIFT_DELETE, (int)CommandOf(FSHIFT, VK_DELETE));
			Assert::AreEqual((int)ID_MYEDIT_CUT, (int)CommandOf(FCONTROL, 'X'));
		}

		TEST_METHOD(CtrlF2SetsABookmarkAndCtrlShiftSIsSaveAs)
		{
			Assert::AreEqual((int)ID_BOOKMARK_TOGGLE, (int)CommandOf(FCONTROL, VK_F2));
			Assert::AreEqual((int)ID_MYFILE_SAVEAS, (int)CommandOf(FCONTROL | FSHIFT, 'S'));
			Assert::AreEqual((int)ID_MYFILE_SAVE, (int)CommandOf(FCONTROL, 'S'));
		}

		TEST_METHOD(CtrlCommaOpensSettings)
		{
			Assert::AreEqual((int)ID_VIEW_OPTIONS, (int)CommandOf(FCONTROL, VK_OEM_COMMA));
		}

		TEST_METHOD(CtrlBracketsGoToTheBrackets)
		{
			Assert::AreEqual((int)ID_GOTO_OPENING, (int)CommandOf(FCONTROL, VK_OEM_4), L"Ctrl+[");
			Assert::AreEqual((int)ID_GOTO_CLOSING, (int)CommandOf(FCONTROL, VK_OEM_6), L"Ctrl+]");
		}

		TEST_METHOD(F11AndCtrlUAreFree)
		{
			// They were Transparent's until 4.2.1. Windows apps use F11 for full screen.
			Assert::AreEqual(0, (int)CommandOf(0, VK_F11), L"F11");
			Assert::AreEqual(0, (int)CommandOf(FCONTROL, 'U'), L"Ctrl+U");
		}

		TEST_METHOD(ACommandHasOneShortcut)
		{
			// A second shortcut for a command is one fewer for another. These have more than one:
			// Windows' own older shortcuts for Cut, Copy, and Paste, and the same keys on the number
			// pad for zooming.
			const std::set<WORD> several = { ID_MYEDIT_CUT, ID_MYEDIT_COPY, ID_MYEDIT_PASTE,
				ID_ZOOM_IN, ID_ZOOM_OUT, ID_ZOOM_RESET };
			std::set<WORD> seen;
			for (const ACCEL& a : m_table) {
				if (!several.count(a.cmd))
					Assert::IsTrue(seen.insert(a.cmd).second, (L"Two shortcuts for command " + std::to_wstring(a.cmd)).c_str());
			}
		}
	};
}
