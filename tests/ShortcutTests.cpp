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

		TEST_METHOD(LinesMoveWithWordsShortcuts)
		{
			// Alt+Shift+Up and Down move paragraphs in Word. Without Shift, they scroll the text.
			Assert::AreEqual((int)ID_LINES_UP, (int)CommandOf(FALT | FSHIFT, VK_UP));
			Assert::AreEqual((int)ID_LINES_DOWN, (int)CommandOf(FALT | FSHIFT, VK_DOWN));
			Assert::AreEqual((int)ID_SCROLLUP, (int)CommandOf(FALT, VK_UP));
			Assert::AreEqual((int)ID_LINES_DUPLICATE, (int)CommandOf(FCONTROL | FSHIFT, 'D'));
		}

		TEST_METHOD(CtrlF2SetsABookmarkAndCtrlShiftSIsSaveAs)
		{
			Assert::AreEqual((int)ID_BOOKMARK_TOGGLE, (int)CommandOf(FCONTROL, VK_F2));
			Assert::AreEqual((int)ID_BOOKMARK_TOGGLE, (int)CommandOf(FALT, VK_F2), L"the shortcut until 4.2");
			Assert::AreEqual((int)ID_MYFILE_SAVEAS, (int)CommandOf(FCONTROL | FSHIFT, 'S'));
			Assert::AreEqual((int)ID_MYFILE_SAVE, (int)CommandOf(FCONTROL, 'S'));
		}
	};
}
