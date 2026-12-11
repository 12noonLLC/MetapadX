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

// Tests for encoding.c: base-N codecs, byte order marks, line endings, text decoding and
// encoding, number formatting.

#include "metapad_api.h"

#include <climits>
#include <cstring>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace metapad_tests;

namespace metapad_tests
{
	/** What DecodeBase returned, the bytes it decoded, and where in the code it stopped. */
	struct Decoded
	{
		INT result;
		std::vector<BYTE> bytes;
		size_t consumed;	// characters read: where decoding stopped
	};

	static Decoded Decode(BYTE base, const wchar_t* code, INT len = -1, BYTE extractMode = 0, BYTE alignMode = 0)
	{
		BYTE buf[256];
		memset(buf, 0xCC, sizeof(buf));
		LPCTSTR end = nullptr;
		Decoded d;
		d.result = DecodeBase(base, code, buf, len, extractMode, alignMode, FALSE, &end);
		if (d.result > 0)
			d.bytes.assign(buf, buf + d.result);
		d.consumed = end ? (size_t)(end - code) : (size_t)-1;
		return d;
	}

	static std::wstring Encode(BYTE base, const std::vector<BYTE>& bytes, INT* result = nullptr)
	{
		std::vector<BYTE> in(bytes);
		in.push_back(0);
		// Base 2 is the longest: 8 digits per byte, and the terminator.
		std::vector<wchar_t> code(bytes.size() * 8 + 16, L'#');
		INT r = EncodeBase(base, in.data(), code.data(), (INT)bytes.size(), nullptr);
		if (result) *result = r;
		return r >= 0 ? std::wstring(code.data()) : std::wstring();
	}

	TEST_CLASS(DecodeBaseTests)
	{
	public:
		TEST_METHOD_INITIALIZE(Reset) { TestResetGlobals(); }

		TEST_METHOD(HexDecodesPairsOfDigits)
		{
			Decoded d = Decode(16, L"414243");
			Assert::AreEqual(3, (int)d.result);
			Assert::AreEqual(L"41 42 43", Hex(d.bytes).c_str());
			Assert::AreEqual(6, (int)d.consumed, L"end points at the terminator");
		}

		TEST_METHOD(HexIsCaseInsensitive)
		{
			Assert::AreEqual(L"6A 6B AB CD", Hex(Decode(16, L"6a6BabCD").bytes).c_str());
		}

		TEST_METHOD(HexOddLengthIsAnAlignmentErrorWhenEnforced)
		{
			Assert::AreEqual(-2, (int)Decode(16, L"414").result);
		}

		TEST_METHOD(HexOddLengthAlignedWithALeadingZero)
		{
			Decoded d = Decode(16, L"141", -1, 0, 1);
			Assert::AreEqual(L"01 41", Hex(d.bytes).c_str());
		}

		TEST_METHOD(HexOddLengthAlignedWithATrailingZero)
		{
			Decoded d = Decode(16, L"414", -1, 0, 2);
			Assert::AreEqual(L"41 40", Hex(d.bytes).c_str());
		}

		TEST_METHOD(InvalidCharacterIsAnErrorInStrictMode)
		{
			Assert::AreEqual(-1, (int)Decode(16, L"41G2").result);
			Assert::AreEqual(0, TestMessageCount(), L"no message unless asked for");
		}

		TEST_METHOD(InvalidCharacterEndsTheCodeInStopMode)
		{
			Decoded d = Decode(16, L"4142G3", -1, 1);
			Assert::AreEqual(L"41 42", Hex(d.bytes).c_str());
			Assert::AreEqual(4, (int)d.consumed, L"end points at the invalid character");
		}

		TEST_METHOD(InvalidCharactersAreSkippedInSkipMode)
		{
			Assert::AreEqual(L"41 42", Hex(Decode(16, L"41-42", -1, 2).bytes).c_str());
		}

		TEST_METHOD(InvalidCharactersAreZeroInZeroMode)
		{
			Assert::AreEqual(L"41 00 42", Hex(Decode(16, L"41zz42", -1, 3).bytes).c_str());
		}

		TEST_METHOD(ControlCharactersAreIgnored)
		{
			Assert::AreEqual(L"41 42", Hex(Decode(16, L"41\r\n4\t2").bytes).c_str());
		}

		TEST_METHOD(LengthLimitsTheCharactersRead)
		{
			Decoded d = Decode(16, L"414243", 4);
			Assert::AreEqual(L"41 42", Hex(d.bytes).c_str());
			Assert::AreEqual(4, (int)d.consumed);
		}

		TEST_METHOD(Base64DecodesGroupsOfFour)
		{
			Assert::AreEqual(L"41 42 43", Hex(Decode(64, L"QUJD").bytes).c_str());
			Assert::AreEqual(L"4D 61 6E 79", Hex(Decode(64, L"TWFueQ==").bytes).c_str());
		}

		TEST_METHOD(Base64PaddingEndsTheData)
		{
			Assert::AreEqual(L"41 42", Hex(Decode(64, L"QUI=").bytes).c_str());
			Assert::AreEqual(L"41", Hex(Decode(64, L"QQ==").bytes).c_str());
		}

		TEST_METHOD(BinaryDecodesGroupsOfEight)
		{
			Assert::AreEqual(L"41 FF", Hex(Decode(2, L"0100000111111111").bytes).c_str());
		}

		TEST_METHOD(DecimalDecodesGroupsOfThree)
		{
			Assert::AreEqual(L"41 FF 00", Hex(Decode(10, L"065255000").bytes).c_str());
		}

		TEST_METHOD(OctalDecodesGroupsOfThree)
		{
			Assert::AreEqual(L"41 FF", Hex(Decode(8, L"101377").bytes).c_str());
		}

		TEST_METHOD(Base36UsesLettersAsDigits)
		{
			Assert::AreEqual(L"FF 00", Hex(Decode(36, L"7300").bytes).c_str());
		}

		TEST_METHOD(UnsupportedBasesAreRejected)
		{
			Assert::AreEqual(-3, (int)Decode(0, L"00").result);
			Assert::AreEqual(-3, (int)Decode(1, L"00").result);
			Assert::AreEqual(-3, (int)Decode(37, L"00").result);
			Assert::AreEqual(-3, (int)Decode(63, L"00").result);
			Assert::AreEqual(-3, (int)Decode(65, L"00").result);
		}

		TEST_METHOD(EmptyCodeDecodesToNothing)
		{
			BYTE buf[4];
			Assert::AreEqual(0, (int)DecodeBase(16, L"", buf, -1, 0, 0, FALSE, nullptr));
			Assert::AreEqual(0, (int)DecodeBase(16, nullptr, buf, -1, 0, 0, FALSE, nullptr));
		}

		TEST_METHOD(ErrorIsReportedWhenAsked)
		{
			BYTE buf[8];
			Assert::AreEqual(-1, (int)DecodeBase(16, L"4G", buf, -1, 0, 0, TRUE, nullptr));
			Assert::AreEqual(1, TestMessageCount());
		}
	};

	TEST_CLASS(EncodeBaseTests)
	{
	public:
		TEST_METHOD_INITIALIZE(Reset) { TestResetGlobals(); }

		TEST_METHOD(HexUsesTwoLowercaseDigitsPerByte)
		{
			INT r;
			Assert::AreEqual(L"4142ff00", Encode(16, { 0x41, 0x42, 0xFF, 0x00 }, &r).c_str());
			Assert::AreEqual(8, (int)r);
		}

		TEST_METHOD(Base64PadsTheLastGroup)
		{
			Assert::AreEqual(L"QUJD", Encode(64, { 'A', 'B', 'C' }).c_str());
			Assert::AreEqual(L"QUI=", Encode(64, { 'A', 'B' }).c_str());
			Assert::AreEqual(L"QQ==", Encode(64, { 'A' }).c_str());
			Assert::AreEqual(L"TWFueQ==", Encode(64, { 'M', 'a', 'n', 'y' }).c_str());
		}

		TEST_METHOD(Base64ReturnsTheLengthIncludingPadding)
		{
			INT r;
			Encode(64, { 'A' }, &r);
			Assert::AreEqual(4, (int)r);
		}

		TEST_METHOD(BinaryUsesEightDigitsPerByte)
		{
			Assert::AreEqual(L"0100000111111111", Encode(2, { 0x41, 0xFF }).c_str());
		}

		TEST_METHOD(DecimalUsesThreeDigitsPerByte)
		{
			Assert::AreEqual(L"065255000", Encode(10, { 0x41, 0xFF, 0x00 }).c_str());
		}

		TEST_METHOD(OctalUsesThreeDigitsPerByte)
		{
			Assert::AreEqual(L"101377", Encode(8, { 0x41, 0xFF }).c_str());
		}

		TEST_METHOD(NothingEncodesToAnEmptyString)
		{
			INT r;
			Assert::AreEqual(L"", Encode(16, {}, &r).c_str());
			Assert::AreEqual(0, (int)r);
		}

		TEST_METHOD(NegativeLengthEncodesUpToAZeroByte)
		{
			BYTE in[] = { 0x12, 0x34, 0x00, 0x56 };
			wchar_t code[16];
			Assert::AreEqual(4, (int)EncodeBase(16, in, code, -1, nullptr));
			Assert::AreEqual(L"1234", (LPCWSTR)code);
		}

		TEST_METHOD(EndPointsPastTheLastByteEncoded)
		{
			BYTE in[] = { 1, 2, 3, 4 };
			wchar_t code[16];
			LPBYTE end = nullptr;
			EncodeBase(16, in, code, 3, &end);
			Assert::IsTrue(end == in + 3);
		}

		TEST_METHOD(UnsupportedBasesAreRejected)
		{
			INT r;
			Encode(1, { 1 }, &r);
			Assert::AreEqual(-3, (int)r);
			Encode(40, { 1 }, &r);
			Assert::AreEqual(-3, (int)r);
			Encode(65, { 1 }, &r);
			Assert::AreEqual(-3, (int)r);
		}

		TEST_METHOD(EveryByteRoundTripsInEverySupportedBase)
		{
			std::vector<BYTE> all;
			for (int i = 0; i < 256; i++) all.push_back((BYTE)i);
			int bases[36];
			int n = 0;
			for (int b = 2; b <= 36; b++) bases[n++] = b;
			bases[n++] = 64;
			for (int i = 0; i < n; i++) {
				BYTE base = (BYTE)bases[i];
				// Every length up to 7 (to cover each base 64 remainder), then all 256 values.
				for (size_t len = 1; len <= 8; len++) {
					std::vector<BYTE> data(len == 8 ? all : std::vector<BYTE>(all.begin() + 100, all.begin() + 100 + len));
					std::wstring code = Encode(base, data);
					std::vector<BYTE> decoded(data.size() + 8, 0xCC);
					INT r = DecodeBase(base, code.c_str(), decoded.data(), -1, 0, 0, FALSE, nullptr);
					wchar_t msg[64];
					StringCchPrintfW(msg, ARRAYSIZE(msg), L"base %d, %d bytes", (int)base, (int)data.size());
					Assert::AreEqual((int)data.size(), (int)r, msg);
					decoded.resize(r);
					Assert::AreEqual(Hex(data).c_str(), Hex(decoded).c_str(), false, msg);
				}
			}
		}
	};

	TEST_CLASS(ByteOrderMarkTests)
	{
	public:
		TEST_METHOD(DetectsUtf8)
		{
			BYTE data[] = { 0xEF, 0xBB, 0xBF, 'A' };
			DWORD len = sizeof(data);
			Assert::AreEqual((int)FC_ENC_UTF8, (int)CheckBOM(data, &len));
			Assert::AreEqual(3, (int)len);
		}

		TEST_METHOD(DetectsUtf16LittleEndian)
		{
			BYTE data[] = { 0xFF, 0xFE, 'A', 0 };
			DWORD len = sizeof(data);
			Assert::AreEqual((int)FC_ENC_UTF16, (int)CheckBOM(data, &len));
			Assert::AreEqual(2, (int)len);
		}

		TEST_METHOD(DetectsUtf16BigEndian)
		{
			BYTE data[] = { 0xFE, 0xFF, 0, 'A' };
			DWORD len = sizeof(data);
			Assert::AreEqual((int)FC_ENC_UTF16BE, (int)CheckBOM(data, &len));
			Assert::AreEqual(2, (int)len);
		}

		TEST_METHOD(NoMarkIsUnknown)
		{
			BYTE data[] = { 'A', 'B', 'C' };
			DWORD len = sizeof(data);
			Assert::AreEqual((int)FC_ENC_UNKNOWN, (int)CheckBOM(data, &len));
			Assert::AreEqual(0, (int)len);
		}

		TEST_METHOD(APartialMarkIsUnknown)
		{
			BYTE data[] = { 0xEF, 0xBB };
			DWORD len = sizeof(data);
			Assert::AreEqual((int)FC_ENC_UNKNOWN, (int)CheckBOM(data, &len));
		}

		TEST_METHOD(NullBufferIsUnknown)
		{
			DWORD len = 10;
			Assert::AreEqual((int)FC_ENC_UNKNOWN, (int)CheckBOM(nullptr, &len));
			Assert::AreEqual(0, (int)len);
			Assert::AreEqual((int)FC_ENC_UNKNOWN, (int)CheckBOM(nullptr, nullptr));
		}

		TEST_METHOD(GetBomReturnsTheMarkForEachUnicodeEncoding)
		{
			LPBYTE bom = nullptr;
			Assert::AreEqual(3, (int)GetBOM(&bom, FC_ENC_UTF8));
			Assert::AreEqual(L"EF BB BF", Hex(bom, 3).c_str());
			Assert::AreEqual(2, (int)GetBOM(&bom, FC_ENC_UTF16));
			Assert::AreEqual(L"FF FE", Hex(bom, 2).c_str());
			Assert::AreEqual(2, (int)GetBOM(&bom, FC_ENC_UTF16BE));
			Assert::AreEqual(L"FE FF", Hex(bom, 2).c_str());
		}

		TEST_METHOD(GetBomReturnsNothingForOtherEncodings)
		{
			LPBYTE bom = nullptr;
			Assert::AreEqual(0, (int)GetBOM(&bom, FC_ENC_ANSI));
			Assert::IsNull(bom);
			Assert::AreEqual(0, (int)GetBOM(nullptr, FC_ENC_UTF8));
		}

		TEST_METHOD(GetBomAndCheckBomAgree)
		{
			WORD encodings[] = { FC_ENC_UTF8, FC_ENC_UTF16, FC_ENC_UTF16BE };
			for (WORD enc : encodings) {
				LPBYTE bom;
				WORD n = GetBOM(&bom, enc);
				BYTE data[8] = { 0 };
				memcpy(data, bom, n);
				DWORD len = sizeof(data);
				Assert::AreEqual((int)enc, (int)CheckBOM(data, &len));
				Assert::AreEqual((int)n, (int)len);
			}
		}
	};

	TEST_CLASS(Utf8DetectionTests)
	{
		/** Copies into a zero-padded buffer: IsTextUTF8 reads up to 3 bytes past a lead byte. */
		static BOOL IsUtf8(const char* text)
		{
			BYTE buf[64] = { 0 };
			memcpy(buf, text, strlen(text));
			return IsTextUTF8(buf);
		}

	public:
		TEST_METHOD(PlainAsciiIsNotReportedAsUtf8)
		{
			Assert::IsFalse(IsUtf8("plain text\r\n"));
		}

		TEST_METHOD(TwoByteSequencesAreUtf8)
		{
			Assert::IsTrue(IsUtf8("caf\xC3\xA9"));
		}

		TEST_METHOD(ThreeByteSequencesAreUtf8)
		{
			Assert::IsTrue(IsUtf8("price \xE2\x82\xAC" "5"));
		}

		TEST_METHOD(FourByteSequencesAreUtf8)
		{
			Assert::IsTrue(IsUtf8("smile \xF0\x9F\x98\x80!"));
		}

		TEST_METHOD(ALoneContinuationByteIsNotUtf8)
		{
			Assert::IsFalse(IsUtf8("abc\x80"));
		}

		TEST_METHOD(ATruncatedSequenceIsNotUtf8)
		{
			Assert::IsFalse(IsUtf8("caf\xC3"));
			Assert::IsFalse(IsUtf8("\xE2\x82"));
		}

		TEST_METHOD(Windows1252TextIsNotUtf8)
		{
			Assert::IsFalse(IsUtf8("caf\xE9 cr\xE8me"));
		}

		TEST_METHOD(ALeadByteAtTheEndIsNotReadPast)
		{
			// The terminator is the last readable byte: reading further faults.
			const BYTE text[] = { 'a', 0xE2, 0 };
			GuardedBuffer buf(text, sizeof(text));
			Assert::IsFalse(IsTextUTF8(buf.data()));
			const BYTE text4[] = { 0xF0, 0x9F, 0 };
			GuardedBuffer buf4(text4, sizeof(text4));
			Assert::IsFalse(IsTextUTF8(buf4.data()));
		}
	};

	TEST_CLASS(LineFormatTests)
	{
		struct Counts
		{
			WORD format;
			DWORD cr, lf, strays, subs;
			BOOL binary;
		};

		static Counts Detect(const wchar_t* text, DWORD len = 0, WORD preferred = 0)
		{
			Counts c = {};
			c.format = GetLineFmt(text, len, preferred, &c.cr, &c.lf, &c.strays, &c.subs, &c.binary);
			return c;
		}

	public:
		TEST_METHOD_INITIALIZE(Reset) { TestResetGlobals(); }

		TEST_METHOD(CrLfIsDos)
		{
			Counts c = Detect(L"a\r\nb\r\n");
			Assert::AreEqual((int)FC_LFMT_DOS, (int)c.format);
			Assert::AreEqual(2, (int)c.cr);
			Assert::AreEqual(2, (int)c.lf);
			Assert::AreEqual(0, (int)c.strays);
		}

		TEST_METHOD(LfIsUnix)
		{
			Counts c = Detect(L"a\nb\n");
			Assert::AreEqual((int)FC_LFMT_UNIX, (int)c.format);
			Assert::AreEqual(0, (int)c.cr);
			Assert::AreEqual(2, (int)c.lf);
		}

		TEST_METHOD(CrIsMac)
		{
			Counts c = Detect(L"a\rb\r");
			Assert::AreEqual((int)FC_LFMT_MAC, (int)c.format);
			Assert::AreEqual(2, (int)c.cr);
			Assert::AreEqual(0, (int)c.lf);
		}

		TEST_METHOD(CrLfWithALoneLfIsMixed)
		{
			Counts c = Detect(L"a\r\nb\nc\r\n");
			Assert::AreEqual((int)FC_LFMT_MIXED, (int)c.format);
			Assert::AreEqual(1, (int)c.strays);
		}

		TEST_METHOD(CrLfWithALoneCrIsMixed)
		{
			Counts c = Detect(L"a\r\nb\rc");
			Assert::AreEqual((int)FC_LFMT_MIXED, (int)c.format);
			Assert::AreEqual(1, (int)c.strays);
		}

		TEST_METHOD(NoLineBreaksTakesThePreferredFormat)
		{
			Assert::AreEqual((int)FC_LFMT_UNIX, (int)Detect(L"one line", 0, FC_LFMT_UNIX).format);
			Assert::AreEqual((int)FC_LFMT_DOS, (int)Detect(L"one line").format);
		}

		TEST_METHOD(LengthLimitsTheTextExamined)
		{
			Assert::AreEqual((int)FC_LFMT_DOS, (int)Detect(L"a\r\nb\nc", 3).format);
		}

		TEST_METHOD(ANulWithinTheLengthIsBinary)
		{
			Assert::IsTrue(Detect(L"a\0b\r\n", 5).binary != FALSE);
			Assert::IsFalse(Detect(L"ab\r\n", 4).binary != FALSE);
		}

		TEST_METHOD(StraysNeedNotBeCounted)
		{
			// Without the nStrays out parameter, a stray line break must not be counted through NULL.
			DWORD cr, lf;
			Assert::AreEqual((int)FC_LFMT_MIXED, (int)GetLineFmt(L"a\r\nb\rc", 0, 0, &cr, &lf, nullptr, nullptr, nullptr));
			Assert::AreEqual((int)FC_LFMT_MIXED, (int)GetLineFmt(L"a\nb\r\n", 0, 0, &cr, &lf, nullptr, nullptr, nullptr));
		}

		TEST_METHOD(SubstituteCharactersAreCounted)
		{
			Assert::AreEqual(2, (int)Detect(L"a\x14" L"b\x14").subs);
		}
	};

	TEST_CLASS(LineFormatConversionTests)
	{
	public:
		TEST_METHOD_INITIALIZE(Reset) { TestResetGlobals(); }

		TEST_METHOD(ExportToDosAddsLfAfterEachCr)
		{
			LPTSTR text = HeapString(L"a\rb\r");
			LPTSTR original = text;
			DWORD chars = 4;
			BOOL dirty = FALSE;
			ExportLineFmt(&text, &chars, FC_LFMT_DOS, (DWORD)-1, &dirty);
			Assert::AreEqual(L"a\\r\\nb\\r\\n", Visible(text, chars).c_str());
			Assert::AreEqual(6, (int)chars);
			Assert::IsTrue(dirty != FALSE, L"a new buffer, which the caller frees");
			Assert::IsTrue(text != original);
			TestHeapFree(original);
			TestHeapFree(text);
		}

		TEST_METHOD(ExportToDosFreesTheOldBufferWhenItWasDirty)
		{
			LPTSTR text = HeapString(L"x\r");
			DWORD chars = 0;	// 0: measure the string
			BOOL dirty = TRUE;
			ExportLineFmt(&text, &chars, FC_LFMT_DOS, 1, &dirty);
			Assert::AreEqual(L"x\\r\\n", Visible(text, chars).c_str());
			TestHeapFree(text);
		}

		TEST_METHOD(ExportToUnixReplacesCrInPlace)
		{
			LPTSTR text = HeapString(L"a\rb\r");
			LPTSTR original = text;
			DWORD chars = 4;
			BOOL dirty = FALSE;
			ExportLineFmt(&text, &chars, FC_LFMT_UNIX, (DWORD)-1, &dirty);
			Assert::AreEqual(L"a\\nb\\n", Visible(text, chars).c_str());
			Assert::IsTrue(text == original);
			Assert::IsFalse(dirty != FALSE);
			TestHeapFree(text);
		}

		TEST_METHOD(ExportToMacLeavesTheTextAlone)
		{
			LPTSTR text = HeapString(L"a\rb\r");
			DWORD chars = 4;
			ExportLineFmt(&text, &chars, FC_LFMT_MAC, (DWORD)-1, nullptr);
			Assert::AreEqual(L"a\\rb\\r", Visible(text, chars).c_str());
			TestHeapFree(text);
		}

		TEST_METHOD(ExportToMixedRestoresMarkedLineFeeds)
		{
			// ImportLineFmt marks each lone LF with \x14; the editor turns the LF into CR.
			LPTSTR text = HeapString(L"a\rb\x14\rc");
			DWORD chars = 0;
			ExportLineFmt(&text, &chars, FC_LFMT_MIXED, (DWORD)-1, nullptr);
			Assert::AreEqual(L"a\\rb\\nc", Visible(text, chars).c_str());
			TestHeapFree(text);
		}

		TEST_METHOD(ImportMixedMarksEachLineFeed)
		{
			LPTSTR text = HeapString(L"a\r\nb\nc");
			LPTSTR original = text;
			DWORD chars = 6;
			BOOL dirty = FALSE;
			ImportLineFmt(&text, &chars, FC_LFMT_MIXED, 1, 2, 1, 0, &dirty);
			Assert::AreEqual(L"a\\r\\x14\\nb\\x14\\nc", Visible(text, chars).c_str());
			Assert::AreEqual(8, (int)chars);
			Assert::IsTrue(dirty != FALSE);
			TestHeapFree(original);
			TestHeapFree(text);
		}

		TEST_METHOD(ImportOfOtherFormatsChangesNothing)
		{
			LPTSTR text = HeapString(L"a\r\nb");
			LPTSTR original = text;
			DWORD chars = 4;
			ImportLineFmt(&text, &chars, FC_LFMT_DOS, 1, 1, 0, 0, nullptr);
			Assert::IsTrue(text == original);
			Assert::AreEqual(4, (int)chars);
			TestHeapFree(text);
		}

		TEST_METHOD(DeltaCountsTheCharactersExportAdds)
		{
			DWORD chars = 0;
			Assert::AreEqual(2, (int)ExportLineFmtDelta(L"a\rb\r", &chars, FC_LFMT_DOS));
			Assert::AreEqual(6, (int)chars);
			chars = 0;
			Assert::AreEqual(0, (int)ExportLineFmtDelta(L"a\rb\r", &chars, FC_LFMT_UNIX));
			chars = 0;
			Assert::AreEqual(-1, (int)ExportLineFmtDelta(L"a\rb\x14\rc", &chars, FC_LFMT_MIXED));
			Assert::AreEqual(5, (int)chars);
		}

		TEST_METHOD(DeltaPerLineBreakWithoutText)
		{
			Assert::AreEqual(1, (int)ExportLineFmtDelta(nullptr, nullptr, FC_LFMT_DOS));
			Assert::AreEqual(0, (int)ExportLineFmtDelta(nullptr, nullptr, FC_LFMT_UNIX));
			Assert::AreEqual(0, (int)ExportLineFmtDelta(nullptr, nullptr, FC_LFMT_MAC));
			Assert::AreEqual(-1, (int)ExportLineFmtDelta(nullptr, nullptr, FC_LFMT_MIXED));
		}

		TEST_METHOD(ExportLeToUnixConvertsCrLfInPlace)
		{
			LPTSTR text = HeapString(L"a\r\nb\r\n");
			DWORD chars = 6;
			ExportLineFmtLE(&text, &chars, FC_LFMT_UNIX, 2, nullptr);
			Assert::AreEqual(L"a\\nb\\n", Visible(text, chars).c_str());
			Assert::AreEqual(4, (int)chars);
			TestHeapFree(text);
		}

		TEST_METHOD(ExportLeToMacConvertsCrLfInPlace)
		{
			LPTSTR text = HeapString(L"a\r\nb\r\n");
			DWORD chars = 6;
			ExportLineFmtLE(&text, &chars, FC_LFMT_MAC, 2, nullptr);
			Assert::AreEqual(L"a\\rb\\r", Visible(text, chars).c_str());
			TestHeapFree(text);
		}

		TEST_METHOD(BinaryNulsAreShownAsTheNulSymbolAndRestored)
		{
			wchar_t text[] = { L'a', 0, L'b', 0, 0 };
			ImportBinary(text, 4);
			Assert::AreEqual(L"a\x2400" L"b\x2400", (LPCWSTR)text);
			ExportBinary(text, 4);
			Assert::AreEqual(0, memcmp(text, L"a\0b\0", 4 * sizeof(wchar_t)));
		}
	};

	TEST_CLASS(TextDecodingTests)
	{
		/** Decodes bytes; the buffer has room for the terminator DecodeText writes. */
		static std::wstring DecodeBytes(const std::vector<BYTE>& bytes, DWORD format, DWORD* chars = nullptr)
		{
			LPBYTE buf = (LPBYTE)TestHeapAlloc(bytes.size() + 4);
			memcpy(buf, bytes.data(), bytes.size());
			LPBYTE original = buf;
			BOOL dirty = FALSE;
			DWORD n = DecodeText(&buf, (DWORD)bytes.size(), &format, &dirty);
			if (chars) *chars = n;
			std::wstring s((LPCWSTR)buf, n);
			if (buf != original) TestHeapFree(buf);
			TestHeapFree(original);
			return s;
		}

		static std::vector<BYTE> EncodeChars(const std::wstring& text, DWORD format, BOOL* truncated = nullptr)
		{
			LPBYTE buf = (LPBYTE)TestHeapAlloc((text.size() + 2) * sizeof(wchar_t));
			memcpy(buf, text.c_str(), (text.size() + 1) * sizeof(wchar_t));
			LPBYTE original = buf;
			BOOL dirty = FALSE;
			DWORD n = EncodeText(&buf, (DWORD)text.size(), format, &dirty, truncated);
			std::vector<BYTE> bytes(buf, buf + n);
			if (buf != original) TestHeapFree(buf);
			TestHeapFree(original);
			return bytes;
		}

		static const DWORD CP_1252 = 0x80000000 | 1252;

	public:
		TEST_METHOD_INITIALIZE(Reset) { TestResetGlobals(); }

		TEST_METHOD(DecodesUtf8)
		{
			DWORD chars;
			std::wstring s = DecodeBytes({ 'c', 'a', 'f', 0xC3, 0xA9 }, FC_ENC_UTF8, &chars);
			Assert::AreEqual(L"caf\x00E9", s.c_str());
			Assert::AreEqual(4, (int)chars);
			Assert::AreEqual(0, TestMessageCount());
		}

		TEST_METHOD(DecodesUtf8SurrogatePairs)
		{
			std::wstring s = DecodeBytes({ 0xF0, 0x9F, 0x98, 0x80 }, FC_ENC_UTF8);
			Assert::AreEqual(L"\xD83D\xDE00", s.c_str());
		}

		TEST_METHOD(DecodesUtf16LittleEndian)
		{
			Assert::AreEqual(L"ca", DecodeBytes({ 'c', 0, 'a', 0 }, FC_ENC_UTF16).c_str());
		}

		TEST_METHOD(DecodesUtf16BigEndian)
		{
			Assert::AreEqual(L"c\x20AC", DecodeBytes({ 0, 'c', 0x20, 0xAC }, FC_ENC_UTF16BE).c_str());
		}

		TEST_METHOD(DecodesACodePage)
		{
			Assert::AreEqual(L"\x20AC\x00E9", DecodeBytes({ 0x80, 0xE9 }, CP_1252).c_str());
		}

		TEST_METHOD(InvalidUtf8IsReportedAndStillLoaded)
		{
			DWORD chars;
			std::wstring s = DecodeBytes({ 'a', 0xC3, '(', 'b' }, FC_ENC_UTF8, &chars);
			Assert::AreEqual(1, TestMessageCount(), L"the user is warned that data will be lost on saving");
			Assert::AreEqual((int)L'a', (int)s[0]);
			Assert::AreEqual((int)L'b', (int)s[s.size() - 1]);
		}

		TEST_METHOD(NothingDecodesToNothing)
		{
			DWORD format = FC_ENC_UTF8;
			LPBYTE buf = nullptr;
			Assert::AreEqual(0, (int)DecodeText(&buf, 10, &format, nullptr));
			BYTE b[4] = { 'x' };
			buf = b;
			Assert::AreEqual(0, (int)DecodeText(&buf, 0, &format, nullptr));
		}

		TEST_METHOD(EncodesUtf8)
		{
			Assert::AreEqual(L"63 61 66 C3 A9", Hex(EncodeChars(L"caf\x00E9", FC_ENC_UTF8)).c_str());
		}

		TEST_METHOD(EncodesUtf16LittleEndian)
		{
			Assert::AreEqual(L"63 00 AC 20", Hex(EncodeChars(L"c\x20AC", FC_ENC_UTF16)).c_str());
		}

		TEST_METHOD(EncodesUtf16BigEndian)
		{
			Assert::AreEqual(L"00 63 20 AC", Hex(EncodeChars(L"c\x20AC", FC_ENC_UTF16BE)).c_str());
		}

		TEST_METHOD(EncodesACodePage)
		{
			BOOL truncated = FALSE;
			Assert::AreEqual(L"80 E9", Hex(EncodeChars(L"\x20AC\x00E9", CP_1252, &truncated)).c_str());
			Assert::IsFalse(truncated != FALSE);
		}

		TEST_METHOD(CharactersACodePageLacksAreFlagged)
		{
			BOOL truncated = FALSE;
			std::vector<BYTE> bytes = EncodeChars(L"a\x4E2D" L"b", CP_1252, &truncated);
			Assert::IsTrue(truncated != FALSE);
			Assert::AreEqual(3, (int)bytes.size());
		}

		TEST_METHOD(Utf8RoundTripsEveryPlane)
		{
			std::wstring text = L"ASCII \x00E9\x00FC \x20AC \x4E2D\x6587 \xD83D\xDE00 \xD800\xDC00 end";
			std::vector<BYTE> bytes = EncodeChars(text, FC_ENC_UTF8);
			Assert::AreEqual(text.c_str(), DecodeBytes(bytes, FC_ENC_UTF8).c_str());
		}

		TEST_METHOD(Utf16BigEndianRoundTrips)
		{
			std::wstring text = L"\xFEFF mixed \x20AC text \xD83D\xDE00";
			std::vector<BYTE> bytes = EncodeChars(text, FC_ENC_UTF16BE);
			Assert::AreEqual(text.c_str(), DecodeBytes(bytes, FC_ENC_UTF16BE).c_str());
		}
	};

	TEST_CLASS(CodePageNameTests)
	{
	public:
		TEST_METHOD(KnownCodePagesHaveNames)
		{
			Assert::AreEqual(L"UTF-8", GetCPName(65001));
			Assert::AreEqual(L"Latin1 / Western European", GetCPName(1252));
			Assert::AreEqual(L"DOS USA / OEM-US", GetCPName(437));
			Assert::AreEqual(L"Japanese Shift-JIS", GetCPName(932));
		}

		TEST_METHOD(UnknownCodePagesHaveNoName)
		{
			Assert::IsNull(GetCPName(12345));
			Assert::IsNull(GetCPName(65535));
		}

		TEST_METHOD(EveryListedCodePageHasADistinctName)
		{
			WORD n = GetNumKnownCPs();
			Assert::IsTrue(n > 100, L"Windows has over 100 code pages");
			std::vector<WORD> seen;
			for (WORD i = 0; i < n; i++) {
				WORD cp = GetKnownCP(i);
				wchar_t msg[32];
				StringCchPrintfW(msg, ARRAYSIZE(msg), L"index %d, code page %d", (int)i, (int)cp);
				Assert::IsNotNull(GetCPName(cp), msg);
				for (WORD s : seen)
					Assert::AreNotEqual((int)s, (int)cp, msg);
				seen.push_back(cp);
			}
		}

		TEST_METHOD(PrintIncludesTheNumberAndTheName)
		{
			wchar_t buf[128];
			PrintCPName(1252, buf, ARRAYSIZE(buf), L"%d");
			Assert::AreEqual(L"1252 - Latin1 / Western European", (LPCWSTR)buf);
			PrintCPName(12345, buf, ARRAYSIZE(buf), L"CP %d");
			Assert::AreEqual(L"CP 12345", (LPCWSTR)buf);
		}

		TEST_METHOD(PrintStaysWithinTheBufferSize)
		{
			const wchar_t zeros[8] = {};
			GuardedBuffer guarded(zeros, sizeof(zeros));	// a write past these 8 characters faults
			wchar_t* buf = reinterpret_cast<wchar_t*>(guarded.data());
			PrintCPName(1252, buf, 8, L"%d");
			Assert::AreEqual(L"1252 - ", (LPCWSTR)buf);
		}
	};

	TEST_CLASS(NumberFormatTests)
	{
	public:
		TEST_METHOD(NumbersAreGroupedInThreesInEnglish)
		{
			Assert::AreEqual(L"999", FormatNumberForLocale(L"en-US", 999, TRUE, 0));
			Assert::AreEqual(L"1,234", FormatNumberForLocale(L"en-US", 1234, TRUE, 0));
			Assert::AreEqual(L"12,345", FormatNumberForLocale(L"en-US", 12345, TRUE, 0));
			Assert::AreEqual(L"1,234,567", FormatNumberForLocale(L"en-US", 1234567, TRUE, 0));
			Assert::AreEqual(L"100,000", FormatNumberForLocale(L"en-US", 100000, TRUE, 0));
		}

		TEST_METHOD(NegativeNumbersHaveNoSeparatorAfterTheSign)
		{
			Assert::AreEqual(L"-123,456", FormatNumberForLocale(L"en-US", -123456, TRUE, 0));
			Assert::AreEqual(L"-1,234,567", FormatNumberForLocale(L"en-US", -1234567, TRUE, 0));
		}

		TEST_METHOD(GroupingCanBeTurnedOff)
		{
			Assert::AreEqual(L"1234567", FormatNumberForLocale(L"en-US", 1234567, FALSE, 0));
			Assert::AreEqual(L"1234567", FormatNumberForLocale(L"de-DE", 1234567, FALSE, 0));
		}

		TEST_METHOD(TheLocaleChoosesTheSeparator)
		{
			Assert::AreEqual(L"1.234.567", FormatNumberForLocale(L"de-DE", 1234567, TRUE, 0));
		}

		TEST_METHOD(TheLocaleChoosesTheGroups)
		{
			// Indian grouping: three digits, then twos.
			Assert::AreEqual(L"12,34,567", FormatNumberForLocale(L"hi-IN", 1234567, TRUE, 0));
		}

		TEST_METHOD(TheUsersFormatIsTheDefault)
		{
			LPTSTR a = FormatNumber(1234567, TRUE, 0);
			LPTSTR b = FormatNumberForLocale(LOCALE_NAME_USER_DEFAULT, 1234567, TRUE, 1);
			Assert::AreEqual((LPCWSTR)b, (LPCWSTR)a);
		}

		TEST_METHOD(TheExtremesFit)
		{
			Assert::AreEqual(L"9,223,372,036,854,775,807", FormatNumberForLocale(L"en-US", LLONG_MAX, TRUE, 0));
			Assert::AreEqual(L"-9,223,372,036,854,775,808", FormatNumberForLocale(L"en-US", LLONG_MIN, TRUE, 0));
			Assert::AreEqual(L"0", FormatNumberForLocale(L"en-US", 0, TRUE, 0));
		}

		TEST_METHOD(TwoBuffersCanBeUsedAtOnce)
		{
			LPTSTR a = FormatNumberForLocale(L"en-US", 1000000, TRUE, 0);
			LPTSTR b = FormatNumberForLocale(L"en-US", 2000000, TRUE, 1);
			Assert::AreEqual(L"1,000,000", a);
			Assert::AreEqual(L"2,000,000", b);
		}
	};

	TEST_CLASS(DifferenceMapTests)
	{
	public:
		TEST_METHOD(ExpandsByteDeltas)
		{
			BYTE map[] = { 5, 0, 0, 2 };
			ExpandDifMap(map, 1, 4);
			Assert::AreEqual(L"05 06 07 0A", Hex(map, 4).c_str());
		}

		TEST_METHOD(ExpandsWordDeltas)
		{
			WORD map[] = { 100, 0, 9, 65000 };
			ExpandDifMap(map, 2, 4);
			Assert::AreEqual(100, (int)map[0]);
			Assert::AreEqual(101, (int)map[1]);
			Assert::AreEqual(111, (int)map[2]);
			Assert::AreEqual(65112, (int)map[3]);
		}

		TEST_METHOD(ASingleElementIsUnchanged)
		{
			WORD map[] = { 42 };
			ExpandDifMap(map, 2, 1);
			Assert::AreEqual(42, (int)map[0]);
		}
	};

	TEST_CLASS(HashTests)
	{
		static std::vector<BYTE> HashOf(const std::vector<BYTE>& data)
		{
			// EvaHash reads whole 32-byte blocks, so the input is padded with zeros.
			std::vector<BYTE> padded(data);
			padded.resize((data.size() + 31) / 32 * 32 + 32, 0);
			std::vector<BYTE> hash(32);
			EvaHash(padded.data(), (DWORD)data.size(), hash.data());
			return hash;
		}

	public:
		TEST_METHOD(TheSameDataHashesTheSame)
		{
			std::vector<BYTE> data(100, 'x');
			Assert::AreEqual(Hex(HashOf(data)).c_str(), Hex(HashOf(data)).c_str());
		}

		TEST_METHOD(OneChangedByteChangesTheHash)
		{
			std::vector<BYTE> a(100, 'x');
			std::vector<BYTE> b(a);
			b[77] = 'y';
			Assert::IsTrue(HashOf(a) != HashOf(b));
		}

		TEST_METHOD(EachBlockCounts)
		{
			std::vector<BYTE> a(64, 0);
			std::vector<BYTE> b(a);
			b[0] = 1;
			std::vector<BYTE> c(a);
			c[63] = 1;
			Assert::IsTrue(HashOf(a) != HashOf(b));
			Assert::IsTrue(HashOf(a) != HashOf(c));
			Assert::IsTrue(HashOf(b) != HashOf(c));
		}
	};

	TEST_CLASS(ByteSwapTests)
	{
	public:
		TEST_METHOD(SwapsEachPair)
		{
			BYTE data[] = { 1, 2, 3, 4, 5, 6 };
			ReverseBytes(data, 6);
			Assert::AreEqual(L"02 01 04 03 06 05", Hex(data, 6).c_str());
		}

		TEST_METHOD(AnOddLastByteIsLeftAlone)
		{
			BYTE data[] = { 1, 2, 3 };
			ReverseBytes(data, 3);
			Assert::AreEqual(L"02 01 03", Hex(data, 3).c_str());
		}

		TEST_METHOD(NothingPastTheDataIsRead)
		{
			const BYTE data[] = { 1, 2, 3, 4 };
			GuardedBuffer buf(data, sizeof(data));
			ReverseBytes(buf.data(), sizeof(data));
			Assert::AreEqual(L"02 01 04 03", Hex(buf.data(), sizeof(data)).c_str());
		}
	};
}
