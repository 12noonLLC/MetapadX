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

// Tests for file_watch.c: noticing that the document's file changed outside the window, and asking
// before a save replaces the changes.

#include "metapad_api.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace metapad_tests;

namespace metapad_tests
{
	TEST_CLASS(FileWatchTests)
	{
		std::wstring m_path;
		HWND m_window = nullptr;

		/** Writes the file as another program would, at a time given in seconds after a fixed one. */
		void Write(const char* text, int seconds)
		{
			HANDLE file = CreateFileW(m_path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
			Assert::IsTrue(file != INVALID_HANDLE_VALUE);
			DWORD written;
			Assert::IsTrue(WriteFile(file, text, (DWORD)strlen(text), &written, nullptr) != FALSE);
			ULARGE_INTEGER time;
			time.QuadPart = 134000000000000000ULL + seconds * 10000000ULL;
			FILETIME ft = { time.LowPart, time.HighPart };
			Assert::IsTrue(SetFileTime(file, nullptr, nullptr, &ft) != FALSE);
			CloseHandle(file);
		}

		/** Comes back to the window, and waits for the check to end. Returns whether it offers to reload. */
		bool ComeBack()
		{
			CheckWatchedFile();
			MSG msg;
			for (int i = 0; i < 500; i++) {
				if (PeekMessageW(&msg, m_window, WM_FILE_CHECKED, WM_FILE_CHECKED, PM_REMOVE)) {
					WatchedFileChecked();
					break;
				}
				Sleep(10);
			}
			return KillTimer(m_window, IDT_FILE_CHANGED) != FALSE;
		}

	public:
		TEST_METHOD_INITIALIZE(SetUp)
		{
			TestResetGlobals();
			wchar_t folder[MAX_PATH], path[MAX_PATH];
			GetTempPathW(ARRAYSIZE(folder), folder);
			Assert::IsTrue(GetTempFileNameW(folder, L"mpx", 0, path) != 0);
			m_path = path;
			m_window = CreateWindowW(L"STATIC", L"", 0, 0, 0, 0, 0, nullptr, nullptr, nullptr, nullptr);
			Assert::IsNotNull(m_window);
			TestSetMainWindow(m_window);
			Write("one", 0);
			TestSetDocumentFile(m_path.c_str());
			WatchFile(nullptr);	// the file is open
		}

		TEST_METHOD_CLEANUP(TearDown)
		{
			StopWatchingFile();
			DestroyWindow(m_window);
			DeleteFileW(m_path.c_str());
			TestResetGlobals();
		}

		TEST_METHOD(SameFile)
		{
			Assert::IsFalse(WatchedFileChanged() != FALSE);
			Assert::IsTrue(ComeBack() == false);
			Assert::AreEqual((int)IDYES, ConfirmReplaceFile());
			Assert::AreEqual(0, (int)TestLastQuestion(), L"nothing to ask");
		}

		TEST_METHOD(AnotherSize)
		{
			Write("three", 0);
			Assert::IsTrue(WatchedFileChanged() != FALSE);
		}

		TEST_METHOD(AnotherTime)
		{
			Write("two", 1);
			Assert::IsTrue(WatchedFileChanged() != FALSE);
		}

		TEST_METHOD(EarlierTime)
		{
			Write("two", -60);	// an older copy put back
			Assert::IsTrue(WatchedFileChanged() != FALSE);
		}

		// Unsaved text opened again (recovery.c) is for the file as it was when the text was kept.
		TEST_METHOD(WrittenSinceTheTextWasKept)
		{
			ULARGE_INTEGER time;
			time.QuadPart = 134000000000000000ULL - 10000000ULL;	// a second before the file was written
			FILETIME kept = { time.LowPart, time.HighPart };
			WatchFileSince(&kept);
			Assert::IsTrue(WatchedFileChanged() != FALSE);
			time.QuadPart += 2 * 10000000ULL;	// a second after
			kept = { time.LowPart, time.HighPart };
			WatchFileSince(&kept);
			Assert::IsFalse(WatchedFileChanged() != FALSE);
		}

		TEST_METHOD(SavedHere)
		{
			Write("two", 1);
			WatchFile(nullptr);
			Assert::IsFalse(WatchedFileChanged() != FALSE);
		}

		TEST_METHOD(ChangedWhileItWasRead)
		{
			HANDLE file = CreateFileW(m_path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
			FileStamp stamp;
			Assert::IsTrue(StampOpenFile(file, &stamp) != FALSE);
			CloseHandle(file);
			Write("two", 1);
			WatchFile(&stamp);
			Assert::IsTrue(WatchedFileChanged() != FALSE);
		}

		TEST_METHOD(FileGone)
		{
			DeleteFileW(m_path.c_str());
			Assert::IsFalse(WatchedFileChanged() != FALSE);
			Assert::IsTrue(ComeBack() == false);
			Write("two", 1);	// written again
			Assert::IsTrue(ComeBack());
		}

		TEST_METHOD(NoFile)
		{
			StopWatchingFile();
			TestSetDocumentFile(nullptr);
			WatchFile(nullptr);
			Assert::IsFalse(WatchedFileChanged() != FALSE);
			Assert::AreEqual((int)IDYES, ConfirmReplaceFile());
		}

		TEST_METHOD(OtherProgramHasItOpen)
		{
			Write("two", 1);
			HANDLE file = CreateFileW(m_path.c_str(), GENERIC_READ | GENERIC_WRITE, 0, nullptr, OPEN_EXISTING, 0, nullptr);
			Assert::IsTrue(file != INVALID_HANDLE_VALUE);
			BOOL changed = WatchedFileChanged();
			CloseHandle(file);
			Assert::IsTrue(changed != FALSE);
		}

		TEST_METHOD(CheckOfAnEarlierFile)
		{
			Write("two", 1);
			CheckWatchedFile();
			WatchFile(nullptr);	// opened again before the check ended
			MSG msg;
			for (int i = 0; i < 500 && !PeekMessageW(&msg, m_window, WM_FILE_CHECKED, WM_FILE_CHECKED, PM_REMOVE); i++)
				Sleep(10);
			WatchedFileChecked();
			Assert::IsFalse(KillTimer(m_window, IDT_FILE_CHANGED) != FALSE);
		}

		TEST_METHOD(SaveAsksOnceThenOffersNothing)
		{
			Write("two", 1);
			Assert::AreEqual((int)IDCANCEL, ConfirmReplaceFile());
			Assert::AreEqual((int)IDS_CHANGED_REPLACE_QUESTION, (int)TestLastQuestion());
			Assert::IsTrue(ComeBack() == false, L"the person already knows about this change");
			Write("three", 2);
			Assert::IsTrue(ComeBack(), L"another change");
		}

		TEST_METHOD(SaveAnswers)
		{
			Write("two", 1);
			TestSetAnswer(IDS_CHANGED_REPLACE);
			Assert::AreEqual((int)IDYES, ConfirmReplaceFile());
			TestSetAnswer(IDS_CHANGED_SAVEAS);
			Assert::AreEqual((int)IDNO, ConfirmReplaceFile());
			TestSetAnswer(IDCANCEL);
			Assert::AreEqual((int)IDCANCEL, ConfirmReplaceFile());
		}
	};
}
