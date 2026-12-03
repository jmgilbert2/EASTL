/////////////////////////////////////////////////////////////////////////////
// Copyright (c) Electronic Arts Inc. All rights reserved.
/////////////////////////////////////////////////////////////////////////////

#include "EASTLTest.h"
#include <EASTL/type_traits.h>
#include <EASTL/sort.h>
#include <EASTL/vector.h>
#include <EASTL/string.h>
#include <EASTL/optional.h>
#include <EASTL/unique_ptr.h>

/////////////////////////////////////////////////////////////////////////////
// Exception specifications: optional follows the standard (the conditional ones as MSVC's STL strengthens them).
//
namespace NoexceptOptionalTest
{
	// Everything is noexcept when Nothrow and may throw otherwise. Only declared: used in unevaluated operands.
	template <bool Nothrow>
	struct Elem
	{
		Elem() noexcept(Nothrow);
		Elem(const Elem&) noexcept(Nothrow);
		Elem(Elem&&) noexcept(Nothrow);
		Elem& operator=(const Elem&) noexcept(Nothrow);
		Elem& operator=(Elem&&) noexcept(Nothrow);
		explicit Elem(int) noexcept(Nothrow);
		Elem(std::initializer_list<int>, int) noexcept(Nothrow);
		friend bool operator==(const Elem&, const Elem&) noexcept(Nothrow);
		friend bool operator<(const Elem&, const Elem&) noexcept(Nothrow);
	#if defined(EA_COMPILER_HAS_THREE_WAY_COMPARISON)
		friend std::strong_ordering operator<=>(const Elem&, const Elem&) noexcept(Nothrow);
	#endif
	};

	struct Src {};

	// Constructible and assignable from Src; copying and moving it never throws.
	template <bool Nothrow>
	struct Dst
	{
		Dst(const Dst&) noexcept;
		Dst(Dst&&) noexcept;
		Dst& operator=(const Dst&) noexcept;
		Dst& operator=(Dst&&) noexcept;
		Dst(const Src&) noexcept(Nothrow);
		Dst(Src&&) noexcept(Nothrow);
		Dst& operator=(const Src&) noexcept(Nothrow);
		Dst& operator=(Src&&) noexcept(Nothrow);
	};

	#define EASTL_TEST_NOEXCEPT(...)     static_assert(noexcept(__VA_ARGS__),  #__VA_ARGS__ " is noexcept")
	#define EASTL_TEST_NOT_NOEXCEPT(...) static_assert(!noexcept(__VA_ARGS__), #__VA_ARGS__ " may throw")

	using eastl::declval;
	using N  = Elem<true>;
	using T  = Elem<false>;
	using ON = eastl::optional<N>;
	using OT = eastl::optional<T>;
	using ID = std::initializer_list<int>;

	// copy constructor and copy assignment
	EASTL_TEST_NOEXCEPT    (ON(declval<const ON&>()));
	EASTL_TEST_NOT_NOEXCEPT(OT(declval<const OT&>()));
	EASTL_TEST_NOEXCEPT    (declval<ON&>() = declval<const ON&>());
	EASTL_TEST_NOT_NOEXCEPT(declval<OT&>() = declval<const OT&>());

	// constructors from a value
	EASTL_TEST_NOEXCEPT    (ON(declval<N>()));
	EASTL_TEST_NOT_NOEXCEPT(OT(declval<T>()));
	EASTL_TEST_NOEXCEPT    (ON(declval<const N&>()));
	EASTL_TEST_NOT_NOEXCEPT(OT(declval<const T&>()));
	EASTL_TEST_NOEXCEPT    (ON(eastl::in_place, 1));
	EASTL_TEST_NOT_NOEXCEPT(OT(eastl::in_place, 1));
	EASTL_TEST_NOEXCEPT    (ON(eastl::in_place, declval<ID>(), 1));
	EASTL_TEST_NOT_NOEXCEPT(OT(eastl::in_place, declval<ID>(), 1));

	// converting constructors and assignments
	EASTL_TEST_NOEXCEPT    (eastl::optional<Dst<true>>(declval<const eastl::optional<Src>&>()));
	EASTL_TEST_NOT_NOEXCEPT(eastl::optional<Dst<false>>(declval<const eastl::optional<Src>&>()));
	EASTL_TEST_NOEXCEPT    (eastl::optional<Dst<true>>(declval<eastl::optional<Src>>()));
	EASTL_TEST_NOT_NOEXCEPT(eastl::optional<Dst<false>>(declval<eastl::optional<Src>>()));
	EASTL_TEST_NOEXCEPT    (eastl::optional<Dst<true>>(declval<Src>()));
	EASTL_TEST_NOT_NOEXCEPT(eastl::optional<Dst<false>>(declval<Src>()));
	EASTL_TEST_NOEXCEPT    (declval<eastl::optional<Dst<true>>&>() = declval<const eastl::optional<Src>&>());
	EASTL_TEST_NOT_NOEXCEPT(declval<eastl::optional<Dst<false>>&>() = declval<const eastl::optional<Src>&>());
	EASTL_TEST_NOEXCEPT    (declval<eastl::optional<Dst<true>>&>() = declval<eastl::optional<Src>>());
	EASTL_TEST_NOT_NOEXCEPT(declval<eastl::optional<Dst<false>>&>() = declval<eastl::optional<Src>>());

	// assignment from a value
	EASTL_TEST_NOEXCEPT    (declval<ON&>() = declval<N>());
	EASTL_TEST_NOT_NOEXCEPT(declval<OT&>() = declval<T>());
	EASTL_TEST_NOEXCEPT    (declval<ON&>() = declval<const N&>());
	EASTL_TEST_NOT_NOEXCEPT(declval<OT&>() = declval<const T&>());
	EASTL_TEST_NOEXCEPT    (declval<eastl::optional<Dst<true>>&>() = declval<Src>());
	EASTL_TEST_NOT_NOEXCEPT(declval<eastl::optional<Dst<false>>&>() = declval<Src>());

	// emplace
	EASTL_TEST_NOEXCEPT    (declval<ON&>().emplace(1));
	EASTL_TEST_NOT_NOEXCEPT(declval<OT&>().emplace(1));
	EASTL_TEST_NOEXCEPT    (declval<ON&>().emplace(declval<ID>(), 1));
	EASTL_TEST_NOT_NOEXCEPT(declval<OT&>().emplace(declval<ID>(), 1));

	// comparisons of two optionals
	EASTL_TEST_NOEXCEPT    (declval<const ON&>() == declval<const ON&>());
	EASTL_TEST_NOT_NOEXCEPT(declval<const OT&>() == declval<const OT&>());
	EASTL_TEST_NOEXCEPT    (declval<const ON&>() != declval<const ON&>());
	EASTL_TEST_NOT_NOEXCEPT(declval<const OT&>() != declval<const OT&>());
	EASTL_TEST_NOEXCEPT    (declval<const ON&>() < declval<const ON&>());
	EASTL_TEST_NOT_NOEXCEPT(declval<const OT&>() < declval<const OT&>());
	EASTL_TEST_NOEXCEPT    (declval<const ON&>() <= declval<const ON&>());
	EASTL_TEST_NOT_NOEXCEPT(declval<const OT&>() <= declval<const OT&>());
	EASTL_TEST_NOEXCEPT    (declval<const ON&>() > declval<const ON&>());
	EASTL_TEST_NOT_NOEXCEPT(declval<const OT&>() > declval<const OT&>());
	EASTL_TEST_NOEXCEPT    (declval<const ON&>() >= declval<const ON&>());
	EASTL_TEST_NOT_NOEXCEPT(declval<const OT&>() >= declval<const OT&>());

	// comparisons of an optional with a value
	EASTL_TEST_NOEXCEPT    (declval<const ON&>() == declval<const N&>());
	EASTL_TEST_NOT_NOEXCEPT(declval<const OT&>() == declval<const T&>());
	EASTL_TEST_NOEXCEPT    (declval<const N&>() == declval<const ON&>());
	EASTL_TEST_NOT_NOEXCEPT(declval<const T&>() == declval<const OT&>());
	EASTL_TEST_NOEXCEPT    (declval<const ON&>() != declval<const N&>());
	EASTL_TEST_NOT_NOEXCEPT(declval<const OT&>() != declval<const T&>());
	EASTL_TEST_NOEXCEPT    (declval<const N&>() != declval<const ON&>());
	EASTL_TEST_NOT_NOEXCEPT(declval<const T&>() != declval<const OT&>());
	EASTL_TEST_NOEXCEPT    (declval<const ON&>() < declval<const N&>());
	EASTL_TEST_NOT_NOEXCEPT(declval<const OT&>() < declval<const T&>());
	EASTL_TEST_NOEXCEPT    (declval<const N&>() < declval<const ON&>());
	EASTL_TEST_NOT_NOEXCEPT(declval<const T&>() < declval<const OT&>());
	EASTL_TEST_NOEXCEPT    (declval<const ON&>() <= declval<const N&>());
	EASTL_TEST_NOT_NOEXCEPT(declval<const OT&>() <= declval<const T&>());
	EASTL_TEST_NOEXCEPT    (declval<const N&>() <= declval<const ON&>());
	EASTL_TEST_NOT_NOEXCEPT(declval<const T&>() <= declval<const OT&>());
	EASTL_TEST_NOEXCEPT    (declval<const ON&>() > declval<const N&>());
	EASTL_TEST_NOT_NOEXCEPT(declval<const OT&>() > declval<const T&>());
	EASTL_TEST_NOEXCEPT    (declval<const N&>() > declval<const ON&>());
	EASTL_TEST_NOT_NOEXCEPT(declval<const T&>() > declval<const OT&>());
	EASTL_TEST_NOEXCEPT    (declval<const ON&>() >= declval<const N&>());
	EASTL_TEST_NOT_NOEXCEPT(declval<const OT&>() >= declval<const T&>());
	EASTL_TEST_NOEXCEPT    (declval<const N&>() >= declval<const ON&>());
	EASTL_TEST_NOT_NOEXCEPT(declval<const T&>() >= declval<const OT&>());

#if defined(EA_COMPILER_HAS_THREE_WAY_COMPARISON)
	EASTL_TEST_NOEXCEPT    (declval<const ON&>() <=> declval<const ON&>());
	EASTL_TEST_NOT_NOEXCEPT(declval<const OT&>() <=> declval<const OT&>());
	EASTL_TEST_NOEXCEPT    (declval<const ON&>() <=> declval<const N&>());
	EASTL_TEST_NOT_NOEXCEPT(declval<const OT&>() <=> declval<const T&>());
#endif

	// make_optional
	EASTL_TEST_NOEXCEPT    (eastl::make_optional(declval<N>()));
	EASTL_TEST_NOT_NOEXCEPT(eastl::make_optional(declval<T>()));
	EASTL_TEST_NOEXCEPT    (eastl::make_optional<N>(1));
	EASTL_TEST_NOT_NOEXCEPT(eastl::make_optional<T>(1));
	EASTL_TEST_NOEXCEPT    (eastl::make_optional<N>(declval<ID>(), 1));
	EASTL_TEST_NOT_NOEXCEPT(eastl::make_optional<T>(declval<ID>(), 1));

	// != with a value negates the result of optional's ==, a bool, not the result of the values' ==: BoolProxy's
	// operator! is deleted.
	struct BoolProxy
	{
		bool mValue;
		operator bool() const noexcept { return mValue; }
		bool operator!() const = delete;
	};

	struct ProxyEqual
	{
		int mValue;
		friend BoolProxy operator==(const ProxyEqual& a, const ProxyEqual& b) noexcept { return BoolProxy{a.mValue == b.mValue}; }
	};

	EASTL_TEST_NOEXCEPT    (declval<const eastl::optional<ProxyEqual>&>() != declval<const ProxyEqual&>());
	EASTL_TEST_NOEXCEPT    (declval<const ProxyEqual&>() != declval<const eastl::optional<ProxyEqual>&>());

	// An optional of a move-only type whose move constructor may throw is move constructible, and its move may throw.
	struct MoveOnlyMayThrow
	{
		MoveOnlyMayThrow(MoveOnlyMayThrow&&);
		MoveOnlyMayThrow& operator=(MoveOnlyMayThrow&&);
	};
	static_assert( eastl::is_move_constructible<eastl::optional<MoveOnlyMayThrow>>::value, "optional of a move-only type whose move may throw is move constructible");
	static_assert(!eastl::is_nothrow_move_constructible<eastl::optional<MoveOnlyMayThrow>>::value, "optional's move constructor may throw if the value's may");

	// The comparisons convert the result of the values' comparison to bool implicitly, and their conditions test that
	// conversion. The results of SN's and ST's comparisons convert to bool implicitly through int, giving true, and
	// explicitly through operator bool, giving false; only one of the two can throw (TestOptional checks that != with a
	// value is the negation of ==).
	struct ImplicitNothrowBool
	{
		operator int() const noexcept { return 1; }
		explicit operator bool() const { return false; }
	};

	struct ExplicitNothrowBool
	{
		operator int() const { return 1; }
		explicit operator bool() const noexcept { return false; }
	};

	template <class Result>
	struct SplitCompared
	{
		friend Result operator==(const SplitCompared&, const SplitCompared&) noexcept { return {}; }
		friend Result operator<(const SplitCompared&, const SplitCompared&) noexcept { return {}; }
	};

	using SN  = SplitCompared<ImplicitNothrowBool>;
	using ST  = SplitCompared<ExplicitNothrowBool>;
	using OSN = eastl::optional<SN>;
	using OST = eastl::optional<ST>;
	EASTL_TEST_NOEXCEPT    (declval<const OSN&>() == declval<const OSN&>());
	EASTL_TEST_NOT_NOEXCEPT(declval<const OST&>() == declval<const OST&>());
	EASTL_TEST_NOEXCEPT    (declval<const OSN&>() < declval<const OSN&>());
	EASTL_TEST_NOT_NOEXCEPT(declval<const OST&>() < declval<const OST&>());
	EASTL_TEST_NOEXCEPT    (declval<const OSN&>() == declval<const SN&>());
	EASTL_TEST_NOT_NOEXCEPT(declval<const OST&>() == declval<const ST&>());
	EASTL_TEST_NOEXCEPT    (declval<const SN&>() == declval<const OSN&>());
	EASTL_TEST_NOT_NOEXCEPT(declval<const ST&>() == declval<const OST&>());
	EASTL_TEST_NOEXCEPT    (declval<const OSN&>() != declval<const SN&>());
	EASTL_TEST_NOT_NOEXCEPT(declval<const OST&>() != declval<const ST&>());
	EASTL_TEST_NOEXCEPT    (declval<const OSN&>() < declval<const SN&>());
	EASTL_TEST_NOT_NOEXCEPT(declval<const OST&>() < declval<const ST&>());
	EASTL_TEST_NOEXCEPT    (declval<const SN&>() < declval<const OSN&>());
	EASTL_TEST_NOT_NOEXCEPT(declval<const ST&>() < declval<const OST&>());
	EASTL_TEST_NOEXCEPT    (declval<const OSN&>() > declval<const SN&>());
	EASTL_TEST_NOT_NOEXCEPT(declval<const OST&>() > declval<const ST&>());

	// A comparison result that converts both to and from bool: in a conditional expression with a bool operand, the two
	// conversions are ambiguous, so the comparisons return it from a return statement (TestOptional).
	struct TwoWayBool
	{
		TwoWayBool(bool b) noexcept : mValue(b) {}
		operator bool() const noexcept { return mValue; }
		bool mValue;
	};

	struct TwoWayCompared
	{
		int mValue;
		friend TwoWayBool operator==(const TwoWayCompared& a, const TwoWayCompared& b) noexcept { return a.mValue == b.mValue; }
		friend TwoWayBool operator<(const TwoWayCompared& a, const TwoWayCompared& b) noexcept { return a.mValue < b.mValue; }
	};

	#undef EASTL_TEST_NOEXCEPT
	#undef EASTL_TEST_NOT_NOEXCEPT
}

/////////////////////////////////////////////////////////////////////////////
struct IntStruct
{
	IntStruct(int in) : data(in) {}
	int data;
};

#if defined(EA_COMPILER_HAS_THREE_WAY_COMPARISON)
auto operator<=>(const IntStruct& lhs, const IntStruct& rhs) { return lhs.data <=> rhs.data; }
#else
bool operator<(const IntStruct& lhs, const IntStruct& rhs)
	{ return lhs.data < rhs.data; }
#endif
bool operator==(const IntStruct& lhs, const IntStruct& rhs)
	{ return lhs.data == rhs.data; }



/////////////////////////////////////////////////////////////////////////////
struct destructor_test
{
	~destructor_test() { destructor_ran = true; }
	static bool destructor_ran;
	static void reset() { destructor_ran = false; }
};
bool destructor_test::destructor_ran = false;

/////////////////////////////////////////////////////////////////////////////
struct copy_test
{
	copy_test() = default;

	copy_test(const copy_test& ct)
	{
		was_copied = true;
		value = ct.value;
	}

	copy_test& operator=(const copy_test& ct)
	{
		was_copied = true;
		value = ct.value;

		return *this;
	}

	// issue a compiler error if container tries to move
	copy_test(copy_test const&&) = delete;
	copy_test& operator=(const copy_test&&) = delete;

	static bool was_copied;

	int value;
};

bool copy_test::was_copied = false;

/////////////////////////////////////////////////////////////////////////////
struct move_test
{
	move_test() = default;

	move_test(move_test&& mt)
	{
		was_moved = true;
		value = mt.value;
	}

	move_test& operator=(move_test&& mt)
	{
		was_moved = true;
		value = mt.value;

		return *this;
	}

	// issue a compiler error if container tries to copy
	move_test(move_test const&) = delete;
	move_test& operator=(const move_test&) = delete;

	static bool was_moved;

	int value;
};

bool move_test::was_moved = false;

/////////////////////////////////////////////////////////////////////////////
template <typename T>
class forwarding_test
{
	eastl::optional<T> m_optional;

public:
	forwarding_test() : m_optional() {}
	forwarding_test(T&& t) : m_optional(t) {}
	~forwarding_test() { m_optional.reset(); }

	template <typename U>
	T GetValueOrDefault(U&& def) const
	{
		return m_optional.value_or(eastl::forward<U>(def));
	}
};

/////////////////////////////////////////////////////////////////////////////
struct assignment_test
{
	assignment_test()                                  { ++num_objects_inited; }
	assignment_test(assignment_test&&)                 { ++num_objects_inited; }
	assignment_test(const assignment_test&)            { ++num_objects_inited; }
	assignment_test& operator=(assignment_test&&)      { return *this; }
	assignment_test& operator=(const assignment_test&) { return *this; }
	~assignment_test()                                 { --num_objects_inited; }

	static int num_objects_inited;
};

int assignment_test::num_objects_inited = 0;

static int TestOptional_MonadicOperations()
{
	using namespace eastl;

	int nErrorCount(0);
#if defined(EASTL_OPTIONAL_ENABLED) && EASTL_OPTIONAL_ENABLED
	// and_then l-value ref
	{
		{
			optional<int> o{42};
			auto result = o.and_then(
				[](int& x)
				{
					const int old_x = eastl::exchange(x, 1337);
					return make_optional(to_string(old_x));
				});
			VERIFY(result.has_value());
			VERIFY(*result == string_view("42"));
			VERIFY(o.has_value());
			VERIFY(*o == 1337);
		}

		{
			// Ensuring that the callable is not called when optional is empty.
			bool called = false;
			optional<int> o;
			auto result = o.and_then(
				[&called](int& x)
				{
					called = true;
					return make_optional(to_string(x));
				});
			VERIFY(!result.has_value());
			VERIFY(!o.has_value());
			VERIFY(!called);
		}

		{
			optional<int> o{42};
			auto result = o.and_then(
				[](int& x) -> optional<string>
				{
					x = 1337;
					return nullopt;
				});
			VERIFY(!result.has_value());
			VERIFY(o.has_value());
			VERIFY(*o == 1337);
		}
	}

	// and_then const l-value ref
	{
		{
			const optional<int> o{42};
			auto result = o.and_then([](const int& x) { return make_optional(to_string(x)); });
			VERIFY(result.has_value());
			VERIFY(*result == string_view("42"));
			VERIFY(o.has_value());
			VERIFY(*o == 42);
		}

		{
			// Ensuring that the callable is not called when optional is empty.
			bool called = false;
			const optional<int> o;
			auto result = o.and_then(
				[&called](const int& x)
				{
					called = true;
					return make_optional(to_string(x));
				});
			VERIFY(!result.has_value());
			VERIFY(!o.has_value());
			VERIFY(!called);
		}

		{
			const optional<int> o{42};
			auto result = o.and_then([](const int&) -> optional<string> { return nullopt; });
			VERIFY(!result.has_value());
			VERIFY(o.has_value());
			VERIFY(*o == 42);
		}
	}

	// and_then r-value ref
	{
		{
			optional<unique_ptr<int>> o = eastl::make_unique<int>(42);
			auto result = eastl::move(o).and_then([](auto ptr) { return make_optional(to_string(*ptr)); });
			VERIFY(result.has_value());
			VERIFY(*result == string_view("42"));
			VERIFY(o.has_value());
			VERIFY(o.value() == nullptr); // o should be moved-from.
		}

		{
			// Ensuring that the callable is not called when optional is empty.
			bool called = false;
			optional<unique_ptr<int>> o;
			auto result = eastl::move(o).and_then(
				[&called](auto ptr)
				{
					called = true;
					return make_optional(to_string(*ptr));
				});
			VERIFY(!result.has_value());
			VERIFY(!o.has_value());
			VERIFY(!called);
		}

		{
			optional<unique_ptr<int>> o = eastl::make_unique<int>(42);
			auto result = eastl::move(o).and_then([](auto /*ptr*/) -> optional<string> { return nullopt; });
			VERIFY(!result.has_value());
			VERIFY(o.has_value());
			VERIFY(o.value() == nullptr); // o should be moved-from.
		}
	}

	// and_then const r-value ref
	{
		{
			const optional<unique_ptr<int>> o = eastl::make_unique<int>(42);
			auto result =
				eastl::move(o).and_then([](const unique_ptr<int>&& ptr) { return make_optional(to_string(*ptr)); });
			VERIFY(result.has_value());
			VERIFY(*result == string_view("42"));
			VERIFY(o.has_value());
			VERIFY(o.value() != nullptr);
		}

		{
			// Ensuring that the callable is not called when optional is empty.
			bool called = false;
			const optional<unique_ptr<int>> o;
			auto result = eastl::move(o).and_then(
				[&called](const unique_ptr<int>&& ptr)
				{
					called = true;
					return make_optional(to_string(*ptr));
				});
			VERIFY(!result.has_value());
			VERIFY(!o.has_value());
			VERIFY(!called);
		}

		{
			const optional<unique_ptr<int>> o = eastl::make_unique<int>(42);
			auto result =
				eastl::move(o).and_then([](const unique_ptr<int>&&) -> optional<string> { return nullopt; });
			VERIFY(!result.has_value());
			VERIFY(o.has_value());
			VERIFY(o.value() != nullptr);
		}
	}

	// transform l-value ref
	{
		{
			optional<int> o{42};
			auto result = o.transform(
				[](int& x)
				{
					const int old_x = eastl::exchange(x, 1337);
					return to_string(old_x);
				});
			VERIFY(result.has_value());
			VERIFY(*result == string_view("42"));
			VERIFY(o.has_value());
			VERIFY(*o == 1337);
		}

		{
			// Ensuring that the callable is not called when optional is empty.
			bool called = false;
			optional<int> o;
			auto result = o.transform(
				[&called](int& x)
				{
					called = true;
					return to_string(x);
				});
			VERIFY(!result.has_value());
			VERIFY(!o.has_value());
			VERIFY(!called);
		}

		{
			// Check that the return type of the callable gets remove_cvref_t.
			eastl::string externalString = "Jean Guegant was here";

			optional<int> o{42};
			auto result = o.transform([&externalString](int&) -> const eastl::string& { return externalString; });

			static_assert(eastl::is_same_v<decltype(result), optional<eastl::string>>,
						  "Wrong return type for transform.");
			VERIFY(result.has_value());
			VERIFY(*result == externalString);
		}
	}

	// transform const l-value ref
	{
		{
			const optional<int> o{42};
			auto result = o.transform([](const int& x) { return to_string(x); });
			VERIFY(result.has_value());
			VERIFY(*result == string_view("42"));
			VERIFY(o.has_value());
		}

		{
			// Ensuring that the callable is not called when optional is empty.
			bool called = false;
			const optional<int> o;
			auto result = o.transform(
				[&called](const int& x)
				{
					called = true;
					return to_string(x);
				});
			VERIFY(!result.has_value());
			VERIFY(!o.has_value());
			VERIFY(!called);
		}

		{
			// Check that the return type of the callable gets remove_cvref_t.
			eastl::string externalString = "Jean Guegant was here";

			const optional<int> o{42};
			auto result =
				o.transform([&externalString](const int&) -> const eastl::string& { return externalString; });

			static_assert(eastl::is_same_v<decltype(result), optional<eastl::string>>,
						  "Wrong return type for transform.");
			VERIFY(result.has_value());
			VERIFY(*result == externalString);
		}
	}

	// transform r-value ref
	{
		{
			optional<unique_ptr<int>> o = eastl::make_unique<int>(42);
			auto result = eastl::move(o).transform([](auto ptr) { return to_string(*ptr); });
			VERIFY(result.has_value());
			VERIFY(*result == string_view("42"));
			VERIFY(o.has_value());
			VERIFY(*o == nullptr); // o should be moved-from.
		}

		{
			// Ensuring that the callable is not called when optional is empty.
			bool called = false;
			optional<unique_ptr<int>> o;
			auto result = eastl::move(o).transform(
				[&called](auto ptr)
				{
					called = true;
					return to_string(*ptr);
				});
			VERIFY(!result.has_value());
			VERIFY(!o.has_value());
			VERIFY(!called);
		}

		{
			// Check that the return type of the callable gets remove_cvref_t.
			eastl::string externalString = "Jean Guegant was here";

			optional<unique_ptr<int>> o = eastl::make_unique<int>(42);
			auto result = eastl::move(o).transform([&externalString](auto /*ptr*/) -> const eastl::string&
												   { return externalString; });

			static_assert(eastl::is_same_v<decltype(result), optional<eastl::string>>,
						  "Wrong return type for transform.");
			VERIFY(result.has_value());
			VERIFY(*result == externalString);
		}
	}

	// transform const r-value ref
	{
		{
			const optional<unique_ptr<int>> o = eastl::make_unique<int>(42);
			auto result = eastl::move(o).transform([](const unique_ptr<int>&& ptr) { return to_string(*ptr); });
			VERIFY(result.has_value());
			VERIFY(*result == string_view("42"));
			VERIFY(o.has_value());
			VERIFY(*o != nullptr);
		}

		{
			// Ensuring that the callable is not called when optional is empty.
			bool called = false;
			const optional<unique_ptr<int>> o;
			auto result = eastl::move(o).transform(
				[&called](const unique_ptr<int>&& ptr)
				{
					called = true;
					return to_string(*ptr);
				});
			VERIFY(!result.has_value());
			VERIFY(!o.has_value());
			VERIFY(!called);
		}

		{
			// Check that the return type of the callable gets remove_cvref_t.
			eastl::string externalString = "Jean Guegant was here";

			const optional<unique_ptr<int>> o = eastl::make_unique<int>(42);
			auto result = eastl::move(o).transform(
				[&externalString](const unique_ptr<int>&&) -> const eastl::string& { return externalString; });

			static_assert(eastl::is_same_v<decltype(result), optional<eastl::string>>,
						  "Wrong return type for transform.");
			VERIFY(result.has_value());
			VERIFY(*result == externalString);
		}
	}

	// or_else const l-value ref
	{
		{
			const optional<int> o{42};
			auto result = o.or_else([]() { return eastl::make_optional(1337); });

			VERIFY(result.has_value());
			VERIFY(result.value() == 42);
		}

		{
			const optional<int> o;
			auto result = o.or_else([]() { return eastl::make_optional(1337); });

			VERIFY(result.has_value());
			VERIFY(result.value() == 1337);
		}

		{
			// Ensure that we can return refs from the callable that get copied.
			eastl::optional<int> externalOptional{1337};

			const optional<int> o;
			auto result = o.or_else([&externalOptional]() -> const eastl::optional<int>& { return externalOptional; });

			VERIFY(result.has_value());
			VERIFY(result.value() == 1337);
		}
	}

	// or_else const l-value ref
	{
		{
			optional<unique_ptr<int>> o = eastl::make_unique<int>(42);
			auto result = eastl::move(o).or_else([]() { return eastl::make_optional(eastl::make_unique<int>(1337)); });

			VERIFY(o.has_value());
			VERIFY(o.value() == nullptr); // o should be moved-from.
			VERIFY(result.has_value());
			VERIFY(*result.value() == 42);
		}

		{
			optional<unique_ptr<int>> o;
			auto result = eastl::move(o).or_else([]() { return eastl::make_optional(eastl::make_unique<int>(1337)); });

			VERIFY(result.has_value());
			VERIFY(*result.value() == 1337);
		}
	}
#endif
	
	return nErrorCount;
}
		


#if defined(EASTL_OPTIONAL_ENABLED) && EASTL_OPTIONAL_ENABLED && EASTL_INLINE_VARIABLE_ENABLED
// TestUtility.cpp checks that it sees the same nullopt object as this translation unit.
const void* TestOptionalNulloptAddress() { return &eastl::nullopt; }
#endif


/////////////////////////////////////////////////////////////////////////////
// TestOptional
//
int TestOptional()
{
	using namespace eastl;
	int nErrorCount = 0;
	#if defined(EASTL_OPTIONAL_ENABLED) && EASTL_OPTIONAL_ENABLED
	{
		// != with a value negates the result of == converted to bool.
		using NoexceptOptionalTest::ProxyEqual;
		optional<ProxyEqual> o(ProxyEqual{1});
		VERIFY(o != ProxyEqual{2});
		VERIFY(!(o != ProxyEqual{1}));
		VERIFY(ProxyEqual{2} != o);
		VERIFY(optional<ProxyEqual>() != ProxyEqual{1});
	}
	{
		// != with a value is the negation of ==, also when the implicit and explicit conversions to bool of the values'
		// == disagree.
		using NoexceptOptionalTest::SN;
		optional<SN> o(SN{});
		VERIFY(o == SN{});
		VERIFY(!(o != SN{}));
		VERIFY(!(SN{} != o));
	}
	{
		// The comparisons work when the values' comparison returns a type that converts both to and from bool.
		using NoexceptOptionalTest::TwoWayCompared;
		const optional<TwoWayCompared> o1(TwoWayCompared{1}), o2(TwoWayCompared{2}), none;
		const TwoWayCompared v1{1}, v2{2};
		VERIFY(o1 == o1 && !(o1 == o2) && o1 != o2 && none == none && !(none == o1));
		VERIFY(o1 < o2 && !(o2 < o1) && none < o1 && !(o1 < none) && o1 <= o2 && o2 > o1 && o2 >= o1);
		VERIFY(o1 == v1 && v1 == o1 && o1 != v2 && v2 != o1 && !(none == v1) && none != v1);
		VERIFY(o1 < v2 && v1 < o2 && none < v1 && !(v1 < none) && o2 > v1 && v2 > o1 && v1 > none);
		VERIFY(o1 <= v1 && v1 <= o1 && o1 >= v1 && v1 >= o1);
	}
	{
		{
			VERIFY( (is_same<optional<int>::value_type, int>::value));
			VERIFY( (is_same<optional<short>::value_type, short>::value));
			VERIFY(!(is_same<optional<short>::value_type, long>::value));
			VERIFY( (is_same<optional<const short>::value_type, const short>::value));
			VERIFY( (is_same<optional<volatile short>::value_type, volatile short>::value));
			VERIFY( (is_same<optional<const volatile short>::value_type, const volatile short>::value));

			VERIFY(is_empty<nullopt_t>::value);

			// As the standard requires, nullopt_t has no default constructor (so that o = {} resets o instead of being
			// ambiguous) and isn't an aggregate. As in the std implementations, its only constructor is explicit.
			static_assert(!is_default_constructible<nullopt_t>::value, "nullopt_t must not be default constructible");
			static_assert(!is_convertible<nullopt_tag_t, nullopt_t>::value, "nullopt_t's constructor must be explicit");
			#if EASTL_TYPE_TRAIT_is_aggregate_CONFORMANCE
				static_assert(!is_aggregate<nullopt_t>::value, "nullopt_t must not be an aggregate");
			#endif

			#if EASTL_TYPE_TRAIT_is_trivially_destructible_CONFORMANCE
				VERIFY(is_trivially_destructible<int>::value);
				VERIFY(is_trivially_destructible<Internal::optional_storage<int>>::value);
				VERIFY(is_trivially_destructible<optional<int>>::value);
				VERIFY(is_trivially_destructible<optional<int>>::value == is_trivially_destructible<int>::value);
			#endif

			{
				struct NotTrivialDestructible { ~NotTrivialDestructible() {} };
				VERIFY(!is_trivially_destructible<NotTrivialDestructible>::value);
				VERIFY(!is_trivially_destructible<optional<NotTrivialDestructible>>::value);
				VERIFY(!is_trivially_destructible<Internal::optional_storage<NotTrivialDestructible>>::value);
				VERIFY(is_trivially_destructible<optional<NotTrivialDestructible>>::value == is_trivially_destructible<NotTrivialDestructible>::value);
			}

#if EA_IS_ENABLED(EA_DEPRECATIONS_FOR_2025_APRIL)
			// test special member functions are enabled/disabled based on the contained type.
			{
				// copy / move constructor & assignment are deleted for this type.
				static_assert(!is_copy_constructible_v<optional<NoCopyMove>>, "!copy constructible");
				static_assert(!is_copy_assignable_v<optional<NoCopyMove>>, "!copy assignable");
				static_assert(!is_move_constructible_v<optional<NoCopyMove>>, "!move constructible");
				static_assert(!is_move_assignable_v<optional<NoCopyMove>>, "!move assignable");

				// copy constructor is enabled and trivial if T is copy constructible.
				static_assert(is_copy_constructible_v<optional<TriviallyCopyableWithCopyCtor>>, "copy constructible");
				static_assert(is_trivially_copy_constructible_v<optional<TriviallyCopyableWithCopyCtor>>, "trivially copy constructible");
				static_assert(!is_copy_assignable_v<optional<TriviallyCopyableWithCopyCtor>>, "!copy assignable");
				static_assert(is_move_constructible_v<optional<TriviallyCopyableWithCopyCtor>>, "move constructible"); // invokes copy constructor. therefore true.
				static_assert(is_trivially_move_constructible_v<optional<TriviallyCopyableWithCopyCtor>>, "trivially move constructible"); // invokes copy constructor. therefore true.
				static_assert(!is_move_assignable_v<optional<TriviallyCopyableWithCopyCtor>>, "!move assignable");

				// copy assignment is not enabled unless T is both copy constructible and assignable.
				static_assert(!is_copy_constructible_v<optional<TriviallyCopyableWithCopyAssign>>, "!copy constructible");
				static_assert(!is_copy_assignable_v<optional<TriviallyCopyableWithCopyAssign>>, "!copy assignable");
				static_assert(!is_move_constructible_v<optional<TriviallyCopyableWithCopyAssign>>, "!move constructible");
				static_assert(!is_move_assignable_v<optional<TriviallyCopyableWithCopyAssign>>, "!move assignable");

				// move constructor is enabled and trivial if T is move constructible.
				static_assert(!is_copy_constructible_v<optional<TriviallyCopyableWithMoveCtor>>, "!copy constructible");
				static_assert(!is_copy_assignable_v<optional<TriviallyCopyableWithMoveCtor>>, "!copy assignable");
				static_assert(is_move_constructible_v<optional<TriviallyCopyableWithMoveCtor>>, "move constructible");
				static_assert(is_trivially_move_constructible_v<optional<TriviallyCopyableWithMoveCtor>>, "trivially move constructible");
				static_assert(!is_move_assignable_v<optional<TriviallyCopyableWithMoveCtor>>, "!move assignable");

				// move assignment is not enabled unless T is both move constructible and assignable.
				static_assert(!is_copy_constructible_v<optional<TriviallyCopyableWithMoveAssign>>, "!copy constructible");
				static_assert(!is_copy_assignable_v<optional<TriviallyCopyableWithMoveAssign>>, "!copy assignable");
				static_assert(!is_move_constructible_v<optional<TriviallyCopyableWithMoveAssign>>, "!move constructible");
				static_assert(!is_move_assignable_v<optional<TriviallyCopyableWithMoveAssign>>, "!move assignable");

				// copy / move constructor & assignment are all defined for this type, but non-trivial.
				static_assert(is_copy_constructible_v<optional<NonTriviallyCopyable>>, "copy constructible");
				static_assert(!is_trivially_copy_constructible_v<optional<NonTriviallyCopyable>>, "!trivially copy constructible");
				static_assert(is_copy_assignable_v<optional<NonTriviallyCopyable>>, "copy assignable");
				static_assert(!is_trivially_copy_assignable_v<optional<NonTriviallyCopyable>>, "!trivially copy assignable");
				static_assert(is_move_constructible_v<optional<NonTriviallyCopyable>>, "move constructible"); // invokes copy constructor. therefore true.
				static_assert(!is_trivially_move_constructible_v<optional<NonTriviallyCopyable>>, "!trivially move constructible");
				static_assert(is_move_assignable_v<optional<NonTriviallyCopyable>>, "move assignable"); // invokes copy assignment. therefore true.
				static_assert(!is_trivially_move_assignable_v<optional<NonTriviallyCopyable>>, "!trivially move assignable");

				// move constructor & assignment are all defined for this type, but non-trivial.
				static_assert(!is_copy_constructible_v<optional<MoveOnlyType>>, "copy constructible");
				static_assert(!is_copy_assignable_v<optional<MoveOnlyType>>, "copy assignable");
				static_assert(is_move_constructible_v<optional<MoveOnlyType>>, "move constructible");
				static_assert(!is_trivially_move_constructible_v<optional<MoveOnlyType>>, "!trivially move constructible");
				static_assert(is_move_assignable_v<optional<MoveOnlyType>>, "move assignable");
				static_assert(!is_trivially_move_assignable_v<optional<MoveOnlyType>>, "!trivially move assignable");
			}

			{
				static_assert(is_convertible_v<optional<uint32_t>, optional<int32_t>>, "convertible");
				static_assert(is_convertible_v<optional<char*>, optional<void*>>, "convertible");
				static_assert(!is_convertible_v<optional<void*>, optional<char*>>, "!convertible");
			}
#endif
		}

		{
			optional<int> o;  
			VERIFY(!o);
			VERIFY(o.value_or(0x8BADF00D) == (int)0x8BADF00D);
			o = 1024;
			VERIFY(static_cast<bool>(o));
			VERIFY(o.value_or(0x8BADF00D) == 1024);
			VERIFY(o.value() == 1024);
			
			// Test reset
			o.reset();
			VERIFY(!o);
			VERIFY(o.value_or(0x8BADF00D) == (int)0x8BADF00D);
		}

		{
			optional<int> o(nullopt);  
			VERIFY(!o);
			VERIFY(o.value_or(0x8BADF00D) == (int)0x8BADF00D);
		}

		{
			optional<int> o = {};  
			VERIFY(!o);
			VERIFY(o.value_or(0x8BADF00D) == (int)0x8BADF00D);
		}

		{
			optional<int> o(42);  
			VERIFY(bool(o));
			VERIFY(o.value_or(0x8BADF00D) == 42);
			o = nullopt;
			VERIFY(!o);
			VERIFY(o.value_or(0x8BADF00D) == (int)0x8BADF00D);
		}

		{
			// o = {} resets o.
			optional<int> o(42);
			o = {};
			VERIFY(!o);

			optional<string> s(string("42"));
			s = {};
			VERIFY(!s);
		}

		{
			optional<int> o(42);
			VERIFY(static_cast<bool>(o));
			VERIFY(o.value_or(0x8BADF00D) == 42);
			VERIFY(o.value() == 42);
		}

		{
			auto o = make_optional(42);
			VERIFY((is_same<decltype(o), optional<int>>::value));
			VERIFY(static_cast<bool>(o));
			VERIFY(o.value_or(0x8BADF00D) == 42);
			VERIFY(o.value() == 42);
		}

		{
			// value_or with this a r-value ref and engaged.
			optional<unique_ptr<int>> o = eastl::make_unique<int>(42);
			auto result = eastl::move(o).value_or(eastl::make_unique<int>(1337));
			VERIFY(result != nullptr);
			VERIFY(*result == 42);
			VERIFY(o.has_value());
			VERIFY(o.value() == nullptr); // o has been moved-from.
		}

		{
			// value_or with this a r-value ref and not engaged.
			optional<unique_ptr<int>> o;
			auto result = eastl::move(o).value_or(eastl::make_unique<int>(1337));
			VERIFY(result != nullptr);
			VERIFY(*result == 1337);
			VERIFY(!o.has_value());
		}
		
		{
			int a = 42;
			auto o = make_optional(a);
			VERIFY((is_same<decltype(o)::value_type, int>::value));
			VERIFY(o.value() == 42);
		}

		{
			// test make_optional stripping refs/cv-qualifers
			int a = 42;
			const volatile int& intRef = a;
			auto o = make_optional(intRef);
			VERIFY((is_same<decltype(o)::value_type, int>::value));
			VERIFY(o.value() == 42);
		}

		{
			int a = 10;
			const volatile int& aRef = a;
			auto o = eastl::make_optional(aRef);
			VERIFY(o.value() == 10);
		}

		{
			{
				struct local
				{
#if EA_IS_ENABLED(EA_DEPRECATIONS_FOR_2025_APRIL)
					/* implicit */ local(int p) : payload1(p) {}
#endif
					int payload1;
				};
				auto o = eastl::make_optional<local>(42);
				VERIFY(o.value().payload1 == 42);
			}
			{
				struct local
				{
#if EA_IS_ENABLED(EA_DEPRECATIONS_FOR_2025_APRIL)
					/* implicit */ local(int p1, int p2) : payload1(p1), payload2(p2) {}
#endif
					int payload1;
					int payload2;
				};
				auto o = eastl::make_optional<local>(42, 43);
				VERIFY(o.value().payload1 == 42);
				VERIFY(o.value().payload2 == 43);
			}

			{
				struct local
				{
					local(std::initializer_list<int> ilist)
					{
						payload1 = ilist.begin()[0];
						payload2 = ilist.begin()[1];
					}

					int payload1;
					int payload2;
				};

				auto o = eastl::make_optional<local>({42, 43});
				VERIFY(o.value().payload1 == 42);
				VERIFY(o.value().payload2 == 43);
			}
		}

		{
			optional<int> o1(42), o2(24);
			VERIFY(o1.value() == 42);
			VERIFY(o2.value() == 24);
			VERIFY(*o1 == 42);
			VERIFY(*o2 == 24);
			o1 = eastl::move(o2);
			VERIFY(*o2 == 24);
			VERIFY(*o1 == 24);
			VERIFY(o2.value() == 24);
			VERIFY(o1.value() == 24);
			VERIFY(bool(o1));
			VERIFY(bool(o2));
		}

		{
			struct local { int payload; };
			optional<local> o = local{ 42 }; 
			VERIFY(o->payload == 42);
		}

		{
			struct local
			{
				int test() const { return 42; }
			};

			{
				const optional<local> o = local{};
				VERIFY(o->test() == 42);
				VERIFY((*o).test() == 42);
				VERIFY(o.value().test() == 42);
				VERIFY(bool(o));
			}

			{
				optional<local> o = local{};
				VERIFY(bool(o));
				o = nullopt;
				VERIFY(!bool(o));

				VERIFY(o.value_or(local{}).test() == 42);
				VERIFY(!bool(o));
			}
		}
	}

	{
		copy_test c;
		c.value = 42;

		optional<copy_test> o1(c);
		VERIFY(copy_test::was_copied);

		copy_test::was_copied = false;

		static_assert(is_copy_constructible_v<copy_test>, "copy");
		optional<copy_test> o2(o1);
		VERIFY(copy_test::was_copied);
		VERIFY(o2->value == 42);
	}

	{
		move_test t;
		t.value = 42;

		optional<move_test> o1(eastl::move(t));
		VERIFY(move_test::was_moved);

		move_test::was_moved = false;

		optional<move_test> o2(eastl::move(o1));
		VERIFY(move_test::was_moved);
		VERIFY(o2->value == 42);
	}

	{
		forwarding_test<float>ft(1.f);
		float val = ft.GetValueOrDefault(0.f);
		VERIFY(val == 1.f);
	}

	{
		assignment_test::num_objects_inited = 0;
		{
			optional<assignment_test> o1;
			optional<assignment_test> o2 = assignment_test();
			optional<assignment_test> o3(o2);
			VERIFY(assignment_test::num_objects_inited == 2);
			o1 = nullopt;
			VERIFY(assignment_test::num_objects_inited == 2);
			o1 = o2;
			VERIFY(assignment_test::num_objects_inited == 3);
			o1 = o2;
			VERIFY(assignment_test::num_objects_inited == 3);
			o1 = nullopt;
			VERIFY(assignment_test::num_objects_inited == 2);
			o2 = o1;
			VERIFY(assignment_test::num_objects_inited == 1);
			o1 = o2;
			VERIFY(assignment_test::num_objects_inited == 1);
		}
		VERIFY(assignment_test::num_objects_inited == 0);

		{
			optional<assignment_test> o1;
			VERIFY(assignment_test::num_objects_inited == 0);
			o1 = nullopt;
			VERIFY(assignment_test::num_objects_inited == 0);
			o1 = optional<assignment_test>(assignment_test());
			VERIFY(assignment_test::num_objects_inited == 1);
			o1 = optional<assignment_test>(assignment_test());
			VERIFY(assignment_test::num_objects_inited == 1);
			optional<assignment_test> o2(eastl::move(o1));
			VERIFY(assignment_test::num_objects_inited == 2);
			o1 = nullopt;
			VERIFY(assignment_test::num_objects_inited == 1);
		}
		VERIFY(assignment_test::num_objects_inited == 0);
	}

	#if EASTL_VARIADIC_TEMPLATES_ENABLED 
	{
		struct vec3
		{
			vec3(std::initializer_list<float> ilist) { auto* p = ilist.begin();  x = *p++; y = *p++; z = *p++; }
			vec3(float _x, float _y, float _z) : x(_x), y(_y), z(_z) {}  // testing variadic template constructor overload 
			float x = 0, y = 0, z = 0;
		};

		{
			optional<vec3> o{ in_place, 4.f, 5.f, 6.f };
			VERIFY(o->x == 4 && o->y == 5 && o->z == 6);
		}

		{
			optional<vec3> o{ in_place, {4.f, 5.f, 6.f} };
			VERIFY(o->x == 4 && o->y == 5 && o->z == 6);
		}

		{
			optional<string> o(in_place, {'a', 'b', 'c'});
			VERIFY(o == string("abc"));
		}

		// http://en.cppreference.com/w/cpp/utility/optional/emplace
		{
			optional<vec3> o;
			vec3& v = o.emplace(42.f, 42.f, 42.f);
			VERIFY(o->x == 42.f && o->y == 42.f && o->z == 42.f);
			VERIFY(v.x == 42.f && v.y == 42.f && v.z == 42.f);
			v.x = 10.f;
			VERIFY(o->x == 10.f && o->y == 42.f && o->z == 42.f);
		}

		{
			optional<vec3> o;
			vec3& v = o.emplace({42.f, 42.f, 42.f});
			VERIFY(o->x == 42.f && o->y == 42.f && o->z == 42.f);
			VERIFY(v.x == 42.f && v.y == 42.f && v.z == 42.f);
			v.x = 10.f;
			VERIFY(o->x == 10.f && o->y == 42.f && o->z == 42.f);
		}

		{
			optional<int> o;
			int& i = o.emplace(42);
			VERIFY(*o == 42);
			VERIFY(i == 42);
			i = 10;
			VERIFY(*o == 10);
		}

		struct nonCopyableNonMovable
		{
			nonCopyableNonMovable(int v) : val(v) {}

			nonCopyableNonMovable(const nonCopyableNonMovable&) = delete;
			nonCopyableNonMovable(nonCopyableNonMovable&&) = delete;
			nonCopyableNonMovable& operator=(const nonCopyableNonMovable&) = delete;

			int val = 0;
		};

		{
			optional<nonCopyableNonMovable> o;
			o.emplace(42);
			VERIFY(o->val == 42);
		}

		{
			// Verify emplace will destruct object if it has been engaged.
			destructor_test::reset();
			optional<destructor_test> o;
			o.emplace();
			VERIFY(!destructor_test::destructor_ran);

			destructor_test::reset();
			o.emplace();
			VERIFY(destructor_test::destructor_ran);
		}
	}
	#endif


	// swap
	{
		{
			optional<int> o1 = 42, o2 = 24;
			VERIFY(*o1 == 42);
			VERIFY(*o2 == 24);
			o1.swap(o2);
			VERIFY(*o1 == 24);
			VERIFY(*o2 == 42);
		}

		{
			optional<int> o1 = 42, o2 = 24;
			VERIFY(*o1 == 42);
			VERIFY(*o2 == 24);
			swap(o1, o2);
			VERIFY(*o1 == 24);
			VERIFY(*o2 == 42);
		}

		{
			optional<int> o1 = 42, o2;
			VERIFY(*o1 == 42);
			VERIFY(o2.has_value() == false);
			swap(o1, o2);
			VERIFY(o1.has_value() == false);
			VERIFY(*o2 == 42);
		}

		{
			optional<int> o1 = nullopt, o2 = 42;
			VERIFY(o1.has_value() == false);
			VERIFY(*o2 == 42);
			swap(o1, o2);
			VERIFY(*o1 == 42);
			VERIFY(o2.has_value() == false);
		}
	}

	{
		optional<IntStruct> o(in_place, 10);
		optional<IntStruct> e;

		VERIFY(o < IntStruct(42));
		VERIFY(!(o < IntStruct(2)));
		VERIFY(!(o < IntStruct(10)));
		VERIFY(e < o);
		VERIFY(e < IntStruct(10));

		VERIFY(o > IntStruct(4));
		VERIFY(!(o > IntStruct(42)));

		VERIFY(o >= IntStruct(4));
		VERIFY(o >= IntStruct(10));
		VERIFY(IntStruct(4) <= o);
		VERIFY(IntStruct(10) <= o);

		VERIFY(o == IntStruct(10));
		VERIFY(o->data == IntStruct(10).data);

		VERIFY(o != IntStruct(11));
		VERIFY(o->data != IntStruct(11).data);
		
		VERIFY(e == nullopt);
		VERIFY(nullopt == e);

		VERIFY(o != nullopt);
		VERIFY(nullopt != o);
		VERIFY(nullopt < o);
		VERIFY(o > nullopt);
		VERIFY(!(nullopt > o));
		VERIFY(!(o < nullopt));
		VERIFY(nullopt <= o);
		VERIFY(o >= nullopt);

		o = 90; // perfect-forwarded assignment.
		VERIFY(o == IntStruct(90));
	}

	#if defined(EA_COMPILER_HAS_THREE_WAY_COMPARISON)
	{
		optional<IntStruct> o(in_place, 10);
		optional<IntStruct> e;

		VERIFY((o <=> IntStruct(42)) < 0);
		VERIFY((o <=> IntStruct(2)) >= 0);
		VERIFY((o <=> IntStruct(10)) >= 0);
		VERIFY((e <=> o) < 0);
		VERIFY((e <=> IntStruct(10)) < 0);

		VERIFY((o <=> IntStruct(4)) > 0);
		VERIFY(o <=> IntStruct(42) <= 0);

		VERIFY((o <=> IntStruct(4)) >= 0);
		VERIFY((o <=> IntStruct(10)) >= 0);
		VERIFY((IntStruct(4) <=> o) <= 0);
		VERIFY((IntStruct(10) <=> o) <= 0);

		VERIFY((o <=> IntStruct(10)) == 0);
		VERIFY((o->data <=> IntStruct(10).data) == 0);

		VERIFY((o <=> IntStruct(11)) != 0);
		VERIFY((o->data <=> IntStruct(11).data) != 0);

		VERIFY((e <=> nullopt) == 0);
		VERIFY((nullopt <=> e) == 0);

		VERIFY((o <=> nullopt) != 0);
		VERIFY((nullopt <=> o) != 0);
		VERIFY((nullopt <=> o) < 0);
		VERIFY((o <=> nullopt) > 0);
		VERIFY((nullopt <=> o) <= 0);
		VERIFY((o <=> nullopt) >= 0);
	}
	#endif

	// hash 
	{
		{
			// verify that the hash an empty eastl::optional object is zero.
			typedef hash<optional<int>> hash_optional_t;
			optional<int> e;
			VERIFY(hash_optional_t{}(e) == 0);
		}

		{
			// verify that the hash is the same as the hash of the underlying type
			const char* const pMessage = "Electronic Arts Canada";
			typedef hash<optional<string>> hash_optional_t;
			optional<string> o = string(pMessage);
			VERIFY(hash_optional_t{}(o) == hash<string>{}(pMessage));
		}

		{
			// Like std: disabled when hash<T> is, and optional<const T> is hashed with hash<T>.
			struct NotHashable {};
			static_assert(!is_default_constructible<hash<optional<NotHashable>>>::value, "hash<optional<NotHashable>> is disabled");
			static_assert(!is_copy_constructible<hash<optional<NotHashable>>>::value, "hash<optional<NotHashable>> is disabled");

			optional<const int> c = 7;
			VERIFY(hash<optional<const int>>{}(c) == hash<int>{}(7));
		}
	}

	// sorting
	{
		vector<optional<int>> v = {{122}, {115}, nullopt, {223}}; 
		sort(begin(v), end(v));
		vector<optional<int>> sorted = {nullopt, 115, 122, 223};

		VERIFY(v == sorted);
	}

	// test destructors being called.
	{
		destructor_test::reset();
		{
			optional<destructor_test> o = destructor_test{};
		}
		VERIFY(destructor_test::destructor_ran);

		destructor_test::reset();
		{
			optional<destructor_test> o;
		} 
		// destructor shouldn't be called as object wasn't constructed.
		VERIFY(!destructor_test::destructor_ran);


		destructor_test::reset();
		{
			optional<destructor_test> o = {};
		} 
		// destructor shouldn't be called as object wasn't constructed.
		VERIFY(!destructor_test::destructor_ran);

		destructor_test::reset();
		{
			optional<destructor_test> o = nullopt; 
		} 
		// destructor shouldn't be called as object wasn't constructed.
		VERIFY(!destructor_test::destructor_ran);
	}

	// optional rvalue tests
	{
		VERIFY(*optional<uint32_t>(1u)						== 1u);
		VERIFY(optional<uint32_t>(1u).value()				== 1u);
		VERIFY(optional<uint32_t>(1u).value_or(0xdeadf00d)	== 1u);
		VERIFY(optional<uint32_t>().value_or(0xdeadf00d)	== 0xdeadf00d);
		VERIFY(optional<uint32_t>(1u).has_value() == true);
		VERIFY(optional<uint32_t>().has_value() == false);
		VERIFY( optional<IntStruct>(in_place, 10)->data		== 10);

	}

	// alignment type tests
	{
		static_assert(alignof(optional<Align16>) == alignof(Align16), "optional alignment failure");
		static_assert(alignof(optional<Align32>) == alignof(Align32), "optional alignment failure");
		static_assert(alignof(optional<Align64>) == alignof(Align64), "optional alignment failure");
	}

	{
		// user reported regression that failed to compile
		struct local_struct
		{
			local_struct() {}
			~local_struct() {}
		};
		static_assert(!eastl::is_trivially_destructible_v<local_struct>, "");

		{
			local_struct ls;
			eastl::optional<local_struct> o{ls};
		}
		{
			const local_struct ls;
			eastl::optional<local_struct> o{ls};
		}
	}

	{
		{
			// user regression
			eastl::optional<eastl::string> o = eastl::string("Hello World");
			eastl::optional<eastl::string> co;

			co = o; // force copy-assignment

			VERIFY( o.value().data() != co.value().data());
			VERIFY( o.value().data() == eastl::string("Hello World"));
			VERIFY(co.value().data() == eastl::string("Hello World"));
		}
		{
			// user regression
			EA_DISABLE_VC_WARNING(4625 4626) // copy/assignment operator constructor was implicitly defined as deleted
			struct local
			{
				eastl::unique_ptr<int> ptr;
			};
			EA_RESTORE_VC_WARNING()

			eastl::optional<local> o1 = local{eastl::make_unique<int>(42)};
			eastl::optional<local> o2;

			o2 = eastl::move(o1);

			VERIFY(!!o1 == true);
			VERIFY(!!o2 == true);
			VERIFY(!!o1->ptr == false);
			VERIFY(!!o2->ptr == true);
			VERIFY(o2->ptr.get() != nullptr);
			VERIFY(o1.has_value());
		}
		{
			// user regression
			static bool copyCtorCalledWithUninitializedValue;
			static bool moveCtorCalledWithUninitializedValue;
			copyCtorCalledWithUninitializedValue = moveCtorCalledWithUninitializedValue = false;
			struct local
			{
				uint32_t val;
				local()
					: val(0xabcdabcd)
				{}
				local(const local& other)
					: val(other.val)
				{
					if (other.val != 0xabcdabcd)
						copyCtorCalledWithUninitializedValue = true;
				}
				local(local&& other)
					: val(eastl::move(other.val))
				{
					if (other.val != 0xabcdabcd)
						moveCtorCalledWithUninitializedValue = true;
				}
				local& operator=(const local&) = delete;
			};
			eastl::optional<local> n;
			eastl::optional<local> o1(n);
			VERIFY(!copyCtorCalledWithUninitializedValue);
			eastl::optional<local> o2(eastl::move(n));
			VERIFY(!moveCtorCalledWithUninitializedValue);
		}
	}

	{
		auto testFn = []() -> optional<int>
		{
			return eastl::nullopt;
		};

		auto o = testFn();
		VERIFY(!!o == false);
	}

	{
		struct convert_to_bool
		{
			convert_to_bool() = default;

			constexpr explicit operator bool() const noexcept { return true; }
		};

		optional<bool> x{ convert_to_bool{} }; // optional<bool>(convert_to_bool), which converts to bool.
		VERIFY(x.has_value());
		VERIFY(x.value());
	}

	// enable/disable constructors & assignment based on bool type
	{
		optional<int> x{ 3 };
		optional<bool> y{ x };
		VERIFY(y.has_value());
		VERIFY(y.value());

		optional<bool> z{ move(y) };
		VERIFY(z.has_value());
		VERIFY(z.value());

		bool a = true;
		optional<bool> b{ a };
		optional<bool> c{ move(a) };
	}

	// enable/disable constructor appropriately
	{
		static constexpr int sentinel_value = 8;

		struct construct_from_optional
		{
			construct_from_optional() = default;
			construct_from_optional(optional<int>) : m_value(sentinel_value) {}

			int m_value{ 0 };
		};

		// optional<construct_from_optional>(construct_from_optional) which calls construct_from_optional(optional<int>), don't call converting copy constructor optional<construct_from_optional>(optional<int>). 
		optional<int> x;
		optional<construct_from_optional> y{ x };
		VERIFY(y.has_value());
		VERIFY(y.value().m_value == sentinel_value);
	}

	#endif // EASTL_OPTIONAL_ENABLED

	nErrorCount += TestOptional_MonadicOperations();
	
	return nErrorCount;
}

