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

/**
 * @file CppUnitTest.h
 * @brief A stand-in for the subset of Microsoft's C++ Unit Test Framework the tests use.
 *
 * NOT used by Visual Studio, which has the real header. unix/mingw-test.sh builds the tests
 * with MinGW-w64 into a console program (this header plus runner.cpp) to run them under Wine,
 * where Visual Studio's test runner is not available. Keep to the framework's own API in the
 * tests; add to this header only what the real framework also has.
 */

#pragma once

#include <cstdio>
#include <cwchar>
#include <sstream>
#include <string>
#include <vector>

namespace shim
{
	struct AssertFailure
	{
		std::wstring message;
	};

	struct TestCase
	{
		const wchar_t* className;
		const wchar_t* methodName;
		void (*run)();
	};

	inline std::vector<TestCase>& Registry()
	{
		static std::vector<TestCase> tests;
		return tests;
	}

	inline std::vector<void (*)()>& ModuleInitializers()
	{
		static std::vector<void (*)()> inits;
		return inits;
	}

	inline std::vector<void (*)()>& ModuleCleanups()
	{
		static std::vector<void (*)()> cleanups;
		return cleanups;
	}

	struct ModuleHook
	{
		ModuleHook(void (*fn)(), bool init)
		{
			(init ? ModuleInitializers() : ModuleCleanups()).push_back(fn);
		}
	};

	struct Registration
	{
		Registration(const wchar_t* className, const wchar_t* methodName, void (*run)())
		{
			Registry().push_back({ className, methodName, run });
		}
	};

	/** A new instance of the class for each test, as the real framework does. */
	template <typename T>
	void RunTest(void (T::*method)())
	{
		T test;
		test.ShimInitialize();
		try {
			(test.*method)();
		} catch (...) {
			test.ShimCleanup();
			throw;
		}
		test.ShimCleanup();
	}

	template <typename T, typename Name>
	class TestBase
	{
	public:
		typedef T ShimThisClass;
		static const wchar_t* ShimClassName() { return Name::Get(); }
		virtual ~TestBase() {}
		virtual void ShimInitialize() {}
		virtual void ShimCleanup() {}
	};
}

namespace Microsoft { namespace VisualStudio { namespace CppUnitTestFramework {

	template <typename T>
	std::wstring ToString(const T& value)
	{
		std::wostringstream s;
		s << value;
		return s.str();
	}
	inline std::wstring ToString(const bool& value) { return value ? L"true" : L"false"; }
	inline std::wstring ToString(const unsigned char& value) { return std::to_wstring((unsigned)value); }
	inline std::wstring ToString(const signed char& value) { return std::to_wstring((int)value); }

	class Assert
	{
	public:
		template <typename T>
		static void AreEqual(const T& expected, const T& actual, const wchar_t* message = nullptr)
		{
			if (!(expected == actual))
				Fail(L"Assert failed. Expected:<" + ToString(expected) + L"> Actual:<" + ToString(actual) + L">", message);
		}

		static void AreEqual(const wchar_t* expected, const wchar_t* actual, bool ignoreCase = false, const wchar_t* message = nullptr)
		{
			bool same = expected && actual ? (ignoreCase ? _wcsicmp(expected, actual) == 0 : std::wcscmp(expected, actual) == 0) : expected == actual;
			if (!same)
				Fail(std::wstring(L"Assert failed. Expected:<") + (expected ? expected : L"(null)") + L"> Actual:<" + (actual ? actual : L"(null)") + L">", message);
		}

		template <typename T>
		static void AreNotEqual(const T& notExpected, const T& actual, const wchar_t* message = nullptr)
		{
			if (notExpected == actual)
				Fail(L"Assert failed. Not expected:<" + ToString(notExpected) + L"> Actual:<" + ToString(actual) + L">", message);
		}

		static void IsTrue(bool condition, const wchar_t* message = nullptr)
		{
			if (!condition) Fail(L"Assert failed", message);
		}

		static void IsFalse(bool condition, const wchar_t* message = nullptr)
		{
			if (condition) Fail(L"Assert failed", message);
		}

		template <typename T>
		static void IsNull(const T* actual, const wchar_t* message = nullptr)
		{
			if (actual) Fail(L"Assert failed. Expected null", message);
		}

		template <typename T>
		static void IsNotNull(const T* actual, const wchar_t* message = nullptr)
		{
			if (!actual) Fail(L"Assert failed. Expected not null", message);
		}

		static void Fail(const wchar_t* message = nullptr)
		{
			Fail(L"Assert failed", message);
		}

	private:
		static void Fail(const std::wstring& what, const wchar_t* message)
		{
			throw shim::AssertFailure{ message ? what + L" " + message : what };
		}
	};

	class Logger
	{
	public:
		static void WriteMessage(const wchar_t* message) { std::fwprintf(stdout, L"    %ls\n", message); }
		static void WriteMessage(const char* message) { std::fprintf(stdout, "    %s\n", message); }
	};
}}}

#define TEST_CLASS(className) \
	struct className##_ShimName { static const wchar_t* Get() { return L"" #className; } }; \
	class className : public ::shim::TestBase<className, className##_ShimName>

#define TEST_METHOD(methodName) \
	static void methodName##_ShimRun() { ::shim::RunTest<ShimThisClass>(&ShimThisClass::methodName); } \
	inline static const ::shim::Registration methodName##_ShimRegistration{ ShimClassName(), L"" #methodName, &methodName##_ShimRun }; \
	void methodName()

#define TEST_METHOD_INITIALIZE(methodName) \
	void ShimInitialize() override { methodName(); } \
	void methodName()

#define TEST_METHOD_CLEANUP(methodName) \
	void ShimCleanup() override { methodName(); } \
	void methodName()

#define TEST_MODULE_INITIALIZE(methodName) \
	static void methodName(); \
	static ::shim::ModuleHook methodName##_ShimHook(&methodName, true); \
	static void methodName()

#define TEST_MODULE_CLEANUP(methodName) \
	static void methodName(); \
	static ::shim::ModuleHook methodName##_ShimHook(&methodName, false); \
	static void methodName()
