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
 * @file metapad_api.h
 * @brief metapad's C declarations for the C++ tests, and helpers the tests share.
 *
 * The tests include metapad's own headers, so the compiler checks each call against the
 * declaration the C code is compiled with. globals.h is left out: in C++ it would define
 * metapad's globals a second time. test_support.h reaches them instead.
 */

#pragma once

#define WIN32_LEAN_AND_MEAN
#define _WIN32_WINNT 0x0A00	// Windows 10 and later

#include <windows.h>
#include <commctrl.h>
#include <commdlg.h>
#include <richedit.h>
#include <tchar.h>

#include <string>
#include <vector>

#include "CppUnitTest.h"

extern "C" {
#include "../include/metapad.h"
#include "../include/encoding.h"
#include "../include/dpi.h"
#include "test_support.h"
}

// Last: strsafe.h retires the unbounded string functions (lstrcpy, wsprintf...) for what follows.
#include <strsafe.h>

namespace metapad_tests
{
	/** Bytes as hex ("41 42 43"), so a failed comparison shows what differed. */
	inline std::wstring Hex(const void* data, size_t len)
	{
		static const wchar_t digits[] = L"0123456789ABCDEF";
		const BYTE* p = static_cast<const BYTE*>(data);
		std::wstring s;
		for (size_t i = 0; i < len; i++) {
			if (i) s += L' ';
			s += digits[p[i] >> 4];
			s += digits[p[i] & 0xF];
		}
		return s;
	}

	inline std::wstring Hex(const std::vector<BYTE>& v)
	{
		return Hex(v.data(), v.size());
	}

	/** Text with control characters spelled out (\r \n \t \x14), so a failed comparison is readable. */
	inline std::wstring Visible(const wchar_t* text, size_t len)
	{
		std::wstring s;
		for (size_t i = 0; i < len; i++) {
			wchar_t c = text[i];
			switch (c) {
			case L'\r': s += L"\\r"; break;
			case L'\n': s += L"\\n"; break;
			case L'\t': s += L"\\t"; break;
			case L'\0': s += L"\\0"; break;
			default:
				if (c < 0x20) {
					wchar_t buf[8];
					StringCchPrintfW(buf, ARRAYSIZE(buf), L"\\x%02X", (unsigned)c);
					s += buf;
				} else s += c;
			}
		}
		return s;
	}

	inline std::wstring Visible(const std::wstring& text)
	{
		return Visible(text.c_str(), text.size());
	}

	/**
	 * A copy of some bytes that end exactly where a page that cannot be read begins, so that
	 * code reading past the end of its input faults instead of reading what happens to be there.
	 */
	class GuardedBuffer
	{
	public:
		GuardedBuffer(const void* data, size_t len)
		{
			SYSTEM_INFO si;
			GetSystemInfo(&si);
			m_page = si.dwPageSize;
			m_base = static_cast<BYTE*>(VirtualAlloc(nullptr, m_page * 2, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE));
			DWORD old;
			VirtualProtect(m_base + m_page, m_page, PAGE_NOACCESS, &old);
			m_data = m_base + m_page - len;
			memcpy(m_data, data, len);
		}
		~GuardedBuffer() { VirtualFree(m_base, 0, MEM_RELEASE); }
		GuardedBuffer(const GuardedBuffer&) = delete;
		GuardedBuffer& operator=(const GuardedBuffer&) = delete;
		BYTE* data() { return m_data; }

	private:
		BYTE* m_base;
		BYTE* m_data;
		size_t m_page;
	};

	/** A copy of a string in memory from metapad's heap, for functions that free or replace their input. */
	inline LPTSTR HeapString(const std::wstring& s)
	{
		LPTSTR p = static_cast<LPTSTR>(TestHeapAlloc((s.size() + 1) * sizeof(TCHAR)));
		memcpy(p, s.c_str(), (s.size() + 1) * sizeof(TCHAR));
		return p;
	}
}
