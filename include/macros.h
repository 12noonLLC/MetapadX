/****************************************************************************/
/*                                                                          */
/*   metapad 3.6+                                                           */
/*                                                                          */
/*   Copyright (C) 2021 SoBiT Corp                                          */
/*   Copyright (C) 2013 Mario Rugiero                                       */
/*   Copyright (C) 1999-2011 Alexander Davidson                             */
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

#ifndef MACROS_H
#define MACROS_H

//The unit tests define these first, to record messages instead of showing them (see tests/test_hooks.h).
#ifndef ERROROUT
#define ERROROUT(_x) MessageBox(hwnd, _x, GetString(STR_METAPAD), MB_OK | MB_ICONEXCLAMATION)
#endif
#ifndef MSGOUT
#define MSGOUT(_x) MessageBox(hwnd, _x, GetString(STR_METAPAD), MB_OK | MB_ICONINFORMATION)
#endif
#ifndef DBGOUT
#define DBGOUT(_x, _y) MessageBox(hwnd, _x, _y, MB_OK | MB_ICONEXCLAMATION)
#endif

#define MAX(x,y)		((x)>(y)?(x):(y))
#define MIN(x,y)		((x)<(y)?(x):(y))
#define WIDTH(x)		(x.right - x.left + 1)
#define HEIGHT(x)		(x.bottom - x.top + 1)
//The number of elements of an array. The MinGW build fails to compile when x is a pointer
//(see unix/mingw-build.sh): sizeof would give the size of the pointer.
#if defined(__GNUC__) && !defined(__cplusplus)
#define ARRLEN_IS_ARRAY(x)	(0 * sizeof(struct { int not_an_array : 1 - 2 * __builtin_types_compatible_p(__typeof__(x), __typeof__(&(x)[0])); }))
#else
#define ARRLEN_IS_ARRAY(x)	0
#endif
#define ARRLEN(x)		(sizeof(x)/sizeof(*(x)) + ARRLEN_IS_ARRAY(x))

//The length of gTmpBuf, scratch space for the UI code (declared in globals.h)
#define GTMPBUF_LEN		MAX(MAX(MAXFN*2+MAXSTRING*2,MAXMACRO),MAX(MAXFIND,MAXINSERT))

#ifdef _DEBUG
#define FREE(x) {\
	{ DWORD __v; LPVOID __x = (LPVOID)x; if (__x) __v = *((DWORD*)__x);\
	/*if (x) printf("FREE %08X : %.32ls\n", x, x);*/\
	if (x) HeapFree(globalHeap, 0, (HGLOBAL)x);\
	/*if (__x && __v == *((DWORD*)__x)) { printf("BAD FREE!"); }*/ }\
	x = NULL; }
#else
#define FREE(x) {\
	if (x) HeapFree(globalHeap, 0, (HGLOBAL)x);\
	x = NULL; }
#endif

#define SSTRCPY(tgt, src) SSTRCPYAO(tgt, src, 1, 0)
#define SSTRCPYA(tgt, src, add) SSTRCPYAO(tgt, src, add, 0)
#define SSTRCPYO(tgt, src, ofs) SSTRCPYAO(tgt, src, 1, ofs)
#define SSTRCPYAO(tgt, src, add, ofs) {\
	if (tgt) HeapFree(globalHeap, 0, (HGLOBAL)tgt);\
	if (src && *src) {\
		tgt = (LPTSTR)HeapAlloc(globalHeap, 0, (lstrlen(src)+add+ofs) * sizeof(TCHAR));\
		if (tgt) StringCchCopy(tgt+ofs, lstrlen(src)+add, src);\
	} else tgt = NULL; }
#define SCNUL(x)		SCNULD(x, _T(""))
#define SCNUL8(x)		SCNULD(x, _T("        "))
#define SCNULD(x, def)	(x ? x : def)
/*#define ALLOCF(x, t, f, sz) {\
	x = (t)HeapAlloc(globalHeap, f, sz);\
	if (!x) ReportLastError();\
}
#define ALLOCF(t, f, sz) ((t)HeapAlloc(globalHeap, f, sz))
#define ALLOC(t, sz) ALLOCF(t, 0, sz)
#define ALLOCZ(t, sz) ALLOCF(t, HEAP_ZERO_MEMORY, sz)
#define ALLOCS(sz) ALLOC(LPTSTR, ((sz)+1) * sizeof(TCHAR))
#define ALLOCSZ(sz) ALLOCZ(LPTSTR, ((sz)+1) * sizeof(TCHAR))*/
#define GROWBUF(old, new, len, alen, pos, type, size) {\
	if (len > alen) {\
		alen = ((len + 1) / 2) * 3;\
		if (!(new = (type)HeapAlloc(globalHeap, 0, (alen+1) * sizeof(size)))) {\
			ReportLastError();\
			return 0;\
		}\
		StringCchCopyN(new, (alen)+1, old, pos - old);\
		pos = new + (pos - old);\
		FREE(old);\
		old = new;\
	} }

#define RAND() ((randVal = randVal * 214013L + 2531011L) >> 16)


#ifdef _DEBUG

#define DUMP(o, l, f) {\
	DWORD d;\
	HANDLE hFile = (HANDLE)CreateFile((f)?(f):(_T("__DUMP")), GENERIC_WRITE, 0, NULL, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);\
	WriteFile(hFile, o, l, &d, NULL);\
	SetEndOfFile(hFile);\
	CloseHandle(hFile);\
	}

#endif

#endif
