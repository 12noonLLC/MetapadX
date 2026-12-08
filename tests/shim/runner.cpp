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
 * @file runner.cpp
 * @brief Runs the tests registered through shim/CppUnitTest.h (MinGW builds only).
 *
 * Usage: metapadX.Tests.exe [filter]
 * Runs every test whose "Class::Method" name contains the filter. Exits with the number of
 * failed tests (0: all passed).
 */

#include <windows.h>

#include <cstdio>
#include <cwchar>
#include <exception>
#include <string>

#include "CppUnitTest.h"

int wmain(int argc, wchar_t** argv)
{
	const wchar_t* filter = argc > 1 ? argv[1] : L"";
	int run = 0, failed = 0;

	for (auto init : shim::ModuleInitializers())
		init();

	for (const shim::TestCase& test : shim::Registry()) {
		std::wstring name = std::wstring(test.className) + L"::" + test.methodName;
		if (*filter && name.find(filter) == std::wstring::npos)
			continue;
		run++;
		std::wstring failure;
		try {
			test.run();
		} catch (const shim::AssertFailure& e) {
			failure = e.message;
		} catch (const std::exception& e) {
			failure = L"exception: ";
			for (const char* p = e.what(); *p; p++) failure += (wchar_t)(unsigned char)*p;
		} catch (...) {
			failure = L"unknown exception";
		}
		if (failure.empty()) {
			std::wprintf(L"  passed  %ls\n", name.c_str());
		} else {
			failed++;
			std::wprintf(L"  FAILED  %ls\n          %ls\n", name.c_str(), failure.c_str());
		}
	}

	for (auto cleanup : shim::ModuleCleanups())
		cleanup();

	std::wprintf(L"\n%d tests, %d passed, %d failed\n", run, run - failed, failed);
	std::fflush(stdout);
	return failed;
}
