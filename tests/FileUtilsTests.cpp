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

// Tests for file_utils.c: Replace All's string replacement (StrReplace), with and without
// wildcards, the file dialog filter strings, and waiting for the clipboard.

#include "metapad_api.h"
#include <atomic>
#include <thread>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace metapad_tests;

namespace metapad_tests
{
	struct Replaced
	{
		int count;
		std::wstring text;
		DWORD length;
	};

	struct ReplaceOptions
	{
		bool matchCase = true;
		bool wholeWord = false;
		DWORD maxMatches = 0;	// 0: all
		bool wildcards = false;	// parse the find and replace texts' escapes, as the dialogs do
	};

	/** Replaces as Replace All does: the find and replace texts as typed in the dialog. */
	static Replaced Replace(const wchar_t* text, const wchar_t* find, const wchar_t* repl, const ReplaceOptions& o = ReplaceOptions())
	{
		std::vector<wchar_t> f(find, find + wcslen(find) + 1), r(repl, repl + wcslen(repl) + 1);
		LPBYTE findSpec = nullptr, replSpec = nullptr;
		if (o.wildcards) {
			Assert::IsTrue(ParseForEscapeSeqs(f.data(), &findSpec, nullptr) != FALSE, find);
			Assert::IsTrue(ParseForEscapeSeqs(r.data(), &replSpec, nullptr) != FALSE, repl);
		}
		LPTSTR out = nullptr;
		DWORD len = (DWORD)wcslen(text);
		Replaced result;
		result.count = (int)StrReplace(text, &out, &len, f.data(), r.data(), findSpec, replSpec,
			o.matchCase, o.wholeWord, o.maxMatches, 0, FALSE);
		result.text = out ? out : L"(null)";
		result.length = len;
		TestHeapFree(out);
		TestHeapFree(findSpec);
		TestHeapFree(replSpec);
		return result;
	}

	static ReplaceOptions IgnoreCase()
	{
		ReplaceOptions o;
		o.matchCase = false;
		return o;
	}

	static ReplaceOptions WholeWord()
	{
		ReplaceOptions o;
		o.wholeWord = true;
		return o;
	}

	static ReplaceOptions AtMost(DWORD n)
	{
		ReplaceOptions o;
		o.maxMatches = n;
		return o;
	}

	static ReplaceOptions Wildcards()
	{
		ReplaceOptions o;
		o.wildcards = true;
		return o;
	}

	TEST_CLASS(ReplaceTests)
	{
	public:
		TEST_METHOD_INITIALIZE(Reset) { TestResetGlobals(); }

		TEST_METHOD(ReplacesEveryMatch)
		{
			Replaced r = Replace(L"the cat sat on the mat", L"at", L"og");
			Assert::AreEqual(3, r.count);
			Assert::AreEqual(L"the cog sog on the mog", r.text.c_str());
			Assert::AreEqual((int)r.text.size(), (int)r.length);
		}

		TEST_METHOD(ALongerReplacementGrowsTheText)
		{
			Replaced r = Replace(L"aaaa", L"a", L"bbb");
			Assert::AreEqual(4, r.count);
			Assert::AreEqual(L"bbbbbbbbbbbb", r.text.c_str());
			Assert::AreEqual(12, (int)r.length);
		}

		TEST_METHOD(AShorterReplacementShrinksTheText)
		{
			Replaced r = Replace(L"one, two, three", L", ", L"");
			Assert::AreEqual(2, r.count);
			Assert::AreEqual(L"onetwothree", r.text.c_str());
		}

		TEST_METHOD(MatchesDoNotOverlap)
		{
			Replaced r = Replace(L"banana", L"ana", L"_");
			Assert::AreEqual(1, r.count);
			Assert::AreEqual(L"b_na", r.text.c_str());
		}

		TEST_METHOD(MatchesAtTheStartAndTheEnd)
		{
			Replaced r = Replace(L"xmiddlex", L"x", L"[]");
			Assert::AreEqual(2, r.count);
			Assert::AreEqual(L"[]middle[]", r.text.c_str());
		}

		TEST_METHOD(APartialMatchBeforeARealOne)
		{
			Assert::AreEqual(L"aa-b", Replace(L"aaab", L"ab", L"-b").text.c_str());
			Assert::AreEqual(L"abab#", Replace(L"ababac", L"ac", L"#").text.c_str());
		}

		TEST_METHOD(AMatchCanBeginInsideAFailedPartialMatch)
		{
			Assert::AreEqual(L"a#", Replace(L"aaab", L"aab", L"#").text.c_str());
			Assert::AreEqual(L"miss#pi", Replace(L"mississippi", L"issip", L"#").text.c_str());
			Assert::AreEqual(L"xab#x", Replace(L"xababcx", L"abc", L"#").text.c_str());
			Replaced r = Replace(L"AAAB aaab", L"aab", L"#", metapad_tests::IgnoreCase());
			Assert::AreEqual(2, r.count);
			Assert::AreEqual(L"A# a#", r.text.c_str());
		}

		TEST_METHOD(NoMatchLeavesTheTextAlone)
		{
			Replaced r = Replace(L"nothing here", L"xyz", L"!");
			Assert::AreEqual(0, r.count);
			Assert::AreEqual(L"nothing here", r.text.c_str());
		}

		TEST_METHOD(MatchCase)
		{
			Replaced r = Replace(L"Cat cat CAT", L"cat", L"dog");
			Assert::AreEqual(1, r.count);
			Assert::AreEqual(L"Cat dog CAT", r.text.c_str());
		}

		TEST_METHOD(IgnoreCase)
		{
			Replaced r = Replace(L"Cat cat CAT", L"cat", L"dog", metapad_tests::IgnoreCase());
			Assert::AreEqual(3, r.count);
			Assert::AreEqual(L"dog dog dog", r.text.c_str());
		}

		TEST_METHOD(IgnoreCaseBeyondAscii)
		{
			Replaced r = Replace(L"\x00C9t\x00E9 \x00E9T\x00C9", L"\x00E9t\x00E9", L"summer", metapad_tests::IgnoreCase());
			Assert::AreEqual(2, r.count);
			Assert::AreEqual(L"summer summer", r.text.c_str());
		}

		TEST_METHOD(WholeWordsOnly)
		{
			Replaced r = Replace(L"cat catalog bobcat cat_x (cat)", L"cat", L"dog", WholeWord());
			Assert::AreEqual(2, r.count);
			Assert::AreEqual(L"dog catalog bobcat cat_x (dog)", r.text.c_str());
		}

		TEST_METHOD(TextAroundAPartOfAWordIsKept)
		{
			// Each rejected match lost its last character: "catalog" became "caalog".
			Replaced r = Replace(L"catalog bobcat cats concatenate", L"cat", L"dog", WholeWord());
			Assert::AreEqual(0, r.count);
			Assert::AreEqual(L"catalog bobcat cats concatenate", r.text.c_str());
			Assert::AreEqual((int)r.text.size(), (int)r.length);
		}

		TEST_METHOD(AWholeWordRightAfterAPartOfAWord)
		{
			Replaced r = Replace(L"catcat cat", L"cat", L"dog", WholeWord());
			Assert::AreEqual(1, r.count);
			Assert::AreEqual(L"catcat dog", r.text.c_str());
		}

		TEST_METHOD(AtMostNMatches)
		{
			Replaced r = Replace(L"a a a a", L"a", L"b", AtMost(2));
			Assert::AreEqual(2, r.count);
			Assert::AreEqual(L"b b a a", r.text.c_str());
		}

		TEST_METHOD(LineBreaksCanBeReplaced)
		{
			Replaced r = Replace(L"one\rtwo\rthree", L"\r", L", ");
			Assert::AreEqual(2, r.count);
			Assert::AreEqual(L"one, two, three", r.text.c_str());
		}

		TEST_METHOD(EmptyInputsReplaceNothing)
		{
			LPTSTR out = nullptr;
			Assert::AreEqual(0, (int)StrReplace(L"text", &out, nullptr, L"", L"x", nullptr, nullptr, TRUE, FALSE, 0, 0, FALSE));
			Assert::AreEqual(0, (int)StrReplace(L"text", &out, nullptr, nullptr, L"x", nullptr, nullptr, TRUE, FALSE, 0, 0, FALSE));
			Assert::AreEqual(0, (int)StrReplace(nullptr, &out, nullptr, L"t", L"x", nullptr, nullptr, TRUE, FALSE, 0, 0, FALSE));
			Assert::IsNull(out);
		}

		TEST_METHOD(ALargeTextWithManyMatches)
		{
			std::wstring text, expected;
			for (int i = 0; i < 20000; i++) {
				text += L"key=value;";
				expected += L"key: a longer value;";
			}
			Replaced r = Replace(text.c_str(), L"=value", L": a longer value");
			Assert::AreEqual(20000, r.count);
			Assert::IsTrue(expected == r.text);
		}
	};

	TEST_CLASS(WildcardReplaceTests)
	{
	public:
		TEST_METHOD_INITIALIZE(Reset) { TestResetGlobals(); }

		TEST_METHOD(UnderscoreMatchesOneCharacter)
		{
			Replaced r = Replace(L"cat cot cut ct", L"c\\_t", L"X", Wildcards());
			Assert::AreEqual(3, r.count);
			Assert::AreEqual(L"X X X ct", r.text.c_str());
		}

		TEST_METHOD(UnderscoreInTheReplacementIsTheCharacterMatched)
		{
			Replaced r = Replace(L"cat cot", L"c\\_t", L"<\\_>", Wildcards());
			Assert::AreEqual(L"<a> <o>", r.text.c_str());
		}

		TEST_METHOD(StarMatchesAnyRun)
		{
			Replaced r = Replace(L"say \"hi\" and \"bye\"", L"\"\\*\"", L"''", Wildcards());
			Assert::AreEqual(2, r.count);
			Assert::AreEqual(L"say '' and ''", r.text.c_str());
		}

		TEST_METHOD(StarInTheReplacementIsTheRunMatched)
		{
			Replaced r = Replace(L"<b>bold</b> and <b>more</b>", L"<b>\\*</b>", L"**\\***", Wildcards());
			Assert::AreEqual(L"**bold** and **more**", r.text.c_str());
		}

		TEST_METHOD(LiteralWildcardCharactersAreNotWild)
		{
			Replaced r = Replace(L"a*b a?b axb", L"a*b", L"!", Wildcards());
			Assert::AreEqual(1, r.count);
			Assert::AreEqual(L"! a?b axb", r.text.c_str());
		}
	};

	struct Repeated
	{
		int count;
		std::wstring text;
		DWORD passes;
		bool stopped;
	};

	/** Replaces as Full Replace (recur 1) or Replace All (recur 0) does, but without the check that it can end. */
	static Repeated Passes(const wchar_t* text, const wchar_t* find, const wchar_t* repl, DWORD recur, bool wildcards = false)
	{
		std::vector<wchar_t> f(find, find + wcslen(find) + 1), r(repl, repl + wcslen(repl) + 1);
		LPBYTE findSpec = nullptr, replSpec = nullptr;
		if (wildcards) {
			Assert::IsTrue(ParseForEscapeSeqs(f.data(), &findSpec, nullptr) != FALSE, find);
			Assert::IsTrue(ParseForEscapeSeqs(r.data(), &replSpec, nullptr) != FALSE, repl);
		}
		LPCTSTR finds[] = { f.data() }, repls[] = { r.data() };
		LPBYTE findSpecs[] = { findSpec }, replSpecs[] = { replSpec };
		LPTSTR out = nullptr;
		DWORD len = (DWORD)wcslen(text);
		BOOL stopped = FALSE;
		Repeated result;
		result.count = (int)ReplacePasses(text, &out, &len, 1, recur, finds, repls, findSpecs, replSpecs, TRUE, FALSE, 0, 0, FALSE, &result.passes, &stopped);
		result.text = out ? std::wstring(out, len) : L"(null)";
		result.stopped = stopped != FALSE;
		TestHeapFree(out);
		TestHeapFree(findSpec);
		TestHeapFree(replSpec);
		return result;
	}

	/** Whether Full Replace refuses a find and replace pair as endless. */
	static bool Endless(const wchar_t* find, const wchar_t* repl, bool matchCase = true, bool wholeWord = false, bool wildcards = false)
	{
		std::vector<wchar_t> f(find, find + wcslen(find) + 1), r(repl, repl + wcslen(repl) + 1);
		LPBYTE findSpec = nullptr, replSpec = nullptr;
		if (wildcards) {
			Assert::IsTrue(ParseForEscapeSeqs(f.data(), &findSpec, nullptr) != FALSE, find);
			Assert::IsTrue(ParseForEscapeSeqs(r.data(), &replSpec, nullptr) != FALSE, repl);
		}
		bool endless = ReplacementIsAMatch(f.data(), r.data(), findSpec, replSpec, matchCase, wholeWord) != FALSE;
		TestHeapFree(findSpec);
		TestHeapFree(replSpec);
		return endless;
	}

	TEST_CLASS(FullReplaceTests)
	{
	public:
		TEST_METHOD_INITIALIZE(Reset) { TestResetGlobals(); }

		TEST_METHOD(RepeatsUntilNothingIsLeftToReplace)
		{
			Repeated r = Passes(L"one        two", L"  ", L" ", 1);
			Assert::AreEqual(L"one two", r.text.c_str());
			Assert::AreEqual(7, r.count);
			Assert::AreEqual(4UL, r.passes);	// the last pass finds nothing
			Assert::IsFalse(r.stopped);
		}

		TEST_METHOD(ReplaceAllMakesOnePass)
		{
			Repeated r = Passes(L"banana", L"a", L"aa", 0);
			Assert::AreEqual(L"baanaanaa", r.text.c_str());
			Assert::AreEqual(1UL, r.passes);
			Assert::IsFalse(r.stopped);
		}

		TEST_METHOD(AReplacementThatContainsTheFindTextIsEndless)
		{
			Assert::IsTrue(Endless(L"a", L"aa"));
			Assert::IsTrue(Endless(L"a", L"ba"));
			Assert::IsTrue(Endless(L"\\n", L"\\n\\n", true, false, true));
		}

		TEST_METHOD(AReplacementThatShrinksIsNotEndless)
		{
			Assert::IsFalse(Endless(L"  ", L" "));
			Assert::IsFalse(Endless(L"ab", L"b"));
			Assert::IsFalse(Endless(L"a", L""));
		}

		TEST_METHOD(TheCheckFollowsMatchCase)
		{
			Assert::IsFalse(Endless(L"a", L"Ab"));
			Assert::IsTrue(Endless(L"a", L"Ab", false));
		}

		TEST_METHOD(TheCheckFollowsWholeWord)
		{
			Assert::IsFalse(Endless(L"a", L"ab", true, true));
			Assert::IsTrue(Endless(L"a", L"a b", true, true));
		}

		TEST_METHOD(AReplacementWithAWildcardIsLeftToTheLimits)
		{
			Assert::IsFalse(Endless(L"\\_", L"\\_\\_", true, false, true));
		}

		TEST_METHOD(StopsWhenTheTextKeepsGrowing)
		{
			// Each character becomes two, every pass: the text passes its limit long before 1000 passes.
			Repeated r = Passes(L"abc", L"\\_", L"\\_\\_", 1, true);
			Assert::IsTrue(r.stopped);
			Assert::IsTrue(r.passes < 30);
		}

		TEST_METHOD(StopsAfterTheMostPasses)
		{
			// Grows by a character a pass, so only the number of passes stops it.
			Repeated r = Passes(L"a", L"a", L"ba", 1);
			Assert::IsTrue(r.stopped);
			Assert::AreEqual((DWORD)FULL_REPLACE_MAX_PASSES, r.passes);
		}
	};

	TEST_CLASS(FilterStringTests)
	{
		static std::wstring Fixed(const wchar_t* filter)
		{
			wchar_t buf[128];
			wmemset(buf, L'#', ARRAYSIZE(buf));
			StringCchCopyW(buf, ARRAYSIZE(buf) - 2, filter);
			FixFilterString(buf);
			// The double-NUL-terminated list, with each NUL shown as \0.
			size_t len = 0;
			while (buf[len] || buf[len + 1]) len++;
			return Visible(buf, len + 2);
		}

	public:
		TEST_METHOD(BarsBecomeNulsAndTheListEndsWithTwo)
		{
			Assert::AreEqual(L"Text\\0*.txt\\0All\\0*.*\\0\\0", Fixed(L"Text|*.txt|All|*.*|").c_str());
		}

		TEST_METHOD(AMissingFinalBarIsAdded)
		{
			Assert::AreEqual(L"Text\\0*.txt\\0\\0", Fixed(L"Text|*.txt").c_str());
		}

		TEST_METHOD(TextWithoutBarsIsUnchanged)
		{
			wchar_t buf[16] = L"no bars";
			Assert::IsTrue(FixFilterString(buf) == buf);
			Assert::AreEqual(L"no bars", (LPCWSTR)buf);
		}
	};

	/** Counts a text's matches, as Find's Count button does. */
	static int Count(const wchar_t* text, const wchar_t* find, bool matchCase = true, bool wholeWord = false, bool wildcards = false)
	{
		std::vector<wchar_t> f(find, find + wcslen(find) + 1);
		LPBYTE spec = nullptr;
		if (wildcards) Assert::IsTrue(ParseForEscapeSeqs(f.data(), &spec, nullptr) != FALSE, find);
		int n = (int)CountMatches(text, (DWORD)wcslen(text), f.data(), spec, matchCase, wholeWord);
		TestHeapFree(spec);
		return n;
	}

	static int Words(const wchar_t* text)
	{
		return (int)CountWords(text, (DWORD)wcslen(text));
	}

	TEST_CLASS(CountTests)
	{
	public:
		TEST_METHOD_INITIALIZE(Reset) { TestResetGlobals(); }

		TEST_METHOD(MatchesAreCounted)
		{
			Assert::AreEqual(3, Count(L"one two one\rone", L"one"));
			Assert::AreEqual(0, Count(L"one two", L"three"));
			Assert::AreEqual(0, Count(L"", L"one"));
			Assert::AreEqual(2, Count(L"aaaaa", L"aa"), L"matches don't overlap");
		}

		TEST_METHOD(MatchesFollowTheCheckBoxes)
		{
			Assert::AreEqual(1, Count(L"One one", L"one"));
			Assert::AreEqual(2, Count(L"One one", L"one", false));
			Assert::AreEqual(2, Count(L"one ones (one)", L"one", true, true));
			Assert::AreEqual(2, Count(L"a1 ab ba", L"a\\_", true, false, true), L"an a and any character");
		}

		TEST_METHOD(WordsAreBetweenSpaces)
		{
			Assert::AreEqual(0, Words(L""));
			Assert::AreEqual(0, Words(L" \t\r "));
			Assert::AreEqual(1, Words(L"one"));
			Assert::AreEqual(5, Words(L"  It's  a\twell-known\rline - "));
			Assert::AreEqual(3, Words(L"one\x00A0two\x3000three"));
			Assert::AreEqual(1, Words(L"caf\x00E9"));
		}

		// SearchText, as highlighting uses it: every match in a piece of the text (the part in view).
		static std::wstring Matches(const wchar_t* text, const wchar_t* find, bool matchCase = true, bool wholeWord = false)
		{
			std::wstring found;
			LONG len = (LONG)wcslen(text);
			CHARRANGE r = { -1, -1 };
			for (LONG from = 0; from < len; from = max(r.cpMax, from + 1)) {
				r = SearchText(text, len, find, from, from, TRUE, wholeWord, matchCase, FALSE, nullptr);
				if (r.cpMin < 0)
					break;
				found += (found.empty() ? L"" : L",") + std::to_wstring(r.cpMin) + L"-" + std::to_wstring(r.cpMax);
			}
			return found;
		}

		TEST_METHOD(SearchTextFindsEachMatchInAPieceOfText)
		{
			Assert::AreEqual(L"0-3,8-11", Matches(L"one two one", L"one").c_str());
			Assert::AreEqual(L"0-3,4-7", Matches(L"One one", L"one", false).c_str());
			Assert::AreEqual(L"4-7", Matches(L"One one", L"one").c_str(), L"match case");
			Assert::AreEqual(L"0-3,9-12", Matches(L"one ones one", L"one", true, true).c_str(), L"whole word, at the piece's ends too");
			Assert::AreEqual(L"0-2,2-4", Matches(L"aaaaa", L"aa").c_str(), L"matches don't overlap");
			Assert::AreEqual(L"", Matches(L"one", L"").c_str(), L"nothing to find");
		}

		// Find as you type: the first match from home, wrapping around.
		static std::wstring FromHome(const std::wstring& text, const wchar_t* find, LONG homeStart, LONG homeEnd, bool down = true)
		{
			CHARRANGE r = SearchFromHome(text.c_str(), (LONG)text.size(), find, CHARRANGE{ homeStart, homeEnd }, down, FALSE, FALSE, NULL);
			return std::to_wstring(r.cpMin) + L"-" + std::to_wstring(r.cpMax);
		}

		TEST_METHOD(FindAsYouTypeFindsTheFirstMatchFromHome)
		{
			const std::wstring text = L"cat car cart";
			Assert::AreEqual(L"4-6", FromHome(text, L"ca", 1, 1).c_str());
			Assert::AreEqual(L"4-7", FromHome(text, L"car", 1, 1).c_str());
			Assert::AreEqual(L"8-12", FromHome(text, L"cart", 1, 1).c_str(), L"a longer text finds a later match");
			Assert::AreEqual(L"4-6", FromHome(text, L"ca", 1, 1).c_str(), L"and a shorter one the earlier one again");
		}

		TEST_METHOD(FindAsYouTypeFindsTheTextAtHome)
		{
			Assert::AreEqual(L"4-7", FromHome(L"cat car", L"car", 4, 7).c_str(), L"the selected word itself");
			Assert::AreEqual(L"4-6", FromHome(L"cat car", L"ca", 4, 4).c_str(), L"right at the cursor");
		}

		TEST_METHOD(FindAsYouTypeWrapsAround)
		{
			Assert::AreEqual(L"0-3", FromHome(L"cat dog", L"cat", 5, 5).c_str(), L"down, from the top");
			Assert::AreEqual(L"4-7", FromHome(L"cat dog", L"dog", 2, 2, false).c_str(), L"up, from the bottom");
		}

		TEST_METHOD(FindAsYouTypeSearchesUpBeforeHome)
		{
			Assert::AreEqual(L"4-7", FromHome(L"cat cat cat", L"cat", 8, 8, false).c_str());
			Assert::AreEqual(L"8-11", FromHome(L"cat cat cat", L"cat", 8, 11, false).c_str(), L"the selected match itself");
		}

		TEST_METHOD(FindAsYouTypeWithNoMatchFindsNothing)
		{
			Assert::AreEqual(L"-1--1", FromHome(L"cat", L"dog", 0, 0).c_str());
			Assert::AreEqual(L"-1--1", FromHome(L"", L"dog", 0, 0).c_str(), L"empty text");
			Assert::AreEqual(L"0-3", FromHome(L"cat", L"cat", 50, 50).c_str(), L"home beyond the text");
		}

		// The status bar's count of the selected characters: as the file has them.
		TEST_METHOD(CharactersCountLineEndingsAsTheFileWritesThem)
		{
			const wchar_t* text = L"ab\rcd\r";	//the editor's line endings are CR
			Assert::AreEqual(8, (int)CountFileChars(text, 6, FC_LFMT_DOS), L"CR LF is two");
			Assert::AreEqual(6, (int)CountFileChars(text, 6, FC_LFMT_UNIX), L"LF is one");
			Assert::AreEqual(6, (int)CountFileChars(text, 6, FC_LFMT_MAC), L"CR is one");
			Assert::AreEqual(4, (int)CountFileChars(text, 3, FC_LFMT_DOS), L"only the length given: ab and CR LF");
			Assert::AreEqual(0, (int)CountFileChars(text, 0, FC_LFMT_DOS));
		}

		TEST_METHOD(ACharacterOutsideTheBasicPlaneCountsOnce)
		{
			Assert::AreEqual(3, (int)CountFileChars(L"a\xD83D\xDE00z", 4, FC_LFMT_DOS), L"an emoji is two UTF-16 units");
			Assert::AreEqual(1, (int)CountFileChars(L"\xDE00", 1, FC_LFMT_DOS), L"a lone low surrogate counts");
			Assert::AreEqual(1, (int)CountFileChars(L"\xD83D", 1, FC_LFMT_DOS), L"a selection that ends inside a pair");
			Assert::AreEqual(4, (int)CountFileChars(L"caf\x00E9", 4, FC_LFMT_DOS));
		}
	};
	TEST_CLASS(ClipboardTests)
	{
		/** Holds the clipboard open for a time, as a clipboard manager does, and opens it meanwhile. */
		static BOOL OpenWhileHeldFor(DWORD ms, ULONGLONG* waited = nullptr)
		{
			std::atomic<int> held{ 0 };	// 1: it has it, -1: it couldn't get it
			std::thread other([&] {
				HWND owner = CreateWindowExW(0, L"STATIC", L"", 0, 0, 0, 0, 0, HWND_MESSAGE, nullptr, nullptr, nullptr);
				held = OpenClipboardWhenFree(owner) ? 1 : -1;
				Sleep(ms);
				CloseClipboard();
				DestroyWindow(owner);
			});
			while (!held)
				Sleep(1);
			ULONGLONG start = GetTickCount64();
			BOOL opened = held == 1 && OpenClipboardWhenFree(nullptr);
			if (waited)
				*waited = GetTickCount64() - start;
			if (opened)
				CloseClipboard();
			other.join();
			Assert::AreEqual(1, held.load(), L"the other thread got the clipboard");
			return opened;
		}

	public:
		TEST_METHOD(AClipboardInUseIsWaitedFor)
		{
			Assert::IsTrue(OpenWhileHeldFor(200) != FALSE);
		}

		TEST_METHOD(TheWaitEnds)
		{
			ULONGLONG waited;
			Assert::IsFalse(OpenWhileHeldFor(3000, &waited) != FALSE, L"it gave up while the other thread still had it");
			Assert::IsTrue(waited >= CLIPBOARD_WAIT_MS, L"it waited about a second");
			Assert::IsTrue(waited < 2000, L"it gave up after about a second");
		}
	};

	// SelectFound: Find scrolls found text that isn't all in view to the middle of the view.
	TEST_CLASS(SelectFoundTests)
	{
		HMODULE m_richEdit = nullptr;
		HWND m_edit = nullptr;

		LONG FirstRow() { return (LONG)SendMessageW(m_edit, EM_GETFIRSTVISIBLELINE, 0, 0); }

		LONG RowHeight()
		{
			POINT pt0, pt1;
			SendMessageW(m_edit, EM_POSFROMCHAR, (WPARAM)&pt0, SendMessageW(m_edit, EM_LINEINDEX, 0, 0));
			SendMessageW(m_edit, EM_POSFROMCHAR, (WPARAM)&pt1, SendMessageW(m_edit, EM_LINEINDEX, 1, 0));
			return pt1.y - pt0.y;
		}

		/** The rows the editor shows whole. */
		LONG ViewRows()
		{
			RECT rc;
			SendMessageW(m_edit, EM_GETRECT, 0, (LPARAM)&rc);
			return (rc.bottom - rc.top) / RowHeight();
		}

		/** Finds line n (from 0), "line n", as Find does. */
		void FindLine(LONG n)
		{
			CHARRANGE cr;
			cr.cpMin = (LONG)SendMessageW(m_edit, EM_LINEINDEX, n, 0);
			cr.cpMax = cr.cpMin + 4;
			SelectFound(cr);
			SendMessageW(m_edit, EM_EXGETSEL, 0, (LPARAM)&cr);
			Assert::AreEqual((LONG)SendMessageW(m_edit, EM_LINEINDEX, n, 0), cr.cpMin, L"selected");
		}

	public:
		TEST_METHOD_INITIALIZE(CreateEditor)
		{
			std::wstring text;
			TestResetGlobals();
			m_richEdit = LoadLibraryW(L"msftedit.dll");
			Assert::IsNotNull(m_richEdit);
			m_edit = CreateWindowExW(0, MSFTEDIT_CLASS, L"", WS_POPUP | ES_MULTILINE, 0, 0, 400, 600,
				nullptr, nullptr, GetModuleHandleW(nullptr), nullptr);
			Assert::IsNotNull(m_edit);
			SendMessageW(m_edit, EM_SETTEXTMODE, TM_PLAINTEXT, 0);
			TestSetEditor(m_edit, FALSE);
			for (int i = 0; i < 200; i++)
				text += L"line " + std::to_wstring(i) + (i < 199 ? L"\r" : L"");
			SetWindowTextW(m_edit, text.c_str());
			Assert::AreEqual(200L, (LONG)SendMessageW(m_edit, EM_GETLINECOUNT, 0, 0));	// lays out all of the text
			Assert::IsTrue(ViewRows() > 4 && ViewRows() < 100, L"the view shows some of the lines");
		}

		TEST_METHOD_CLEANUP(DestroyEditor)
		{
			TestSetEditor(nullptr, FALSE);
			if (m_edit) DestroyWindow(m_edit);
			if (m_richEdit) FreeLibrary(m_richEdit);
		}

		TEST_METHOD(FoundTextInViewStaysWhereItIs)
		{
			FindLine(3);
			Assert::AreEqual(0L, FirstRow());
		}

		TEST_METHOD(FoundTextBelowTheViewGoesToTheMiddle)
		{
			FindLine(100);
			Assert::AreEqual(100 - (ViewRows() - 1) / 2, FirstRow());
		}

		TEST_METHOD(FoundTextAboveTheViewGoesToTheMiddle)
		{
			SendMessageW(m_edit, EM_LINESCROLL, 0, 150);
			FindLine(100);
			Assert::AreEqual(100 - (ViewRows() - 1) / 2, FirstRow());
		}

		TEST_METHOD(FoundTextNearTheEndGoesAsFarAsTheTextGoes)
		{
			FindLine(198);
			Assert::AreEqual(200 - ViewRows(), FirstRow());
		}

		TEST_METHOD(FoundTextNearTheStartGoesAsFarAsTheTextGoes)
		{
			SendMessageW(m_edit, EM_LINESCROLL, 0, 150);
			FindLine(1);
			Assert::AreEqual(0L, FirstRow());
		}

		TEST_METHOD(FoundTextCutOffAtTheBottomGoesToTheMiddle)
		{
			RECT rc, win;
			LONG height = RowHeight();
			GetWindowRect(m_edit, &win);
			SendMessageW(m_edit, EM_GETRECT, 0, (LPARAM)&rc);
			// Room for 10 rows and half of the 11th.
			SetWindowPos(m_edit, nullptr, 0, 0, win.right - win.left, (win.bottom - win.top) - (rc.bottom - rc.top) + 10 * height + height / 2,
				SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
			Assert::AreEqual(10L, ViewRows());
			FindLine(10);
			Assert::AreEqual(10L - 4, FirstRow());
		}
	};

}
