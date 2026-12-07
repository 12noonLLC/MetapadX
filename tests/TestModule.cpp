/****************************************************************************/
/*                                                                          */
/*   metapad X                                                              */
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

// Set-up for the whole test module.

#include "metapad_api.h"

#if defined(_MSC_VER) && defined(_DEBUG)
#include <crtdbg.h>
#endif

#ifdef _MSC_VER
// metapad X's manifest asks for version 6 of the common controls, whose image lists draw with
// the alpha channel (the toolbar glyphs rely on it). The test host's does not, so ask for it
// here too: the manifest embedded in this DLL binds its comctl32 imports to version 6.
#pragma comment(linker, "/manifestdependency:\"type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")
#endif

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

TEST_MODULE_INITIALIZE(InitializeMetapadGlobals)
{
#if defined(_MSC_VER) && defined(_DEBUG)
	// The Debug C runtime reports asserts and run-time check failures (such as a stack
	// buffer overrun) in a dialog. Nobody is there to close it in CI, so write them to the
	// test output instead.
	for (int type : { _CRT_WARN, _CRT_ERROR, _CRT_ASSERT }) {
		_CrtSetReportMode(type, _CRTDBG_MODE_FILE | _CRTDBG_MODE_DEBUG);
		_CrtSetReportFile(type, _CRTDBG_FILE_STDERR);
	}
#endif
	// As metapad's startup does; test classes that change the globals reset them per test.
	TestResetGlobals();
}

TEST_MODULE_CLEANUP(FreeMetapadResources)
{
	FreeDpiResources();
}
