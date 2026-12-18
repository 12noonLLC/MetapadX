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

// Tests for brackets.c: where Go To Closing Bracket (Ctrl+]) and Go To Opening Bracket (Ctrl+[)
// put the caret. A | in a text is the caret.

#include "metapad_api.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;
using namespace metapad_tests;

namespace metapad_tests
{
	/** The text with the caret where a command moves it, or "" if it stays. */
	static std::wstring Go(bool closing, const wchar_t* textWithCaret)
	{
		std::wstring text = textWithCaret;
		size_t caret = text.find(L'|');
		Assert::AreNotEqual(std::wstring::npos, caret, L"no caret in the text");
		text.erase(caret, 1);
		LONG to = closing ? FindClosingBracket(text.c_str(), (LONG)text.size(), (LONG)caret)
			: FindOpeningBracket(text.c_str(), (LONG)text.size(), (LONG)caret);
		if (to < 0)
			return L"";
		return text.insert(to, 1, L'|');
	}

	static std::wstring Closing(const wchar_t* text) { return Go(true, text); }
	static std::wstring Opening(const wchar_t* text) { return Go(false, text); }

	TEST_CLASS(BracketsTests)
	{
	public:
		TEST_METHOD(AfterAnOpeningBracketCtrlRightBracketGoesToItsMatch)
		{
			Assert::AreEqual(L"f(a(b)c|)", Closing(L"f(|a(b)c)").c_str());
			Assert::AreEqual(L"[a{b}|]", Closing(L"[|a{b}]").c_str());
			Assert::AreEqual(L"{\r  x;\r|}", Closing(L"{|\r  x;\r}").c_str(), L"across lines");
		}

		TEST_METHOD(BeforeAClosingBracketCtrlLeftBracketGoesToItsMatch)
		{
			Assert::AreEqual(L"f(|a(b)c)", Opening(L"f(a(b)c|)").c_str());
			Assert::AreEqual(L"[|a{b}]", Opening(L"[a{b}|]").c_str());
		}

		TEST_METHOD(TheTwoKeysGoBackAndForthBetweenAPair)
		{
			std::wstring there = Closing(L"x(|a(b)c)y");
			Assert::AreEqual(L"x(a(b)c|)y", there.c_str());
			Assert::AreEqual(L"x(|a(b)c)y", Opening(there.c_str()).c_str());
		}

		TEST_METHOD(ElsewhereCtrlRightBracketGoesToTheEndOfTheBlock)
		{
			Assert::AreEqual(L"f(a(b)c|)", Closing(L"f(a|(b)c)").c_str(), L"skipping a pair");
			Assert::AreEqual(L"f(a(b)c|)", Closing(L"f(a(b)|c)").c_str(), L"after a closing bracket");
			Assert::AreEqual(L"{ x [1] y |}", Closing(L"{ x| [1] y }").c_str());
		}

		TEST_METHOD(ElsewhereCtrlLeftBracketGoesToTheStartOfTheBlock)
		{
			Assert::AreEqual(L"f(|a (b))", Opening(L"f(a |(b))").c_str(), L"before an opening bracket");
			Assert::AreEqual(L"f(|a(b)c)", Opening(L"f(a(b)|c)").c_str(), L"skipping a pair");
		}

		TEST_METHOD(RepeatingMovesOutward)
		{
			Assert::AreEqual(L"{f(a(b)c)|}", Closing(L"{f(a(b)c|)}").c_str());
			Assert::AreEqual(L"{|f(a)}", Opening(L"{f(|a)}").c_str());
			Assert::AreEqual(L"[()|]", Closing(L"[(|)]").c_str(), L"an empty pair");
			Assert::AreEqual(L"[|()]", Opening(L"[(|)]").c_str());
		}

		TEST_METHOD(WithNoBracketTheCaretStays)
		{
			Assert::AreEqual(L"", Closing(L"abc|").c_str());
			Assert::AreEqual(L"", Closing(L"a|bc").c_str());
			Assert::AreEqual(L"", Opening(L"|abc").c_str());
			Assert::AreEqual(L"", Closing(L"(|abc").c_str(), L"no match");
			Assert::AreEqual(L"", Opening(L"abc|)").c_str(), L"no match");
			Assert::AreEqual(L"", Closing(L"|").c_str());
			Assert::AreEqual(L"", Opening(L"|").c_str());
		}

		TEST_METHOD(OnlyTheSameKindMatches)
		{
			Assert::AreEqual(L"(a]b|)", Closing(L"(|a]b)").c_str());
			Assert::AreEqual(L"<|a>", Opening(L"<a|>").c_str());
			Assert::AreEqual(L"<a<b>c|>", Closing(L"<|a<b>c>").c_str());
		}

		TEST_METHOD(ArrowsAndComparisonsAreNotBrackets)
		{
			Assert::AreEqual(L"{ a->b; |}", Closing(L"{ a->b|; }").c_str(), L"->");
			Assert::AreEqual(L"{ a => b |}", Closing(L"{ a| => b }").c_str(), L"=>");
			Assert::AreEqual(L"{| x <= y }", Opening(L"{ x <= |y }").c_str(), L"<=");
			Assert::AreEqual(L"{| x >= y }", Opening(L"{ x >= |y }").c_str(), L">=");
			Assert::AreEqual(L"(a < b|)", Closing(L"(a |< b)").c_str(), L"a < without its > is skipped");
		}
	};
}
