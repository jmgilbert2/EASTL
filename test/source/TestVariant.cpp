/////////////////////////////////////////////////////////////////////////////
// Copyright (c) Electronic Arts Inc. All rights reserved.
/////////////////////////////////////////////////////////////////////////////


#include "EASTLTest.h"
#include <EASTL/string.h>
#include <EASTL/algorithm.h>
#include <EASTL/sort.h>
#include <EASTL/bonus/overloaded.h>
#include <memory>
#include <string>
#include <type_traits>
#include <variant>

// 4512/4626 - 'class' : assignment operator could not be generated.  // This disabling would best be put elsewhere.
EA_DISABLE_VC_WARNING(4512 4626);

#ifdef EA_COMPILER_CPP14_ENABLED
#include "ConceptImpls.h"
#include <EASTL/variant.h>

///////////////////////////////////////////////////////////////////////////////
// Exception specifications: hash<monostate> is noexcept, hash<variant> is noexcept if hashing every alternative is,
// and the in_place_index constructor with an initializer_list is noexcept if the alternative's constructor is.
//
namespace NoexceptVariantTest
{
	// A hash that is noexcept when Nothrow. Only declared: used in unevaluated operands.
	template <bool Nothrow>
	struct HashedElem {};

	// The constructor with an initializer_list may throw when !Nothrow.
	template <bool Nothrow>
	struct ListElem
	{
		ListElem(std::initializer_list<int>, int) EA_NOEXCEPT_IF(Nothrow);
	};

	// Alternatives whose hash's default constructor may throw, or whose hash returns a proxy whose conversion to size_t
	// may throw; the calls themselves can't. TestVariantHash hashes a variant<int, HashProxyElem>.
	struct HashCtorElem {};
	struct HashProxyElem {};
	struct HashProxy
	{
		operator size_t() const { return 7; }
	};

	// A move-only type whose move constructor may throw.
	struct MoveOnlyMayThrow
	{
		MoveOnlyMayThrow(MoveOnlyMayThrow&&);
		MoveOnlyMayThrow& operator=(MoveOnlyMayThrow&&);
	};
}

namespace eastl
{
	template <bool Nothrow>
	struct hash<NoexceptVariantTest::HashedElem<Nothrow>>
	{
		size_t operator()(const NoexceptVariantTest::HashedElem<Nothrow>&) const EA_NOEXCEPT_IF(Nothrow);
	};

	template <>
	struct hash<NoexceptVariantTest::HashCtorElem>
	{
		hash();
		size_t operator()(const NoexceptVariantTest::HashCtorElem&) const EA_NOEXCEPT;
	};

	template <>
	struct hash<NoexceptVariantTest::HashProxyElem>
	{
		NoexceptVariantTest::HashProxy operator()(const NoexceptVariantTest::HashProxyElem&) const EA_NOEXCEPT { return {}; }
	};
}

namespace NoexceptVariantTest
{
	using eastl::declval;
	typedef eastl::variant<HashedElem<true>>                    NothrowHashVariant;
	typedef eastl::variant<HashedElem<true>, HashedElem<false>> ThrowingHashVariant;

	static_assert(noexcept(eastl::hash<eastl::monostate>()(declval<eastl::monostate>())), "hash<monostate> is noexcept");
	static_assert( noexcept(eastl::hash<NothrowHashVariant>()(declval<const NothrowHashVariant&>())), "hash<variant> is noexcept if hashing every alternative is");
	static_assert(!noexcept(eastl::hash<ThrowingHashVariant>()(declval<const ThrowingHashVariant&>())), "hash<variant> may throw if hashing an alternative may");
	static_assert(!noexcept(eastl::hash<eastl::variant<HashCtorElem>>()(declval<const eastl::variant<HashCtorElem>&>())), "hash<variant> may throw if constructing an alternative's hash may");
	static_assert(!noexcept(eastl::hash<eastl::variant<HashProxyElem>>()(declval<const eastl::variant<HashProxyElem>&>())), "hash<variant> may throw if converting an alternative's hash to size_t may");

	static_assert( eastl::is_move_constructible<eastl::variant<MoveOnlyMayThrow>>::value, "variant of a move-only type whose move may throw is move constructible");
	static_assert(!eastl::is_nothrow_move_constructible<eastl::variant<MoveOnlyMayThrow>>::value, "variant's move constructor may throw if the alternative's may");

	static_assert(noexcept(eastl::variant<ListElem<true>>(eastl::in_place_index<0>, declval<std::initializer_list<int>>(), 1)), "variant(in_place_index<I>, initializer_list, args...) is noexcept");
	static_assert(!noexcept(eastl::variant<ListElem<false>>(eastl::in_place_index<0>, declval<std::initializer_list<int>>(), 1)), "variant(in_place_index<I>, initializer_list, args...) may throw if the alternative's constructor may");
}


#if EASTL_EXCEPTIONS_ENABLED

// Intentionally Non-Trivial.
// There are optimizations we can make in variant if the types are trivial that we don't currently do but can do.
template <typename T>
struct valueless_struct
{
	valueless_struct() {}

	valueless_struct(const valueless_struct&) {}

	~valueless_struct() {}

	struct exception_tag {};

	operator T() const { throw exception_tag{}; }
};

#endif


int TestVariantAlternative()
{
	using namespace eastl;
	int nErrorCount = 0;
	{
		using v_t = variant<int>;
		static_assert(is_same_v<variant_alternative_t<0, v_t>, int>, "error variant_alternative");
	}
	{
		using v_t = variant<int, long, short, char>;

		static_assert(is_same_v<variant_alternative_t<0, v_t>, int>, "error variant_alternative");
		static_assert(is_same_v<variant_alternative_t<1, v_t>, long>, "error variant_alternative");
		static_assert(is_same_v<variant_alternative_t<2, v_t>, short>, "error variant_alternative");
		static_assert(is_same_v<variant_alternative_t<3, v_t>, char>, "error variant_alternative");
	}
	{
		struct custom_type1 {};
		struct custom_type2 {};
		struct custom_type3 {};

		using v_t = variant<int, long, short, char, size_t, unsigned, signed, custom_type1, custom_type2, custom_type3>;

		static_assert(is_same_v<variant_alternative_t<5, v_t>, unsigned>, "error variant_alternative");
		static_assert(is_same_v<variant_alternative_t<6, v_t>, signed>, "error variant_alternative");
		static_assert(is_same_v<variant_alternative_t<7, v_t>, custom_type1>, "error variant_alternative");
		static_assert(is_same_v<variant_alternative_t<8, v_t>, custom_type2>, "error variant_alternative");
		static_assert(is_same_v<variant_alternative_t<9, v_t>, custom_type3>, "error variant_alternative");
	}
	// cv-qualifier tests
	{
		using v_t = variant<int, const int, volatile int, const volatile int>;

		static_assert(is_same_v<variant_alternative_t<0, v_t>, int>, "error variant_alternative");
		static_assert(is_same_v<variant_alternative_t<1, v_t>, const int>, "error variant_alternative");
		static_assert(is_same_v<variant_alternative_t<2, v_t>, volatile int>, "error variant_alternative");
		static_assert(is_same_v<variant_alternative_t<3, v_t>, const volatile int>, "error variant_alternative");
	}
	return nErrorCount;
}

int TestVariantSize()
{
	using namespace eastl;
	int nErrorCount = 0;

	static_assert(variant_size<variant<int>>() == 1, "error variant_size");
	static_assert(variant_size<variant<int, int>>() == 2, "error variant_size");
	static_assert(variant_size<variant<int, int, int, int>>() == 4, "error variant_size");
	static_assert(variant_size<variant<const int>>() == 1, "error variant_size");
	static_assert(variant_size<variant<volatile int>>() == 1, "error variant_size");
	static_assert(variant_size<variant<const volatile int>>() == 1, "error variant_size");

	static_assert(variant_size_v<variant<int>> == 1, "error variant_size");
	static_assert(variant_size_v<variant<int, int>> == 2, "error variant_size");
	static_assert(variant_size_v<variant<int, int, int, int>> == 4, "error variant_size");
	static_assert(variant_size_v<variant<const int>> == 1, "error variant_size");
	static_assert(variant_size_v<variant<volatile int>> == 1, "error variant_size");
	static_assert(variant_size_v<variant<const volatile int>> == 1, "error variant_size");

	static_assert(variant_size_v<variant<int, int>> == 2, "error variant_size_v");
	static_assert(variant_size_v<variant<volatile int, const int>> == 2, "error variant_size_v");
	static_assert(variant_size_v<variant<volatile int, const int, const volatile int>> == 3, "error variant_size_v");

	return nErrorCount;
}

template<class T>
constexpr bool has_default_hash_v = eastl::internal::is_hasher_for_v<eastl::hash<T>, T>;

int TestVariantHash()
{
	using namespace eastl;
	int nErrorCount = 0;

	{ hash<monostate> h; EA_UNUSED(h); }

	// basic hash example - discriminates between values.
	{
		using variant_type = variant<int, unsigned int>;
		hash<variant_type> hasher;
		VERIFY(hasher(variant_type{ in_place_index<0>, 10 }) != hasher(variant_type{ in_place_index<1>, 20 }));
	}

	// hash<variant> should hash the index so that it can distinguish between non-unique alternative types.
	{
		using variant_type = variant<int, int>;
		hash<variant_type> hasher;
		VERIFY(hasher(variant_type{ in_place_index<0>, 10 }) != hasher(variant_type{ in_place_index<1>, 10 }));
	}

	// The alternatives' hashes may return different types, each convertible to size_t.
	{
		using variant_type = variant<int, NoexceptVariantTest::HashProxyElem>;
		hash<variant_type> hasher;
		VERIFY(hasher(variant_type{ in_place_index<0>, 7 }) != hasher(variant_type{ in_place_index<1> }));
	}

	struct no_hash {};

	static_assert(has_default_hash_v<monostate>, "hashable");
	static_assert(!has_default_hash_v<no_hash>, "!hashable");

	static_assert(has_default_hash_v<variant<monostate>>, "hashable");
	static_assert(has_default_hash_v<variant<monostate, monostate>>, "hashable");
	static_assert(has_default_hash_v<variant<const monostate, monostate>>, "hashable");
	static_assert(has_default_hash_v<variant<monostate, const monostate>>, "hashable");

	static_assert(!has_default_hash_v<variant<no_hash>>, "!hashable");
	static_assert(!has_default_hash_v<variant<no_hash, monostate>>, "!hashable");
	static_assert(!has_default_hash_v<variant<monostate, no_hash>>, "!hashable");

	// A disabled hash, as in std: not default constructible and not copyable.
	static_assert(!is_default_constructible<hash<variant<no_hash>>>::value, "hash<variant<no_hash>> is disabled");
	static_assert(!is_copy_constructible<hash<variant<monostate, no_hash>>>::value, "hash<variant<monostate, no_hash>> is disabled");

	return nErrorCount;
}

int TestVariantBasic()
{
	using namespace eastl;
	int nErrorCount = 0;

	{ VERIFY(variant_npos == size_t(-1)); }

	// variant used to:
	//  - internally store a pointer.
	//  - use a minimum of 16 bytes for its internal buffer for the alternative storage.
	// both of these overheads have been removed.
	static_assert(sizeof(variant<int>) <= 2 * sizeof(size_t), "size");

	{ variant<int> v;                                                         EA_UNUSED(v); }
	{ variant<int, short> v;                                                  EA_UNUSED(v); }
	{ variant<int, short, float> v;                                           EA_UNUSED(v); }
	{ variant<int, short, float, char> v;                                     EA_UNUSED(v); }
	{ variant<int, short, float, char, long> v;                               EA_UNUSED(v); }
	{ variant<int, short, float, char, long, long long> v;                    EA_UNUSED(v); }
	{ variant<int, short, float, char, long, long long, double> v;            EA_UNUSED(v); }

	{ variant<monostate> v;                                                   EA_UNUSED(v); }
	{ variant<monostate, NotDefaultConstructible> v;                          EA_UNUSED(v); }
	{ variant<int, NotDefaultConstructible> v;                                EA_UNUSED(v); }

	{
		struct MyObj
		{
			MyObj() : i(1337) {}
			~MyObj() {}

			int i;
		};

		struct MyObj2
		{
			MyObj2(int& ii) : i(ii) {}
			~MyObj2() {}

			MyObj2& operator=(const MyObj2&) = delete;

			int& i;
		};

		static_assert(!eastl::is_trivially_destructible_v<MyObj>, "MyObj can't be trivially destructible");
		static_assert(!eastl::is_trivially_destructible_v<MyObj2>, "MyObj2 can't be trivially destructible");
		static_assert(eastl::is_copy_constructible_v<MyObj>, "MyObj can be copy constructed");
		static_assert(eastl::is_copy_constructible_v<MyObj2>, "MyObj2 can't be copy constructed");
		static_assert(eastl::is_copy_assignable_v<MyObj>, "MyObj can be copy assigned");
		static_assert(!eastl::is_copy_assignable_v<MyObj2>, "MyObj2 can't be copy assigned");

		{
			eastl::variant<MyObj, MyObj2> myVar;
			VERIFY(get<MyObj>(myVar).i == 1337);
		}

		{
			eastl::variant<MyObj, MyObj2> myVar = MyObj();
			VERIFY(get<MyObj>(myVar).i == 1337);
		}

		{
			int i = 42;
			eastl::variant<MyObj, MyObj2> myVar = MyObj2(i);
			VERIFY(get<MyObj2>(myVar).i == 42);
		}

		{
			auto m = MyObj();
			m.i = 2000;

			eastl::variant<MyObj, MyObj2> myVar = m;
			VERIFY(get<MyObj>(myVar).i == 2000);
		}
	}

	{ variant<int, int> v;                                                    EA_UNUSED(v); }
	{ variant<const short, volatile short, const volatile short> v;           EA_UNUSED(v); }
	{ variant<int, int, const short, volatile short, const volatile short> v; EA_UNUSED(v); }

	{
		// verify constructors and destructors are called
		{
			variant<TestObject> v = TestObject(1337);
			VERIFY((get<TestObject>(v)).mX == 1337);

			variant<TestObject> vCopy = v;
			VERIFY((get<TestObject>(vCopy)).mX == 1337);
		}
		VERIFY(TestObject::IsClear());
		TestObject::Reset();
	}

	{
		variant<string> v;
		VERIFY(*(get_if<string>(&v)) == "");
		VERIFY(get_if<string>(&v)->empty());
		VERIFY(get_if<string>(&v)->length() == 0);
		VERIFY(get_if<string>(&v)->size() == 0);

		*(get_if<string>(&v)) += 'a';
		VERIFY(*(get_if<string>(&v)) == "a");
	}

	return nErrorCount;
}

int TestVariantGet()
{
	using namespace eastl;
	int nErrorCount = 0;

	{
		const char* strValue = "canada";
		using v_t = variant<int, string>;
		{
			v_t v;
			v = 42;
			VERIFY(v.index() == 0);
			VERIFY(*get_if<int>(&v) == 42);
			VERIFY(get<int>(v) == 42);
			VERIFY( holds_alternative<int>(v));
			VERIFY(!holds_alternative<string>(v));
		}
		{
			v_t v;
			v = strValue;
			VERIFY(v.index() == 1);
			VERIFY(*get_if<string>(&v) == strValue);
			VERIFY(get<string>(v) == strValue);
			VERIFY(!holds_alternative<int>(v));
			VERIFY(holds_alternative<string>(v));
			VERIFY(get<string>(move(v)) == strValue);
		}
		{
			v_t v;
			v = 42;
			VERIFY(v.index() == 0);
			VERIFY(*get_if<0>(&v) == 42);
			VERIFY(get<0>(v) == 42);
			VERIFY( holds_alternative<int>(v));
			VERIFY(!holds_alternative<string>(v));
		}
		{
			 v_t v;
			 v = strValue;
			 VERIFY(v.index() == 1);
			 VERIFY(*get_if<1>(&v) == strValue);
			 VERIFY(get<1>(v) == strValue);
			 VERIFY(!holds_alternative<int>(v));
			 VERIFY( holds_alternative<string>(v));
		}
		{
			 v_t v;
			 v = strValue;
			 VERIFY(v.index() == 1);
			 VERIFY(*get_if<1>(&v) == strValue);
			 VERIFY(get_if<0>(&v) == nullptr);
		}
		{
			 VERIFY(get_if<0>((v_t*)nullptr) == nullptr);
			 VERIFY(get_if<1>((v_t*)nullptr) == nullptr);
		}
		{
#if EASTL_EXCEPTIONS_ENABLED
			v_t v;
			v = strValue;
			EATEST_VERIFY_THROW(get<0>(v));
			EATEST_VERIFY_THROW(get<int>(v));
			auto* str = get_if<1>(&v);
			VERIFY(str && *str == strValue);
#endif
		}
	}

	return nErrorCount;
}

int TestVariantHoldsAlternative()
{
	using namespace eastl;
	int nErrorCount = 0;

	{
		{
			using v_t = variant<int, short>;  // default construct first type
			v_t v;

			// no matching overload, type is not an alternative.
			// holds_alternative<long>(v);
			// holds_alternative<string>(v);
			VERIFY( holds_alternative<int>(v));    // variant does hold an int, because its a default constructible first parameter
			VERIFY(!holds_alternative<short>(v));  // variant does not hold a short
		}

		{
			using v_t = variant<monostate, int, short>;  // default construct monostate
			v_t v;

			// no matching overload, type is not an alternative.
			// holds_alternative<long>(v);
			// holds_alternative<string>(v);
			VERIFY(!holds_alternative<int>(v));    // variant does not hold an int 
			VERIFY(!holds_alternative<short>(v));  // variant does not hold a short
		}

		{
			using v_t = variant<monostate, int>;

			{
				v_t v;
				VERIFY(!holds_alternative<int>(v));   // variant does not hold an int

				v = 42;
				VERIFY(holds_alternative<int>(v));	// variant does hold an int
			}

			{
				v_t v1, v2;
				VERIFY(!holds_alternative<int>(v1));
				VERIFY(!holds_alternative<int>(v2));

				v1 = 42;
				VERIFY(holds_alternative<int>(v1));
				VERIFY(!holds_alternative<int>(v2));

				eastl::swap(v1, v2);
				VERIFY(!holds_alternative<int>(v1));
				VERIFY(holds_alternative<int>(v2));
			}
		}
	}

	return nErrorCount;
}

int TestVariantValuelessByException()
{
	using namespace eastl;
	int nErrorCount = 0;

	{
		{
			using v_t = variant<int, short>;
			static_assert(eastl::is_default_constructible_v<v_t>, "valueless_by_exception error");

			v_t v;
			VERIFY(!v.valueless_by_exception());

			v = 42;
			VERIFY(!v.valueless_by_exception());
		}

		{
			using v_t = variant<monostate, int>;
			static_assert(eastl::is_default_constructible_v<v_t>, "valueless_by_exception error");

			v_t v1, v2;
			VERIFY(!v1.valueless_by_exception());
			VERIFY(!v2.valueless_by_exception());

			v1 = 42;
			VERIFY(!v1.valueless_by_exception());
			VERIFY(!v2.valueless_by_exception());

			eastl::swap(v1, v2);
			VERIFY(!v1.valueless_by_exception());
			VERIFY(!v2.valueless_by_exception());

			v1 = v2;
			VERIFY(!v1.valueless_by_exception());
			VERIFY(!v2.valueless_by_exception());
		}

		{
			struct NotDefaultConstructibleButHasConversionCtor
			{
				NotDefaultConstructibleButHasConversionCtor() = delete;
				NotDefaultConstructibleButHasConversionCtor(int) {}
			};
			static_assert(!eastl::is_default_constructible<NotDefaultConstructibleButHasConversionCtor>::value, "valueless_by_exception error");

			using v_t = variant<NotDefaultConstructibleButHasConversionCtor>;
			v_t v(42);
			static_assert(!eastl::is_default_constructible_v<v_t>, "valueless_by_exception error");
			VERIFY(!v.valueless_by_exception());
		}

		{
			struct NotDefaultConstructible
			{
				NotDefaultConstructible() = delete;
				explicit NotDefaultConstructible(int) {}
			};
			static_assert(!eastl::is_default_constructible<NotDefaultConstructible>::value, "is_default_constructible");

			using v_t = variant<float, NotDefaultConstructible>;
			v_t v;
			static_assert(eastl::is_default_constructible_v<v_t>, "is_default_constructible");
			VERIFY(!v.valueless_by_exception());
		}

		// TODO(rparolin):  review exception safety for variant types 
		//
		// {
		// #if EASTL_EXCEPTIONS_ENABLED
		//     struct DefaultConstructibleButThrows
		//     {
		//         DefaultConstructibleButThrows() {}
		//         ~DefaultConstructibleButThrows() {}
		//
		//         DefaultConstructibleButThrows(DefaultConstructibleButThrows&&) { throw 42; }
		//         DefaultConstructibleButThrows(const DefaultConstructibleButThrows&) { throw 42; }
		//         DefaultConstructibleButThrows& operator=(const DefaultConstructibleButThrows&) { throw 42; }
		//         DefaultConstructibleButThrows& operator=(DefaultConstructibleButThrows&&) { throw 42; }
		//     };
		//
		//     using v_t = variant<DefaultConstructibleButThrows>;
		//
		//     v_t v1;
		//     VERIFY(!v1.valueless_by_exception());
		//
		//     try
		//     {
		//         v1 = DefaultConstructibleButThrows();
		//     }
		//     catch (...)
		//     {
		//         VERIFY(v1.valueless_by_exception());
		//     }
		// #endif
		// }
	}

	return nErrorCount;
}

int TestVariantCopyAndMove()
{
	using namespace eastl;
	int nErrorCount = 0;

	{
		using v_t = variant<int, short, char>;

		v_t v1 = 42;
		v_t v2 = v1;

		VERIFY(get<int>(v2) == get<int>(v1));
	}

	return nErrorCount;
}

int TestVariantEmplace()
{
	using namespace eastl;
	int nErrorCount = 0;

	{
		variant<int> v;
		v.emplace<int>(42);
		VERIFY(get<int>(v) == 42);
	}
	{
		variant<int> v;
		v.emplace<0>(42);
		VERIFY(get<0>(v) == 42);
	}

	{
		variant<int, short, long> v;

		v.emplace<0>(42);
		VERIFY(get<0>(v) == 42);

		v.emplace<1>(short(43));
		VERIFY(get<1>(v) == short(43));

		v.emplace<2>(44L);
		VERIFY(get<2>(v) == 44L);
	}
	{
		variant<int, short, long> v;

		v.emplace<int>(42);
		VERIFY(get<int>(v) == 42);

		v.emplace<short>(short(43));
		VERIFY(get<short>(v) == short(43));

		v.emplace<long>(44L);
		VERIFY(get<long>(v) == 44L);
	}

	{
		{
			variant<TestObject> v;
			v.emplace<0>(1337);
			VERIFY(get<0>(v).mX == 1337);
		}
		VERIFY(TestObject::IsClear());
		TestObject::Reset();
	}

	{
		{
			variant<int, TestObject> v;

			v.emplace<int>(42);
			VERIFY(get<int>(v) == 42);

			v.emplace<TestObject>(1337);
			VERIFY(get<TestObject>(v).mX == 1337);

			v.emplace<TestObject>(1338, 42, 3);
			VERIFY(get<TestObject>(v).mX == 1338 + 42 + 3);
		}
		VERIFY(TestObject::IsClear());
		TestObject::Reset();
	}

	// emplace<T>() is invalid if T matches more than one of the variant's alternative types,
	// but emplace<I>() is fine.
	{
		variant<int, int> v;

		v.emplace<0>(42);
		VERIFY(get<0>(v) == 42);

		v.emplace<1>(1337);
		VERIFY(get<1>(v) == 1337);
	}

	{
		{
			struct r {
				r() = default;
				r(int x) : mX(x) {}
				int mX;
			};

			variant<int, r> v;

			v.emplace<0>(42);
			VERIFY(get<0>(v) == 42);

			v.emplace<1>(1337);
			VERIFY(get<1>(v).mX == 1337);
		}
	}

	{
		struct r {
			r() = default;
			r(int a, int b, int c, int d) : a(a), b(b), c(c), d(d) {}
			r(std::initializer_list<int> l)
			{
				auto it = l.begin();

				a = *it++;
				b = *it++;
				c = *it++;
				d = *it++;
			}
			int a, b, c, d;
		};

		r aa{1,2,3,4};
		VERIFY(aa.a == 1);
		VERIFY(aa.b == 2);
		VERIFY(aa.c == 3);
		VERIFY(aa.d == 4);

		variant<r> v;
		v.emplace<0>(std::initializer_list<int>{1,2,3,4});

		VERIFY(get<r>(v).a == 1);
		VERIFY(get<r>(v).b == 2);
		VERIFY(get<r>(v).c == 3);
		VERIFY(get<r>(v).d == 4);
	}

	return nErrorCount;
}

int TestVariantSwap()
{
	using namespace eastl;
	int nErrorCount = 0;

	{
		variant<int, float> v1 = 42;
		variant<int, float> v2 = 24;

		v1.swap(v2);

		VERIFY(get<int>(v1) == 24); 
		VERIFY(get<int>(v2) == 42);

		v1.swap(v2);

		VERIFY(get<int>(v1) == 42); 
		VERIFY(get<int>(v2) == 24);
	}

	{
		 variant<string> v1 = "Hello";
		 variant<string> v2 = "World";

		 VERIFY(get<string>(v1) == "Hello"); 
		 VERIFY(get<string>(v2) == "World");

		 v1.swap(v2);

		 VERIFY(get<string>(v1) == "World");
		 VERIFY(get<string>(v2) == "Hello"); 
	}

	{
		variant<TestObject> v1{ in_place_type<TestObject>, 1337 };
		variant<TestObject> v2{ in_place_type<TestObject>, 9001 };

		swap(v1, v2); // same alternative types; calls swap(TestObject&, TestObject&);

		VERIFY(get<TestObject>(v1).mX == 9001);
		VERIFY(get<TestObject>(v2).mX == 1337);
#if EA_IS_ENABLED(EA_DEPRECATIONS_FOR_2025_OCT) // This test fails in previous EASTL versions.
		VERIFY(TestObject::sTOSwapCount == 1);
#endif
		VERIFY(TestObject::sTODefaultCtorCount == 2);
		VERIFY(TestObject::sTOCopyCtorCount == 0);
	}
	VERIFY(TestObject::Reset());

	{
		variant<int, TestObject> v1{ in_place_type<int>, 1337 };
		variant<int, TestObject> v2{ in_place_type<TestObject>, 9001 };

		swap(v1, v2); // differing alternative types; swaps by move construction (no assignments).

		VERIFY(get<TestObject>(v1).mX == 9001);
		VERIFY(get<int>(v2) == 1337);
		VERIFY(TestObject::sTOSwapCount == 0);
		VERIFY(TestObject::sTODefaultCtorCount == 1);
		VERIFY(TestObject::sTOCopyCtorCount == 0);
		VERIFY(TestObject::sTOMoveCtorCount >= 1);
		VERIFY(TestObject::sTOCopyAssignCount == 0);
		VERIFY(TestObject::sTOMoveAssignCount == 0);
	}
	VERIFY(TestObject::Reset());

	return nErrorCount;
}

int TestVariantRelOps()
{
	using namespace eastl;
	int nErrorCount = 0;

	{
		variant<int, float> v1 = 42;
		variant<int, float> v2 = 24;
		variant<int, float> v1e = v1;

		VERIFY(v1 == v1e);
		VERIFY(v1 != v2);
		VERIFY(v1 > v2);
		VERIFY(v2 < v1);
	}

	{
		vector<variant<int, string>> v = {{1}, {3}, {7}, {4}, {0}, {5}, {2}, {6}, {8}};
		eastl::sort(v.begin(), v.end());
		VERIFY(eastl::is_sorted(v.begin(), v.end()));
	}

	return nErrorCount;
}


int TestVariantInplaceCtors()
{
	using namespace eastl;
	int nErrorCount = 0;

	{
		variant<int, int> v(in_place_index<0>, 42);
		VERIFY(get<0>(v) == 42);
		VERIFY(v.index() == 0);
	}

	{
		variant<int, int> v(in_place_index<1>, 42);
		VERIFY(get<1>(v) == 42);
		VERIFY(v.index() == 1);
	}

	{
		variant<int, string> v(in_place_type<int>, 42);
		VERIFY(get<0>(v) == 42);
		VERIFY(v.index() == 0);
	}

	{
		variant<int, string> v(in_place_type<string>, "hello");
		VERIFY(get<1>(v) == "hello");
		VERIFY(v.index() == 1);
	}

	return nErrorCount;
}

// Many Compilers are smart and will fully inline the visitor in our unittests,
// Thereby not actually testing the recursive call.
EA_NO_INLINE int TestVariantVisitNoInline(const eastl::variant<int, bool, unsigned>& v)
{
	int nErrorCount = 0;

	bool bVisited = false;

	struct MyVisitor
	{
		MyVisitor() = delete;
		MyVisitor(bool& visited) : mVisited(visited) {};

		void operator()(int) { mVisited = true; }
		void operator()(bool) { mVisited = true; }
		void operator()(unsigned) { mVisited = true; }

		bool& mVisited;
	};

	eastl::visit(MyVisitor(bVisited), v);

	EATEST_VERIFY(bVisited);

	return nErrorCount;
}

EA_NO_INLINE int TestVariantVisit2NoInline(const eastl::variant<int, bool>& v0, const eastl::variant<int, bool>& v1)
{
	int nErrorCount = 0;

	bool bVisited = false;

	struct MyVisitor
	{
		MyVisitor() = delete;
		MyVisitor(bool& visited) : mVisited(visited) {};

		void operator()(int, int) { mVisited = true; }
		void operator()(bool, int) { mVisited = true; }
		void operator()(int, bool) { mVisited = true; }
		void operator()(bool, bool) { mVisited = true; }

		bool& mVisited;
	};

	eastl::visit(MyVisitor(bVisited), v0, v1);

	EATEST_VERIFY(bVisited);

	return nErrorCount;
}

EA_NO_INLINE int TestVariantVisit3tNoInline(const eastl::variant<int, bool>& v0, const eastl::variant<int, bool>& v1, const eastl::variant<int, bool>& v2)
{
	int nErrorCount = 0;

	bool bVisited = false;

	struct MyVisitor
	{
		MyVisitor() = delete;
		MyVisitor(bool& visited) : mVisited(visited) {};

		void operator()(int, int, int) { mVisited = true; }
		void operator()(bool, int, int) { mVisited = true; }
		void operator()(int, bool, int) { mVisited = true; }
		void operator()(bool, bool, int) { mVisited = true; }

		void operator()(int, int, bool) { mVisited = true; }
		void operator()(bool, int, bool) { mVisited = true; }
		void operator()(int, bool, bool) { mVisited = true; }
		void operator()(bool, bool, bool) { mVisited = true; }

		bool& mVisited;
	};

	eastl::visit(MyVisitor(bVisited), v0, v1, v2);

	EATEST_VERIFY(bVisited);

	return nErrorCount;
}

int TestVariantVisitorOverloaded()
{
	using namespace eastl;
	int nErrorCount = 0;

	using v_t = variant<int, string, double, long>;
	v_t arr[] = {42, "jean", 42.0, 42L};
	v_t v{42.0};


	#ifdef __cpp_deduction_guides
	{
		int count = 0;

		for (auto& e : arr)
		{
			eastl::visit(
				overloaded{
					[&](int)    { count++; },
					[&](string) { count++; },
					[&](double) { count++; },
			   		[&](long)   { count++; }},
				e
			);
		}

		VERIFY(count == EAArrayCount(arr));
	}

	{
		double visitedValue = 0.0f;

		eastl::visit(
			overloaded{
				[](int)    { },
				[](string) { },
				[&](double d) { visitedValue = d; },
				[](long)   { }},
			v
		);

		VERIFY(visitedValue == 42.0f);
	}

	#endif

	{
		int count = 0;

		for (auto& e : arr)
		{
			eastl::visit(
				eastl::make_overloaded(
					[&](int)    { count++; },
					[&](string) { count++; },
					[&](double) { count++; },
					[&](long)   { count++; }), 
				e
			);
		}

		VERIFY(count == EAArrayCount(arr));
	}

	{
		double visitedValue = 0.0f;

		eastl::visit(
			eastl::make_overloaded(
				[](int)    { },
				[](string) { },
				[&](double d) { visitedValue = d; },
				[](long)   { }),
			v
		);

		VERIFY(visitedValue == 42.0f);
	}

	return nErrorCount;
}

int TestVariantVisitor()
{
	using namespace eastl;
	int nErrorCount = 0;

	using v_t = variant<int, string, double, long>;

	{
		v_t arr[] = {42, "hello", 42.0, 42L};

		int count = 0;
		for (auto& e : arr)
		{
			eastl::visit([&](auto){ count++; }, e);
		}

		VERIFY(count == EAArrayCount(arr));

		count = 0;
		for (auto& e : arr)
		{
			eastl::visit<void>([&](auto){ count++; }, e);
		}

		VERIFY(count == EAArrayCount(arr));
	}

	{
		static bool bVisited = false;

		variant<int, long, string> v = 42;

		struct MyVisitor
		{
			void operator()(int)      { bVisited = true; };
			void operator()(long)     { };
			void operator()(string)   { };
			void operator()(unsigned) { }; // not in variant
		};

		visit(MyVisitor{}, v);
		VERIFY(bVisited);

		bVisited = false;

		visit<void>(MyVisitor{}, v);
		VERIFY(bVisited);
	}

	{
		static bool bVisited = false;

		variant<int, bool, unsigned> v = (int)1;

		struct MyVisitor
		{
			bool& operator()(int) { return bVisited; }
			bool& operator()(bool) { return bVisited; }
			bool& operator()(unsigned) { return bVisited; }
		};

		bool& ret = visit(MyVisitor{}, v);
		ret = true;
		VERIFY(bVisited);

		bVisited = false;
		bool& ret2 = visit<bool&>(MyVisitor{}, v);
		ret2 = true;
		VERIFY(bVisited);
	}

	{
		variant<int, bool, unsigned> v = (int)1;

		struct MyVisitor
		{
			void operator()(int& i) { i = 2; }
			void operator()(bool&) {}
			void operator()(unsigned&) {}
		};

		visit(MyVisitor{}, v);
		EATEST_VERIFY(get<0>(v) == (int)2);

		v = (int)1;
		visit<void>(MyVisitor{}, v);
		EATEST_VERIFY(get<0>(v) == (int)2);
	}

	{
		static bool bVisited = false;

		variant<int, bool, unsigned> v =(int)1;

		struct MyVisitor
		{
			void operator()(const int&) { bVisited = true; }
			void operator()(const bool&) {}
			void operator()(const unsigned&) {}
		};

		visit(MyVisitor{}, v);
		EATEST_VERIFY(bVisited);

		bVisited = false;
		visit<void>(MyVisitor{}, v);
		EATEST_VERIFY(bVisited);
	}

	{
		static bool bVisited = false;

		const variant<int, bool, unsigned> v =(int)1;

		struct MyVisitor
		{
			void operator()(const int&) { bVisited = true; }
			void operator()(const bool&) {}
			void operator()(const unsigned&) {}
		};

		visit(MyVisitor{}, v);
		EATEST_VERIFY(bVisited);

		bVisited = false;
		visit<void>(MyVisitor{}, v);
		EATEST_VERIFY(bVisited);
	}

	{
		static bool bVisited = false;

		struct MyVisitor
		{
			void operator()(int&&) { bVisited = true; }
			void operator()(bool&&) {}
			void operator()(unsigned&&) {}
		};

		visit(MyVisitor{}, variant<int, bool, unsigned>{(int)1});
		EATEST_VERIFY(bVisited);

		visit<void>(MyVisitor{}, variant<int, bool, unsigned>{(int)1});
		EATEST_VERIFY(bVisited);
	}

	{
		static bool bVisited = false;

		variant<int, bool, unsigned> v = (int)1;

		struct MyVisitor
		{
			bool&& operator()(int) { return eastl::move(bVisited); }
			bool&& operator()(bool) { return eastl::move(bVisited); }
			bool&& operator()(unsigned) { return eastl::move(bVisited); }
		};

		MyVisitor visitor; // A named visitor: GCC 13 takes a temporary one for a dangling reference.
		bool&& ret = visit(visitor, v);
		ret = true;
		VERIFY(bVisited);

		bVisited = false;
		bool&& ret2 = visit<bool&&>(visitor, v);
		ret2 = true;
		VERIFY(bVisited);
	}

	{
		variant<int, bool, unsigned> v = (int)1;

		TestVariantVisitNoInline(v);
		v = (bool)true;
		TestVariantVisitNoInline(v);
		v = (int)3;
		TestVariantVisitNoInline(v);
	}

	{
		variant<int, bool> v0 = (int)1;
		variant<int, bool> v1 = (bool)true;

		TestVariantVisit2NoInline(v0, v1);
		v0 = (bool)false;
		TestVariantVisit2NoInline(v0, v1);
		v1 = (int)2;
		TestVariantVisit2NoInline(v0, v1);
	}

	{
		variant<int, bool> v0 = (int)1;
		variant<int, bool> v1 = (int)2;
		variant<int, bool> v2 = (int)3;

		TestVariantVisit3tNoInline(v0, v1, v2);
		v2 = (bool)false;
		TestVariantVisit3tNoInline(v0, v1, v2);
		v0 = (bool)true;
		TestVariantVisit3tNoInline(v0, v1, v2);
	}

	{
		static bool bVisited = false;

		variant<int, string> i = 42;
		variant<int, string> s = "hello";

		struct MultipleVisitor
		{
			MultipleVisitor& operator()(int, int)       { return *this; }
			MultipleVisitor& operator()(int, string)    { bVisited = true; return *this; }
			MultipleVisitor& operator()(string, int)    { return *this; }
			MultipleVisitor& operator()(string, string) { return *this; }
		};

		MultipleVisitor& ret = visit(MultipleVisitor{}, i, s);
		EA_UNUSED(ret);
		VERIFY(bVisited);

		MultipleVisitor& ret2 = visit<MultipleVisitor&>(MultipleVisitor{}, i, s);
		EA_UNUSED(ret2);
		VERIFY(bVisited);
	}

	{
		bool bVisited = false;

		variant<int, bool> v0 = 0;
		variant<int, bool> v1 = 1;

		struct MultipleVisitor
		{
			MultipleVisitor() = delete;
			MultipleVisitor(bool& visited) : mVisited(visited) {};

			void operator()(int, int) { mVisited = true; }
			void operator()(int, bool) {}
			void operator()(bool, int) {}
			void operator()(bool, bool) {}

			bool& mVisited;
		};

		visit(MultipleVisitor(bVisited), v0, v1);
		EATEST_VERIFY(bVisited);

		bVisited = false;
		visit<void>(MultipleVisitor(bVisited), v0, v1);
		EATEST_VERIFY(bVisited);
	}

	{
		variant<int, string> v = 42;

		struct ModifyingVisitor
		{
			void operator()(int &i) { i += 1; }
			void operator()(string &s) { s += "hello"; }
		};

		visit(ModifyingVisitor{}, v);
		VERIFY(get<0>(v) == 43);
	}

	{
		variant<int, string> v = 42;

		struct ReturningVisitor
		{
			int operator()(int i) {return i;}
			int operator()(string /*s*/) {return 0;}
		};

		VERIFY(visit(ReturningVisitor{}, v) == 42);
	}

	return nErrorCount;
}

int TestVariantVisitorReturn()
{
	int nErrorCount = 0;

	{
		static bool bVisited = false;

		eastl::variant<int, bool> v = (int)1;

		struct MyVisitor
		{
			bool operator()(int) { bVisited = true; return true; }
			bool operator()(bool) { return false; }
		};

		eastl::visit(MyVisitor{}, v);
		EATEST_VERIFY(bVisited);
		bVisited = false;
		eastl::visit<void>(MyVisitor{}, v); // using the C++20 overload with explicit return type
		EATEST_VERIFY(bVisited);
	}

	{
		static bool bVisited = false;

		eastl::variant<int, bool> v = (int)1;

		struct MyVisitor
		{
			bool operator()(int) { bVisited = true; return true; }
			bool operator()(bool) { return false; }
		};

		eastl::visit(MyVisitor{}, v);
		EATEST_VERIFY(bVisited);
		bVisited = false;
		eastl::visit<const void>(MyVisitor{}, v);
		EATEST_VERIFY(bVisited);
	}

	{
		static bool bVisited = false;

		eastl::variant<int, bool> v = (int)1;

		struct MyVisitor
		{
			bool operator()(int) { bVisited = true; return true; }
			bool operator()(bool) { return false; }
		};

		eastl::visit(MyVisitor{}, v);
		EATEST_VERIFY(bVisited);
		bVisited = false;
		eastl::visit<void>(MyVisitor{}, v);
		EATEST_VERIFY(bVisited);
	}

	{
		static bool bVisited = false;

		eastl::variant<int, bool> v = (int)1;

		struct MyVisitor
		{
			bool operator()(int) { bVisited = true; return true; }
			bool operator()(bool) { return false; }
		};

		eastl::visit(MyVisitor{}, v);
		EATEST_VERIFY(bVisited);
		bVisited = false;
		eastl::visit<const void>(MyVisitor{}, v);
		EATEST_VERIFY(bVisited);
	}

	{
		static bool bVisited = false;

		eastl::variant<int, bool> v = (int)1;

		struct MyVisitor
		{
			bool operator()(int) { bVisited = true; return true; }
			bool operator()(bool) { return false; }
		};

		bool ret = eastl::visit(MyVisitor{}, v);
		EATEST_VERIFY(bVisited);
		EATEST_VERIFY(ret);
		bVisited = false;
		int int_ret = eastl::visit<int>(MyVisitor{}, v);
		EATEST_VERIFY(bVisited);
		EATEST_VERIFY(int_ret);
	}

	{
		static bool bVisited = false;

		struct A {};
		struct B : public A {};
		struct C : public A {};

		eastl::variant<int, bool> v = (int)1;

		struct MyVisitor
		{
			B operator()(int) { bVisited = true; return B{}; }
			C operator()(bool) { return C{}; }
		};

		// ambiguity requires specifying the visit return type:
		A ret = eastl::visit<A>(MyVisitor{}, v);
		EA_UNUSED(ret);
		EATEST_VERIFY(bVisited);
	}

	{
		static bool bVisited = false;

		eastl::variant<int, bool> v = (int)1;

		struct MyVisitor
		{
			MyVisitor operator()(int) { bVisited = true; return MyVisitor{}; }
			MyVisitor operator()(bool) { return MyVisitor{}; }
		};

		// specifying the return type with visit<MyVisitor>() would result in overload ambiguity. could be either:
		// visit<MyVisitor, variant<int, bool>>()					[ie. Visitor, Variants...]
		// visit<MyVisitor, MyVisitor, variant<int, bool>>()		[ie. Return, Visitor, Variants...]
		// calling without explicit template parameters uses the first overload.
		MyVisitor ret = eastl::visit(MyVisitor{}, v);
		EA_UNUSED(ret);
		EATEST_VERIFY(bVisited);
	}

	return nErrorCount;
}

int TestVariantVisitBase()
{
	int nErrorCount = 0;

	struct Base { virtual ~Base() = default; };
	struct Derived : public Base {};

	struct MyVisitor
	{
		int operator()(const Base&) { return 1; }
		int operator()(int) { return 2; }
		int operator()(const eastl::string&) { return 3; }
	};

	eastl::variant<Derived, int, eastl::string> v;

	v.emplace<Derived>();
	EATEST_VERIFY(eastl::visit(MyVisitor{}, v) == 1);

	v.emplace<int>();
	EATEST_VERIFY(eastl::visit(MyVisitor{}, v) == 2);

	v.emplace<eastl::string>("my string");
	EATEST_VERIFY(eastl::visit(MyVisitor{}, v) == 3);

	return nErrorCount;
}

int TestVariantAssignment()
{
	using namespace eastl;
	int nErrorCount = 0;

	{
		variant<int, TestObject> v = TestObject(1337);
		VERIFY(get<TestObject>(v).mX == 1337);
		TestObject::Reset();

		v.operator=(42);                         // ensure assignment-operator is called
		VERIFY(TestObject::sTODtorCount == 1);   // verify TestObject dtor is called.
		VERIFY(get<int>(v) == 42);
		TestObject::Reset();
	}

	{
		variant<int, ImplicitlyConvertible> v(ImplicitlyConvertible{});
		v = ImplicitlyConvertible::implicit; // converting assignment; calls ImplicitlyConvertible move assignment
		VERIFY(v.index() == 1);
		VERIFY(ImplicitlyConvertible::sDefaultCtorCount == 1);
		VERIFY(ImplicitlyConvertible::sConvertCtorCount == 1);
		VERIFY(ImplicitlyConvertible::sCopyAssignCount == 0);
#if EA_IS_ENABLED(EA_DEPRECATIONS_FOR_2025_OCT) // This test fails in previous EASTL versions.
		VERIFY(ImplicitlyConvertible::sMoveAssignCount == 1);
#endif
		ImplicitlyConvertible::Reset();
	}

	{
		variant<int, ImplicitlyConvertible> v(0); // starts as an int
		v = ImplicitlyConvertible::implicit; // converting assignment; calls ImplicitlyConvertible converting constructor
		VERIFY(v.index() == 1);
		VERIFY(ImplicitlyConvertible::sDefaultCtorCount == 0);
		VERIFY(ImplicitlyConvertible::sConvertCtorCount == 1);
		VERIFY(ImplicitlyConvertible::sCopyAssignCount == 0); // should be emplaced
		VERIFY(ImplicitlyConvertible::sMoveAssignCount == 0); // should be emplaced
		ImplicitlyConvertible::Reset();
	}

	return nErrorCount;
}


int TestVariantMoveOnly()
{
	using namespace eastl;
	int nErrorCount = 0;

	{
		variant<int, MoveOnlyType> v = MoveOnlyType(1337);
		VERIFY(get<MoveOnlyType>(v).mVal == 1337);
	}

	{
		// Moving a variant moves its alternative, also when the alternative's move constructor may throw.
		struct Counted
		{
			Counted(int* pMoves, int* pCopies) : mpMoves(pMoves), mpCopies(pCopies) {}
			Counted(const Counted& x) : mpMoves(x.mpMoves), mpCopies(x.mpCopies) { ++*mpCopies; }
			Counted(Counted&& x) : mpMoves(x.mpMoves), mpCopies(x.mpCopies) { ++*mpMoves; }
			Counted& operator=(const Counted&) = default;
			Counted& operator=(Counted&&) = default;
			int* mpMoves;
			int* mpCopies;
		};

		int moves = 0, copies = 0;
		variant<Counted> v(in_place_index<0>, &moves, &copies);
		variant<Counted> v2(eastl::move(v));
		VERIFY(moves == 1 && copies == 0);
	}

	return nErrorCount;
}


//compilation test related to PR #315: converting constructor and assignment operator compilation error
void TestCompilation(const double e) { eastl::variant<double> v{e}; }



int TestVariantUserRegressionCopyMoveAssignmentOperatorLeak()
{
	using namespace eastl;
	int nErrorCount = 0;

	{
		{
			eastl::variant<TestObject> v = TestObject(1337);
			VERIFY(eastl::get<TestObject>(v).mX == 1337);
			eastl::variant<TestObject> v2 = TestObject(1338);
			VERIFY(eastl::get<TestObject>(v2).mX == 1338);
			v.operator=(v2);
			VERIFY(eastl::get<TestObject>(v).mX == 1338);
			VERIFY(eastl::get<TestObject>(v2).mX == 1338);
#if EA_IS_ENABLED(EA_DEPRECATIONS_FOR_2025_OCT) // This test fails in previous EASTL versions.
			VERIFY(TestObject::sTOCopyAssignCount == 1);
#endif
		}
		VERIFY(TestObject::IsClear());
		TestObject::Reset();
	}
	{
		{
			eastl::variant<TestObject> v = TestObject(1337);
			VERIFY(eastl::get<TestObject>(v).mX == 1337);
			eastl::variant<TestObject> v2 = TestObject(1338);
			VERIFY(eastl::get<TestObject>(v2).mX == 1338);
			v.operator=(eastl::move(v2));
			VERIFY(eastl::get<TestObject>(v).mX == 1338);
		}
		VERIFY(TestObject::IsClear());
		TestObject::Reset();
	}
	{
		{
			eastl::variant<TestObject> v = TestObject(1337);
			VERIFY(eastl::get<TestObject>(v).mX == 1337);
			v = {};
			VERIFY(eastl::get<TestObject>(v).mX == 0);
		}
		VERIFY(TestObject::IsClear());
		TestObject::Reset();
	}

	return nErrorCount;
}

int TestVariantRelationalOperators()
{
	int nErrorCount = 0;

	using VariantNoThrow = eastl::variant<int, bool, float>;

	// Equality
	{
		{
			VariantNoThrow v1{ (int)1 };
			VariantNoThrow v2{ true };

			EATEST_VERIFY((v1 == v2) == false);
		}

		{
			VariantNoThrow v1{ (int)1 };
			VariantNoThrow v2{ (int)1 };

			EATEST_VERIFY((v1 == v2) == true);
		}

		{
			VariantNoThrow v1{ (int)1 };
			VariantNoThrow v2{ (int)0 };

			EATEST_VERIFY((v1 == v2) == false);
		}
	}

	// Inequality
	{
		{
			VariantNoThrow v1{ (int)1 };
			VariantNoThrow v2{ true };

			EATEST_VERIFY((v1 != v2) == true);
		}

		{
			VariantNoThrow v1{ (int)1 };
			VariantNoThrow v2{ (int)1 };

			EATEST_VERIFY((v1 != v2) == false);
		}

		{
			VariantNoThrow v1{ (int)1 };
			VariantNoThrow v2{ (int)0 };

			EATEST_VERIFY((v1 != v2) == true);
		}
	}

	// Less Than
	{
		{
			VariantNoThrow v1{ (int)1 };
			VariantNoThrow v2{ true };

			EATEST_VERIFY((v1 < v2) == true);
		}

		{
			VariantNoThrow v1{ true };
			VariantNoThrow v2{ (int)1 };

			EATEST_VERIFY((v1 < v2) == false);
		}

		{
			VariantNoThrow v1{ (int)1 };
			VariantNoThrow v2{ (int)1 };

			EATEST_VERIFY((v1 < v2) == false);
		}

		{
			VariantNoThrow v1{ (int)0 };
			VariantNoThrow v2{ (int)1 };

			EATEST_VERIFY((v1 < v2) == true);
		}
	}

	// Greater Than
	{
		{
			VariantNoThrow v1{ (int)1 };
			VariantNoThrow v2{ true };

			EATEST_VERIFY((v1 > v2) == false);
		}

		{
			VariantNoThrow v1{ true };
			VariantNoThrow v2{ (int)1 };

			EATEST_VERIFY((v1 > v2) == true);
		}

		{
			VariantNoThrow v1{ (int)1 };
			VariantNoThrow v2{ (int)1 };

			EATEST_VERIFY((v1 > v2) == false);
		}

		{
			VariantNoThrow v1{ (int)1 };
			VariantNoThrow v2{ (int)0 };

			EATEST_VERIFY((v1 > v2) == true);
		}
	}

	// Less Equal
	{
		{
			VariantNoThrow v1{ (int)1 };
			VariantNoThrow v2{ true };

			EATEST_VERIFY((v1 <= v2) == true);
		}

		{
			VariantNoThrow v1{ true };
			VariantNoThrow v2{ (int)1 };

			EATEST_VERIFY((v1 <= v2) == false);
		}

		{
			VariantNoThrow v1{ (int)1 };
			VariantNoThrow v2{ (int)1 };

			EATEST_VERIFY((v1 <= v2) == true);
		}

		{
			VariantNoThrow v1{ (int)0 };
			VariantNoThrow v2{ (int)1 };

			EATEST_VERIFY((v1 <= v2) == true);
		}

		{
			VariantNoThrow v1{ (int)1 };
			VariantNoThrow v2{ (int)0 };

			EATEST_VERIFY((v1 <= v2) == false);
		}
	}

	// Greater Equal
	{
		{
			VariantNoThrow v1{ (int)1 };
			VariantNoThrow v2{ true };

			EATEST_VERIFY((v1 >= v2) == false);
		}

		{
			VariantNoThrow v1{ true };
			VariantNoThrow v2{ (int)1 };

			EATEST_VERIFY((v1 >= v2) == true);
		}

		{
			VariantNoThrow v1{ (int)1 };
			VariantNoThrow v2{ (int)1 };

			EATEST_VERIFY((v1 >= v2) == true);
		}

		{
			VariantNoThrow v1{ (int)0 };
			VariantNoThrow v2{ (int)1 };

			EATEST_VERIFY((v1 >= v2) == false);
		}

		{
			VariantNoThrow v1{ (int)1 };
			VariantNoThrow v2{ (int)0 };

			EATEST_VERIFY((v1 >= v2) == true);
		}
	}

#if EASTL_EXCEPTIONS_ENABLED

	using VariantThrow = eastl::variant<int, bool, float>;

	auto make_variant_valueless = [](VariantThrow& v)
								  {
									  try
									  {
										  v.emplace<0>(valueless_struct<int>{});
									  }
									  catch(const typename valueless_struct<int>::exception_tag &)
									  {
									  }
								  };

	// Equality
	{
		{
			VariantThrow v0{ (int)0 };
			VariantThrow v1{ (int)1 };

			make_variant_valueless(v0);
			make_variant_valueless(v1);

			EATEST_VERIFY((v0 == v1) == true);
		}
	}

	// Inequality
	{
		{
			VariantThrow v0{ (int)0 };
			VariantThrow v1{ (int)1 };

			make_variant_valueless(v0);
			make_variant_valueless(v1);

			EATEST_VERIFY((v0 != v1) == false);
		}
	}

	// Less Than
	{
		{
			VariantThrow v0{ (int)0 };
			VariantThrow v1{ (int)1 };

			make_variant_valueless(v0);

			EATEST_VERIFY((v0 < v1) == true);
		}

		{
			VariantThrow v0{ (int)0 };
			VariantThrow v1{ (int)1 };

			make_variant_valueless(v1);

			EATEST_VERIFY((v0 < v1) == false);
		}
	}

	// Greater Than
	{
		{
			VariantThrow v0{ (int)1 };
			VariantThrow v1{ (int)0 };

			make_variant_valueless(v0);

			EATEST_VERIFY((v0 > v1) == false);
		}

		{
			VariantThrow v0{ (int)1 };
			VariantThrow v1{ (int)0 };

			make_variant_valueless(v1);

			EATEST_VERIFY((v0 > v1) == true);
		}
	}

	// Less Equal
	{
		{
			VariantThrow v0{ (int)1 };
			VariantThrow v1{ (int)1 };

			make_variant_valueless(v0);

			EATEST_VERIFY((v0 <= v1) == true);
		}

		{
			VariantThrow v0{ (int)1 };
			VariantThrow v1{ (int)0 };

			make_variant_valueless(v1);

			EATEST_VERIFY((v0 <= v1) == false);
		}
	}

	// Greater Equal
	{
		{
			VariantThrow v0{ (int)1 };
			VariantThrow v1{ (int)1 };

			make_variant_valueless(v0);

			EATEST_VERIFY((v0 >= v1) == false);
		}

		{
			VariantThrow v0{ (int)1 };
			VariantThrow v1{ (int)0 };

			make_variant_valueless(v1);

			EATEST_VERIFY((v0 >= v1) == true);
		}
	}

	// get()
	{
		VariantThrow v1{ (int)1 };
		EATEST_VERIFY_THROW(eastl::get<bool>(v1));

		VariantThrow v2{ (int)1 };
		EATEST_VERIFY_THROW(eastl::get<1>(v2));
	}

#endif

	return nErrorCount;
}


int TestVariantUserRegressionIncompleteType()
{
	using namespace eastl;
	int nErrorCount = 0;

	{
		struct B;

		struct A
		{
			vector<variant<B>> v;
		};

		struct B
		{
			vector<variant<A>> v;
		};
	}

	return nErrorCount;
}

#define EASTL_TEST_BIG_VARIANT_RELATIONAL_OPS(Type, VarName)			\
	bool operator==(const Type & rhs) const { return VarName == rhs.VarName; } \
	bool operator!=(const Type & rhs) const { return VarName != rhs.VarName; } \
	bool operator<(const Type & rhs) const { return VarName < rhs.VarName; } \
	bool operator>(const Type & rhs) const { return VarName > rhs.VarName; } \
	bool operator<=(const Type & rhs) const { return VarName <= rhs.VarName; } \
	bool operator>=(const Type & rhs) const { return VarName >= rhs.VarName; }

int TestBigVariantComparison()
{
	int nErrorCount = 0;

	struct A;
	struct B;
	struct C;
	struct D;
	struct E;
	struct F;
	struct G;
	struct H;
	struct I;
	struct J;
	struct K;
	struct L;
	struct M;
	struct N;
	struct O;
	struct P;
	struct Q;
	struct R;
	struct S;
	struct T;
	struct U;
	struct V;
	struct W;
	struct X;
	struct Y;
	struct Z;

	using BigVariant = eastl::variant<A, B, C, D, E, F, G, H, I, J, K, L, M, N,
									  O, P, Q, R, S, T, U, V, W, X, Y, Z>;

	struct A { int a; EASTL_TEST_BIG_VARIANT_RELATIONAL_OPS(A, a) };
	struct B { int b; EASTL_TEST_BIG_VARIANT_RELATIONAL_OPS(B, b) };
	struct C { int c; EASTL_TEST_BIG_VARIANT_RELATIONAL_OPS(C, c) };
	struct D { int d; EASTL_TEST_BIG_VARIANT_RELATIONAL_OPS(D, d) };
	struct E { int e; EASTL_TEST_BIG_VARIANT_RELATIONAL_OPS(E, e) };
	struct F { int f; EASTL_TEST_BIG_VARIANT_RELATIONAL_OPS(F, f) };
	struct G { int g; EASTL_TEST_BIG_VARIANT_RELATIONAL_OPS(G, g) };
	struct H { int h; EASTL_TEST_BIG_VARIANT_RELATIONAL_OPS(H, h) };
	struct I { int i; EASTL_TEST_BIG_VARIANT_RELATIONAL_OPS(I, i) };
	struct J { int j; EASTL_TEST_BIG_VARIANT_RELATIONAL_OPS(J, j) };
	struct K { int k; EASTL_TEST_BIG_VARIANT_RELATIONAL_OPS(K, k) };
	struct L { int l; EASTL_TEST_BIG_VARIANT_RELATIONAL_OPS(L, l) };
	struct M { int m; EASTL_TEST_BIG_VARIANT_RELATIONAL_OPS(M, m) };
	struct N { int n; EASTL_TEST_BIG_VARIANT_RELATIONAL_OPS(N, n) };
	struct O { int o; EASTL_TEST_BIG_VARIANT_RELATIONAL_OPS(O, o) };
	struct P { int p; EASTL_TEST_BIG_VARIANT_RELATIONAL_OPS(P, p) };
	struct Q { int q; EASTL_TEST_BIG_VARIANT_RELATIONAL_OPS(Q, q) };
	struct R { int r; EASTL_TEST_BIG_VARIANT_RELATIONAL_OPS(R, r) };
	struct S { int s; EASTL_TEST_BIG_VARIANT_RELATIONAL_OPS(S, s) };
	struct T { int t; EASTL_TEST_BIG_VARIANT_RELATIONAL_OPS(T, t) };
	struct U { int u; EASTL_TEST_BIG_VARIANT_RELATIONAL_OPS(U, u) };
	struct V { int v; EASTL_TEST_BIG_VARIANT_RELATIONAL_OPS(V, v) };
	struct W { int w; EASTL_TEST_BIG_VARIANT_RELATIONAL_OPS(W, w) };
	struct X { int x; EASTL_TEST_BIG_VARIANT_RELATIONAL_OPS(X, x) };
	struct Y { int y; EASTL_TEST_BIG_VARIANT_RELATIONAL_OPS(Y, y) };
	struct Z { int z; EASTL_TEST_BIG_VARIANT_RELATIONAL_OPS(Z, z) };

	{
		BigVariant v0{ A{0} };
		BigVariant v1{ A{1} };

		VERIFY(v0 != v1);
	}

	{
		BigVariant v0{ A{0} };
		BigVariant v1{ A{1} };

		VERIFY(v0 < v1);
	}

	{
		BigVariant v0{ A{0} };
		BigVariant v1{ A{0} };

		VERIFY(v0 == v1);
	}

	{
		BigVariant v0{ A{1} };
		BigVariant v1{ A{0} };

		VERIFY(v0 > v1);
	}

	{
		BigVariant v0{ A{0} };
		BigVariant v1{ A{1} };

		VERIFY(v0 <= v1);
	}

	{
		BigVariant v0{ A{0} };
		BigVariant v1{ A{0} };

		VERIFY(v0 <= v1);
	}

	{
		BigVariant v0{ A{0} };
		BigVariant v1{ A{0} };

		VERIFY(v0 >= v1);
	}

	{
		BigVariant v0{ A{1} };
		BigVariant v1{ A{0} };

		VERIFY(v0 >= v1);
	}

	{
		BigVariant v0{ A{0} };
		BigVariant v1{ B{0} };

		VERIFY(v0 != v1);
	}

	{
		BigVariant v0{ A{0} };
		BigVariant v1{ B{0} };

		VERIFY(v0 < v1);
	}

	{
		BigVariant v0{ A{0} };
		BigVariant v1{ B{0} };

		VERIFY(v1 > v0);
	}

	return nErrorCount;
}

int TestVariantGeneratingComparisonOverloads();

// test special member functions are enabled/disabled based on the contained types.
int TestSpecialMembersDisabled()
{
	int nErrorCount = 0;

	using namespace eastl;

	// test copy construction
	// copy constructor is not enabled unless Ts are copy constructible.
	// copy constructor is trivial if Ts are trivially copy constructible.
	{
#if EA_IS_ENABLED(EA_DEPRECATIONS_FOR_2025_APRIL)
		static_assert(!is_copy_constructible_v<variant<NoCopyMove>>, "!copy constructible");
		static_assert(!is_copy_constructible_v<variant<MoveOnlyType>>, "!copy constructible");
		static_assert(!is_copy_constructible_v<variant<MoveOnlyTypeDefaultCtor>>, "!copy constructible");
#endif

		static_assert(is_copy_constructible_v<variant<NonTriviallyCopyable>>, "copy constructible");
		static_assert(!is_trivially_copy_constructible_v<variant<NonTriviallyCopyable>>, "!trivially copy constructible");
		static_assert(is_copy_constructible_v<variant<NonTriviallyCopyable, NonTriviallyCopyable>>, "copy constructible");
		static_assert(!is_trivially_copy_constructible_v<variant<NonTriviallyCopyable, NonTriviallyCopyable>>, "!trivially copy constructible");

#if EA_IS_ENABLED(EA_DEPRECATIONS_FOR_2025_APRIL)
		static_assert(is_trivially_copy_constructible_v<variant<TriviallyCopyableWithCopy>>, "trivially copy constructible");
		static_assert(is_trivially_copy_constructible_v<variant<TriviallyCopyableWithCopy, TriviallyCopyableWithCopy>>, "trivially copy constructible");
		static_assert(is_trivially_copy_constructible_v<variant<TriviallyCopyableWithCopyCtor>>, "trivially copy constructible");
		static_assert(is_trivially_copy_constructible_v<variant<TriviallyCopyableWithCopyCtor, TriviallyCopyableWithCopyCtor>>, "trivially copy constructible");

		// trivially copy constructible types, but with a copy constructor deleted
		static_assert(!is_copy_constructible_v<variant<TriviallyCopyableWithMove>>, "!copy constructible");
		static_assert(!is_copy_constructible_v<variant<TriviallyCopyableWithCopyAssign>>, "!copy constructible");
		static_assert(!is_copy_constructible_v<variant<TriviallyCopyableWithMoveCtor>>, "!copy constructible");
		static_assert(!is_copy_constructible_v<variant<TriviallyCopyableWithMoveAssign>>, "!copy constructible");
#endif
	}

	// test move construction
	// copy constructor is not enabled unless Ts are *nothrow* move constructible.
	// move constructor is trivial if Ts are trivially move constructible.
	{
#if EA_IS_ENABLED(EA_DEPRECATIONS_FOR_2025_APRIL)
		static_assert(!is_move_constructible_v<variant<NoCopyMove>>, "!move constructible");
#endif

		static_assert(is_move_constructible_v<variant<MoveOnlyType>>, "move constructible");
		static_assert(!is_trivially_move_constructible_v<variant<MoveOnlyType>>, "!trivially move constructible");
		static_assert(is_move_constructible_v<variant<MoveOnlyTypeDefaultCtor>>, "move constructible");
		static_assert(!is_trivially_move_constructible_v<variant<MoveOnlyTypeDefaultCtor>>, "!trivially move constructible");

		static_assert(is_move_constructible_v<variant<NonTriviallyCopyable>>, "move constructible");
		static_assert(!is_trivially_move_constructible_v<variant<NonTriviallyCopyable>>, "!trivially move constructible");
		static_assert(is_move_constructible_v<variant<NonTriviallyCopyable, NonTriviallyCopyable>>, "move constructible");
		static_assert(!is_trivially_move_constructible_v<variant<NonTriviallyCopyable, NonTriviallyCopyable>>, "!trivially move constructible");

#if EA_IS_ENABLED(EA_DEPRECATIONS_FOR_2025_APRIL)
		static_assert(is_trivially_move_constructible_v<variant<TriviallyCopyableWithMove>>, "trivially move constructible");
		static_assert(is_trivially_move_constructible_v<variant<TriviallyCopyableWithMove, TriviallyCopyableWithMove>>, "trivially move constructible");
		static_assert(is_trivially_move_constructible_v<variant<TriviallyCopyableWithMoveCtor>>, "trivially move constructible");
		static_assert(is_trivially_move_constructible_v<variant<TriviallyCopyableWithMoveCtor, TriviallyCopyableWithMoveCtor>>, "trivially move constructible");

		// trivially move constructible types, but with a move constructor deleted
		static_assert(!is_move_constructible_v<variant<TriviallyCopyableWithCopyAssign>>, "!move constructible");
		static_assert(!is_move_constructible_v<variant<TriviallyCopyableWithMoveAssign>>, "!move constructible");

		// move constructor is deleted, but type trait passes because copy constructor exists
		static_assert(is_trivially_copy_constructible_v<variant<TriviallyCopyableWithCopy>>, "trivially copy constructible");
		static_assert(is_trivially_move_constructible_v<variant<TriviallyCopyableWithCopy>>, "trivially move constructible");
		static_assert(is_trivially_copy_constructible_v<variant<TriviallyCopyableWithCopyCtor>>, "trivially copy constructible");
		static_assert(is_trivially_move_constructible_v<variant<TriviallyCopyableWithCopyCtor>>, "trivially move constructible");
#endif
	}

	// test copy assignment
	// copy assignment is not enabled unless Ts are both copy constructible and assignable.
	{
#if EA_IS_ENABLED(EA_DEPRECATIONS_FOR_2025_APRIL)
		static_assert(!is_copy_assignable_v<variant<NoCopyMove>>, "!copy assignable");
		static_assert(!is_copy_assignable_v<variant<MoveOnlyType>>, "!copy assignable");
		static_assert(!is_copy_assignable_v<variant<MoveOnlyTypeDefaultCtor>>, "!copy assignable");
#endif

		static_assert(is_copy_assignable_v<variant<NonTriviallyCopyable>>, "copy assignable");
		static_assert(!is_trivially_copy_assignable_v<variant<NonTriviallyCopyable>>, "!trivially copy assignable");
		static_assert(is_copy_assignable_v<variant<NonTriviallyCopyable, NonTriviallyCopyable>>, "copy assignable");
		static_assert(!is_trivially_copy_assignable_v<variant<NonTriviallyCopyable, NonTriviallyCopyable>>, "!trivially copy assignable");

#if EA_IS_ENABLED(EA_DEPRECATIONS_FOR_2025_APRIL)
		static_assert(is_trivially_copy_assignable_v<variant<TriviallyCopyableWithCopy>>, "trivially copy assignable");
		static_assert(is_trivially_copy_assignable_v<variant<TriviallyCopyableWithCopy, TriviallyCopyableWithCopy>>, "trivially copy assignable");

		// types that are missing either a copy constructor or copy assignment.
		static_assert(!is_copy_assignable_v<variant<TriviallyCopyableWithCopyCtor>>, "!copy assignable");
		static_assert(!is_copy_assignable_v<variant<TriviallyCopyableWithCopyAssign>>, "!copy assignable");
		static_assert(!is_copy_assignable_v<variant<TriviallyCopyableWithMove>>, "!copy assignable");
		static_assert(!is_copy_assignable_v<variant<TriviallyCopyableWithMoveCtor>>, "!copy assignable");
		static_assert(!is_copy_assignable_v<variant<TriviallyCopyableWithMoveAssign>>, "!copy assignable");
#endif
	}

	// test move assignment
	// move assignment is not enabled unless Ts are both move constructible and assignable.
	{
#if EA_IS_ENABLED(EA_DEPRECATIONS_FOR_2025_APRIL)
		static_assert(!is_move_assignable_v<variant<NoCopyMove>>, "!move assignable");
#endif

		static_assert(is_move_assignable_v<variant<MoveOnlyType>>, "move assignable");
		static_assert(!is_trivially_move_assignable_v<variant<MoveOnlyType>>, "!trivially move assignable");
		static_assert(is_move_assignable_v<variant<MoveOnlyTypeDefaultCtor>>, "move assignable");
		static_assert(!is_trivially_move_assignable_v<variant<MoveOnlyTypeDefaultCtor>>, "!trivially move assignable");

		static_assert(is_move_assignable_v<variant<NonTriviallyCopyable>>, "move assignable"); // invokes copy assignment. therefore true.
		static_assert(!is_trivially_move_assignable_v<variant<NonTriviallyCopyable>>, "!trivially move assignable");
		static_assert(is_move_assignable_v<variant<NonTriviallyCopyable, NonTriviallyCopyable>>, "move assignable");
		static_assert(!is_trivially_move_assignable_v<variant<NonTriviallyCopyable, NonTriviallyCopyable>>, "!trivially move assignable");

#if EA_IS_ENABLED(EA_DEPRECATIONS_FOR_2025_APRIL)
		static_assert(is_trivially_move_assignable_v<variant<TriviallyCopyableWithCopy>>, "trivially move assignable");
		static_assert(is_trivially_move_assignable_v<variant<TriviallyCopyableWithCopy, TriviallyCopyableWithCopy>>, "trivially move assignable");
		static_assert(is_trivially_move_assignable_v<variant<TriviallyCopyableWithMove>>, "move assignable");
		static_assert(is_trivially_move_assignable_v<variant<TriviallyCopyableWithMove, TriviallyCopyableWithMove>>, "trivially move assignable");
		
		// types that are missing either a move constructor or move assignment.
		static_assert(!is_move_assignable_v<variant<TriviallyCopyableWithCopyCtor>>, "!move assignable");
		static_assert(!is_move_assignable_v<variant<TriviallyCopyableWithCopyAssign>>, "!move assignable");
		static_assert(!is_move_assignable_v<variant<TriviallyCopyableWithMoveCtor>>, "!move assignable");
		static_assert(!is_move_assignable_v<variant<TriviallyCopyableWithMoveAssign>>, "!move assignable");
#endif
	}

	return nErrorCount;
}

namespace
{
	template <typename Source, typename... Types>
	constexpr bool VariantConversionMatchesStd()
	{
		return std::is_constructible_v<eastl::variant<Types...>, Source> ==
		           std::is_constructible_v<std::variant<Types...>, Source> &&
		       std::is_assignable_v<eastl::variant<Types...>&, Source> ==
		           std::is_assignable_v<std::variant<Types...>&, Source>;
	}

	struct VariantRefQualifiedConversion
	{
		operator long() & { return 17; }
		operator int() && { return 23; }
	};

	struct VariantExplicitConversion
	{
		explicit VariantExplicitConversion(int) {}
	};

	struct VariantListOnly
	{
		VariantListOnly() = delete;

		explicit VariantListOnly(std::initializer_list<int>& values) : mSum(0)
		{
			for(int value : values)
				mSum += value;
		}

		int mSum;
	};

	struct VariantDeletedList
	{
		VariantDeletedList() = default;
		VariantDeletedList(std::initializer_list<int>) = delete;
	};

	struct VariantListForwarding
	{
		VariantListForwarding(std::initializer_list<int>& values, int& offset, std::unique_ptr<int>&& payload)
			: mSum(offset), mPayload(std::move(payload))
		{
			for(int value : values)
				mSum += value;
			++offset;
		}

		int mSum;
		std::unique_ptr<int> mPayload;
	};

	struct VariantRvalueList
	{
		VariantRvalueList(std::initializer_list<int>&& values) EA_NOEXCEPT : mSum(0)
		{
			for(int value : values)
				mSum += value;
		}

		int mSum;
	};
}

int TestVariantListValueCategory()
{
	int nErrorCount = 0;
	using List = std::initializer_list<int>;
	using Actual = eastl::variant<int, VariantRvalueList>;
	using Expected = std::variant<int, VariantRvalueList>;

	static_assert(!std::is_constructible_v<VariantRvalueList, List&>, "Require an rvalue list");
	static_assert(VariantConversionMatchesStd<List, int, VariantRvalueList>(), "Rvalue list conversion matches std");

	Actual byType(eastl::in_place_type<VariantRvalueList>, List{ 1, 2 });
	Expected expectedType(std::in_place_type<VariantRvalueList>, List{ 1, 2 });
	EATEST_VERIFY(eastl::get<1>(byType).mSum == std::get<1>(expectedType).mSum);
	Actual byIndex(eastl::in_place_index<1>, List{ 3, 4 });
	Expected expectedIndex(std::in_place_index<1>, List{ 3, 4 });
	EATEST_VERIFY(eastl::get<1>(byIndex).mSum == std::get<1>(expectedIndex).mSum);

	byType.emplace<VariantRvalueList>(List{ 5, 6 });
	expectedType.emplace<VariantRvalueList>(List{ 5, 6 });
	EATEST_VERIFY(eastl::get<1>(byType).mSum == std::get<1>(expectedType).mSum);
	byIndex.emplace<1>(List{ 7, 8 });
	expectedIndex.emplace<1>(List{ 7, 8 });
	EATEST_VERIFY(eastl::get<1>(byIndex).mSum == std::get<1>(expectedIndex).mSum);

	Actual converted(List{ 9, 10 });
	Expected expectedConverted(List{ 9, 10 });
	EATEST_VERIFY(eastl::get<1>(converted).mSum == std::get<1>(expectedConverted).mSum);
	converted = 42;
	expectedConverted = 42;
	converted = List{ 11, 12 };
	expectedConverted = List{ 11, 12 };
	EATEST_VERIFY(converted.index() == expectedConverted.index());
	EATEST_VERIFY(eastl::get<1>(converted).mSum == std::get<1>(expectedConverted).mSum);

	return nErrorCount;
}

int TestVariantListEmplaceForwarding()
{
	int nErrorCount = 0;
	eastl::variant<int, VariantListForwarding> actual;
	std::variant<int, VariantListForwarding> expected;
	int actualOffset = 10;
	int expectedOffset = 10;
	auto actualPayload = std::make_unique<int>(42);
	auto expectedPayload = std::make_unique<int>(42);

	auto& actualValue = actual.emplace<VariantListForwarding>({ 1, 2 }, actualOffset, std::move(actualPayload));
	auto& expectedValue = expected.emplace<VariantListForwarding>({ 1, 2 }, expectedOffset, std::move(expectedPayload));
	EATEST_VERIFY(&actualValue == &eastl::get<1>(actual));
	EATEST_VERIFY(actualValue.mSum == expectedValue.mSum);
	EATEST_VERIFY(*actualValue.mPayload == *expectedValue.mPayload);
	EATEST_VERIFY(actualOffset == expectedOffset);
	EATEST_VERIFY(!actualPayload && !expectedPayload);

	// The index overload must preserve the same lvalue and move-only arguments.
	auto& indexedValue = actual.emplace<1>({ 3, 4 }, actualOffset, std::make_unique<int>(99));
	auto& expectedIndexed = expected.emplace<1>({ 3, 4 }, expectedOffset, std::make_unique<int>(99));
	EATEST_VERIFY(&indexedValue == &eastl::get<1>(actual));
	EATEST_VERIFY(indexedValue.mSum == expectedIndexed.mSum);
	EATEST_VERIFY(*indexedValue.mPayload == *expectedIndexed.mPayload);
	EATEST_VERIFY(actualOffset == expectedOffset);

	return nErrorCount;
}

int TestVariantInPlaceConstraints()
{
	int nErrorCount = 0;
	using List = std::initializer_list<int>;
	using Actual = eastl::variant<int, VariantListOnly, VariantDeletedList>;
	using Expected = std::variant<int, VariantListOnly, VariantDeletedList>;

	static_assert(!std::is_constructible_v<Actual, eastl::in_place_index_t<3>>, "Reject an out-of-range index");
	static_assert(!std::is_constructible_v<Expected, std::in_place_index_t<3>>, "Std rejects an out-of-range index");
	static_assert(!std::is_constructible_v<Actual, eastl::in_place_index_t<size_t(-1)>, List>, "Reject a large index with a list");
	static_assert(!std::is_constructible_v<Expected, std::in_place_index_t<size_t(-1)>, List>, "Std rejects a large index with a list");
	static_assert(std::is_constructible_v<Actual, eastl::in_place_index_t<1>, List>, "Include the list in the index constraint");
	static_assert(std::is_constructible_v<Expected, std::in_place_index_t<1>, List>, "Std accepts a list-only alternative");
	static_assert(std::is_constructible_v<Actual, eastl::in_place_type_t<VariantListOnly>, List>, "Include the list in the type constraint");
	static_assert(std::is_constructible_v<Expected, std::in_place_type_t<VariantListOnly>, List>, "Std accepts a list-only type");
	static_assert(!std::is_constructible_v<Actual, eastl::in_place_index_t<2>, List>, "Reject a deleted list constructor by index");
	static_assert(!std::is_constructible_v<Expected, std::in_place_index_t<2>, List>, "Std rejects a deleted list constructor by index");
	static_assert(!std::is_constructible_v<Actual, eastl::in_place_type_t<VariantDeletedList>, List>, "Reject a deleted list constructor by type");
	static_assert(!std::is_constructible_v<Expected, std::in_place_type_t<VariantDeletedList>, List>, "Std rejects a deleted list constructor by type");
	static_assert(!std::is_constructible_v<Actual, eastl::in_place_type_t<long>, int>, "Reject absent types");
	static_assert(!std::is_constructible_v<eastl::variant<int, int>, eastl::in_place_type_t<int>, int>, "Reject duplicate types");
	static_assert(std::is_constructible_v<eastl::variant<int, int>, eastl::in_place_index_t<1>, int>, "Index construction permits duplicate types");

	Actual byIndex(eastl::in_place_index<1>, { 1, 2, 3 });
	Expected expectedIndex(std::in_place_index<1>, { 1, 2, 3 });
	EATEST_VERIFY(byIndex.index() == expectedIndex.index());
	EATEST_VERIFY(eastl::get<1>(byIndex).mSum == std::get<1>(expectedIndex).mSum);
	Actual byType(eastl::in_place_type<VariantListOnly>, { 4, 5 });
	Expected expectedType(std::in_place_type<VariantListOnly>, { 4, 5 });
	EATEST_VERIFY(byType.index() == expectedType.index());
	EATEST_VERIFY(eastl::get<1>(byType).mSum == std::get<1>(expectedType).mSum);

	return nErrorCount;
}

int TestVariantConvertingConstraints()
{
	int nErrorCount = 0;

	static_assert(!std::is_constructible_v<eastl::variant<float>, int>, "Reject narrowing construction");
	static_assert(!std::is_assignable_v<eastl::variant<float>&, int>, "Reject narrowing assignment");
	static_assert(!std::is_constructible_v<eastl::variant<bool>, const char*>, "Reject pointer to bool");
	static_assert(!std::is_constructible_v<eastl::variant<int, int>, int>, "Duplicate alternatives are ambiguous");
	static_assert(!std::is_assignable_v<eastl::variant<int, int>&, int>, "Duplicate assignment is ambiguous");
	static_assert(VariantConversionMatchesStd<int, float>(), "Narrowing participation matches std");
	static_assert(VariantConversionMatchesStd<int, float, long>(), "Select a non-narrowing alternative");
	static_assert(VariantConversionMatchesStd<const char*, bool>(), "Pointer conversion matches std");
	static_assert(VariantConversionMatchesStd<void*, bool>(), "Void pointer conversion matches std");
	static_assert(VariantConversionMatchesStd<void (*)(), bool>(), "Function pointer conversion matches std");
	static_assert(VariantConversionMatchesStd<std::nullptr_t, bool>(), "Null pointer conversion matches std");
	static_assert(VariantConversionMatchesStd<bool, bool>(), "Exact bool conversion matches std");
	static_assert(VariantConversionMatchesStd<short, int, long>(), "Integral promotion matches std");
	static_assert(VariantConversionMatchesStd<unsigned, int, unsigned>(), "Signedness selection matches std");
	static_assert(VariantConversionMatchesStd<int, int, int>(), "Duplicate arithmetic alternatives match std");
	static_assert(VariantConversionMatchesStd<const char*, std::string, std::string>(), "Duplicate class alternatives match std");
	static_assert(VariantConversionMatchesStd<const char (&)[5], std::string, bool>(), "String literals select string");
	static_assert(VariantConversionMatchesStd<int, const int>(), "Preserve cv-qualified alternatives");
	static_assert(VariantConversionMatchesStd<int, int, const int>(), "Cv-qualified duplicates remain ambiguous");
	static_assert(VariantConversionMatchesStd<VariantRefQualifiedConversion&, int, long>(), "Preserve lvalue conversions");
	static_assert(VariantConversionMatchesStd<VariantRefQualifiedConversion, int, long>(), "Preserve rvalue conversions");
	static_assert(VariantConversionMatchesStd<int, VariantExplicitConversion>(), "Explicit conversions are not candidates");
	static_assert(VariantConversionMatchesStd<std::unique_ptr<int>&, std::unique_ptr<int>>(), "Reject copying move-only values");
	static_assert(VariantConversionMatchesStd<std::unique_ptr<int>, std::unique_ptr<int>>(), "Accept moving move-only values");

	{
		eastl::variant<float, long> actual(0);
		std::variant<float, long> expected(0);
		EATEST_VERIFY(actual.index() == expected.index());
		EATEST_VERIFY(eastl::get<long>(actual) == std::get<long>(expected));
		actual = 16777217;
		expected = 16777217;
		EATEST_VERIFY(actual.index() == expected.index());
		EATEST_VERIFY(eastl::get<long>(actual) == std::get<long>(expected));
	}
	{
		eastl::variant<std::string, bool> actual("text");
		std::variant<std::string, bool> expected("text");
		EATEST_VERIFY(actual.index() == expected.index());
		EATEST_VERIFY(eastl::get<std::string>(actual) == std::get<std::string>(expected));
		actual = true;
		expected = true;
		EATEST_VERIFY(actual.index() == expected.index());
		EATEST_VERIFY(eastl::get<bool>(actual) == std::get<bool>(expected));
		actual = "next";
		expected = "next";
		EATEST_VERIFY(actual.index() == expected.index());
		EATEST_VERIFY(eastl::get<std::string>(actual) == std::get<std::string>(expected));
	}
	{
		VariantRefQualifiedConversion source;
		eastl::variant<int, long> actual(source);
		std::variant<int, long> expected(source);
		EATEST_VERIFY(actual.index() == expected.index());
		EATEST_VERIFY(eastl::get<long>(actual) == 17);
		actual = eastl::move(source);
		expected = std::move(source);
		EATEST_VERIFY(actual.index() == expected.index());
		EATEST_VERIFY(eastl::get<int>(actual) == 23);
	}
	{
		eastl::variant<const int> value(42);
		EATEST_VERIFY(eastl::get<0>(value) == 42);
	}

	return nErrorCount;
}

///////////////////////////////////////////////////////////////////////////////
// Storage, constexpr support and visitation dispatch of the recursive-union variant.
//
namespace VariantDispatch
{
	// Tag<I> identifies the alternative a visitor received.
	template <size_t I>
	struct Tag
	{
		static constexpr size_t index = I;
		char c;
	};

	template <size_t... Is>
	eastl::variant<Tag<Is>...> MakeTagVariant(eastl::index_sequence<Is...>);

	template <size_t N>
	using TagVariant = decltype(MakeTagVariant(eastl::make_index_sequence<N>()));

	// One variant per alternative: result[I] holds alternative I.
	template <class Variant, size_t... Is>
	eastl::array<Variant, sizeof...(Is)> MakeEachAlternative(eastl::index_sequence<Is...>)
	{
		return {{Variant(eastl::in_place_index<Is>)...}};
	}

	template <size_t N>
	eastl::array<TagVariant<N>, N> MakeEachTag()
	{
		return MakeEachAlternative<TagVariant<N>>(eastl::make_index_sequence<N>());
	}

	// The index is the smallest signed type that holds every alternative index (MSVC STL's choice), after the storage.
	static_assert(sizeof(eastl::variant<char>) == 2, "a 1-byte index");
	static_assert(sizeof(eastl::variant<int, float>) == 2 * sizeof(int), "a 1-byte index in the padding after the int");
	static_assert(sizeof(eastl::variant<double, char>) == 2 * sizeof(double), "a 1-byte index in the padding after the double");
	static_assert(sizeof(TagVariant<126>) == 2, "126 alternatives: signed char index");
	static_assert(sizeof(TagVariant<127>) == 4, "127 alternatives: short index");

	// Constant expressions with trivially destructible alternatives (C++17 rules).
	constexpr eastl::variant<int, float> kDefault;
	static_assert(kDefault.index() == 0 && eastl::get<0>(kDefault) == 0, "value-initialized first alternative");

	constexpr eastl::variant<int, float> kFloat(2.5f);
	static_assert(kFloat.index() == 1 && eastl::get<1>(kFloat) == 2.5f, "converting constructor");
	static_assert(eastl::holds_alternative<float>(kFloat) && !eastl::holds_alternative<int>(kFloat), "holds_alternative");
	static_assert(*eastl::get_if<1>(&kFloat) == 2.5f && eastl::get_if<0>(&kFloat) == nullptr, "get_if");
	static_assert(eastl::get<float>(kFloat) == 2.5f, "get by type");

	constexpr eastl::variant<float, long> kP0608(0);
	static_assert(kP0608.index() == 1, "variant<float, long>(0) holds long (P0608)");

	constexpr eastl::variant<int, long> kLong(eastl::in_place_index<1>, 7L);
	static_assert(eastl::visit([](auto x) { return static_cast<int>(x) * 2; }, kLong) == 14, "visit");
	static_assert(eastl::visit([](auto x, auto y) { return static_cast<int>(x) + static_cast<int>(y); }, kFloat, kLong) == 9,
	              "visit of two variants of different types");
	static_assert(eastl::visit<long>([](auto x) { return x; }, kLong) == 7L, "visit<R>");
	static_assert(eastl::visit([] { return 3; }) == 3, "visit without variants");

	constexpr eastl::variant<int, float> kCopy = kFloat;
	static_assert(kCopy == kFloat && kDefault < kFloat && kDefault != kFloat && kFloat >= kCopy, "copy and comparisons");

	constexpr eastl::variant<char, Tag<1>, Tag<2>> kTag(eastl::in_place_index<2>);
	static_assert(eastl::visit([](auto x) { return sizeof(x); }, kTag) == 1, "visit of aggregates");

#if defined(EA_COMPILER_CPP20_ENABLED)
	// Constant expressions with non-trivial alternatives (C++20: P2231). The copies add 1 so they can be counted.
	struct NonTrivial
	{
		int value;
		constexpr NonTrivial(int v) : value(v) {}
		constexpr NonTrivial(const NonTrivial& other) : value(other.value + 1) {}
		constexpr NonTrivial(NonTrivial&& other) noexcept : value(other.value) { other.value = -1; }
		constexpr NonTrivial& operator=(const NonTrivial& other) { value = other.value + 10; return *this; }
		constexpr NonTrivial& operator=(NonTrivial&& other) noexcept { value = other.value; other.value = -1; return *this; }
		constexpr ~NonTrivial() {}
	};

	constexpr long long NonTrivialOperations()
	{
		using V = eastl::variant<int, NonTrivial>;
		V a(eastl::in_place_index<1>, 1);
		V b = a;                          // copy: 2
		long long r = eastl::get<1>(b).value;
		b = 5;                            // converting assignment to the other alternative
		r = r * 10 + eastl::get<0>(b);
		b = a;                            // copy assignment across alternatives: copy (throwing) then move (nothrow): 2
		r = r * 10 + eastl::get<1>(b).value;
		b = a;                            // copy assignment of the same alternative: 11
		r = r * 100 + eastl::get<1>(b).value;
		b.emplace<0>(3);
		a.swap(b);                        // different alternatives
		r = r * 10 + eastl::get<0>(a);
		r = r * 10 + eastl::get<1>(b).value;
		V c = eastl::move(b);             // move: 1, and the source is moved from
		r = r * 10 + eastl::get<1>(c).value;
		r = r * 10 + (eastl::get<1>(b).value == -1 ? 1 : 0);
		c.emplace<NonTrivial>(4);
		r = r * 10 + eastl::visit([](const auto& x) { if constexpr (eastl::is_same_v<eastl::remove_cvref_t<decltype(x)>, int>) return x; else return x.value; }, c);
		return r;
	}
	static_assert(NonTrivialOperations() == 2521131114LL, "constexpr copy, move, assignment, emplace, swap, visit and destruction");
#endif
}

int TestVariantDispatch()
{
	using namespace VariantDispatch;
	int nErrorCount = 0;

	// one variant: 3 alternatives (switch of 4 states), 7 (16), 33 (64)
	{
		auto each = MakeEachTag<3>();
		for (size_t i = 0; i < each.size(); ++i)
			EATEST_VERIFY(eastl::visit([](auto x) { return decltype(x)::index; }, each[i]) == i);
	}
	{
		auto each = MakeEachTag<33>();
		for (size_t i = 0; i < each.size(); ++i)
			EATEST_VERIFY(eastl::visit([](auto x) { return decltype(x)::index; }, each[i]) == i);
	}
	{
		auto each = MakeEachTag<7>();
		for (size_t i = 0; i < each.size(); ++i)
			EATEST_VERIFY(eastl::visit([](auto x) { return decltype(x)::index; }, each[i]) == i);
	}

	// several variants: 7 x 7 (switch of 64 states), 11 x 11 (switch of 256 states), 7 x 7 x 7 (table of function pointers),
	// and variants of different types
	{
		auto each = MakeEachTag<7>();
		for (size_t i = 0; i < 7; ++i)
			for (size_t j = 0; j < 7; ++j)
				EATEST_VERIFY(eastl::visit([](auto x, auto y) { return decltype(x)::index * 10 + decltype(y)::index; }, each[i], each[j]) == i * 10 + j);

		auto each11 = MakeEachTag<11>();
		for (size_t i = 0; i < 11; ++i)
			for (size_t j = 0; j < 11; ++j)
				EATEST_VERIFY(eastl::visit([](auto x, auto y) { return decltype(x)::index * 100 + decltype(y)::index; }, each11[i], each11[j]) == i * 100 + j);

		for (size_t i = 0; i < 7; ++i)
			for (size_t j = 0; j < 7; ++j)
				for (size_t k = 0; k < 7; ++k)
					EATEST_VERIFY(eastl::visit([](auto x, auto y, auto z) { return decltype(x)::index * 100 + decltype(y)::index * 10 + decltype(z)::index; },
					                           each[i], each[j], each[k]) == i * 100 + j * 10 + k);
	}
	{
		auto each3 = MakeEachTag<3>();
		auto each5 = MakeEachTag<5>();
		for (size_t i = 0; i < 3; ++i)
			for (size_t j = 0; j < 5; ++j)
				EATEST_VERIFY(eastl::visit([](auto x, auto y) { return decltype(x)::index * 10 + decltype(y)::index; }, each3[i], each5[j]) == i * 10 + j);

		eastl::variant<int, double> a(2.5);
		eastl::variant<char, short, long long> b(eastl::in_place_index<2>, 4LL);
		EATEST_VERIFY(eastl::visit([](auto x, auto y) { return double(x) * double(y); }, a, b) == 10.0);
		EATEST_VERIFY(eastl::visit<long>([](auto x, auto y) { return int(double(x) * double(y)); }, a, b) == 10L);
	}

	// visit without variants
	{
		int calls = 0;
		eastl::visit([&calls] { ++calls; });
		EATEST_VERIFY(calls == 1);
	}

	// value categories reach the visitor
	{
		eastl::variant<int, eastl::string> v(eastl::in_place_index<1>, "abc");
		auto category = [](auto&& x) { return eastl::is_rvalue_reference_v<decltype(x)> ? 2 : eastl::is_const_v<eastl::remove_reference_t<decltype(x)>> ? 1 : 0; };
		const auto& cv = v;
		EATEST_VERIFY(eastl::visit(category, v) == 0);
		EATEST_VERIFY(eastl::visit(category, cv) == 1);
		EATEST_VERIFY(eastl::visit(category, eastl::move(v)) == 2);
		eastl::string& s = eastl::visit([](auto& x) -> eastl::string& { static eastl::string other; if constexpr (eastl::is_same_v<eastl::remove_cvref_t<decltype(x)>, eastl::string>) return x; else return other; }, v);
		EATEST_VERIFY(&s == eastl::get_if<1>(&v));
	}

	return nErrorCount;
}

int TestVariantSwapStrategies()
{
	using namespace VariantDispatch;
	int nErrorCount = 0;

	// trivially swappable alternatives: the object representations are swapped
	{
		eastl::variant<int, float> a(1), b(2.5f);
		a.swap(b);
		EATEST_VERIFY(a.index() == 1 && eastl::get<1>(a) == 2.5f && b.index() == 0 && eastl::get<0>(b) == 1);
		swap(a, b);
		EATEST_VERIFY(a.index() == 0 && eastl::get<0>(a) == 1 && b.index() == 1 && eastl::get<1>(b) == 2.5f);
	}

	// fewer than 32 alternatives, not trivially swappable: both variants are visited
	{
		eastl::variant<int, eastl::string> a("first"), b("second"), c(3);
		a.swap(b);
		EATEST_VERIFY(eastl::get<1>(a) == "second" && eastl::get<1>(b) == "first");
		a.swap(c);
		EATEST_VERIFY(eastl::get<0>(a) == 3 && eastl::get<1>(c) == "second");
		c.swap(a);
		EATEST_VERIFY(eastl::get<1>(a) == "second" && eastl::get<0>(c) == 3);
	}

	// 32 alternatives or more: same alternative swapped in place, otherwise moved through a temporary
	{
		using V = eastl::variant<eastl::string, Tag<0>, Tag<1>, Tag<2>, Tag<3>, Tag<4>, Tag<5>, Tag<6>, Tag<7>, Tag<8>, Tag<9>,
		                         Tag<10>, Tag<11>, Tag<12>, Tag<13>, Tag<14>, Tag<15>, Tag<16>, Tag<17>, Tag<18>, Tag<19>, Tag<20>,
		                         Tag<21>, Tag<22>, Tag<23>, Tag<24>, Tag<25>, Tag<26>, Tag<27>, Tag<28>, Tag<29>, Tag<30>, Tag<31>>;
		V a("first"), b("second"), c(eastl::in_place_index<32>);
		a.swap(b);
		EATEST_VERIFY(eastl::get<0>(a) == "second" && eastl::get<0>(b) == "first");
		a.swap(c);
		EATEST_VERIFY(a.index() == 32 && eastl::get<0>(c) == "second");
		c.swap(a);
		EATEST_VERIFY(c.index() == 32 && eastl::get<0>(a) == "second");
	}

	return nErrorCount;
}

int TestVariant()
{
	int nErrorCount = 0;

	nErrorCount += TestVariantBasic();
	nErrorCount += TestVariantConvertingConstraints();
	nErrorCount += TestVariantInPlaceConstraints();
	nErrorCount += TestVariantListEmplaceForwarding();
	nErrorCount += TestVariantListValueCategory();
	nErrorCount += TestVariantSize();
	nErrorCount += TestVariantAlternative();
	nErrorCount += TestVariantValuelessByException();
	nErrorCount += TestVariantGet();
	nErrorCount += TestVariantHoldsAlternative();
	nErrorCount += TestVariantHash();
	nErrorCount += TestVariantCopyAndMove();
	nErrorCount += TestVariantSwap();
	nErrorCount += TestVariantEmplace();
	nErrorCount += TestVariantRelOps();
	nErrorCount += TestVariantInplaceCtors();
	nErrorCount += TestVariantVisitorOverloaded();
	nErrorCount += TestVariantVisitor();
	nErrorCount += TestVariantVisitorReturn();
	nErrorCount += TestVariantVisitBase();
	nErrorCount += TestVariantAssignment();
	nErrorCount += TestVariantMoveOnly();
	nErrorCount += TestVariantUserRegressionCopyMoveAssignmentOperatorLeak();
	nErrorCount += TestVariantUserRegressionIncompleteType();
	nErrorCount += TestVariantGeneratingComparisonOverloads();
	nErrorCount += TestBigVariantComparison();
	nErrorCount += TestVariantRelationalOperators();
	nErrorCount += TestSpecialMembersDisabled();
	nErrorCount += TestVariantDispatch();
	nErrorCount += TestVariantSwapStrategies();

	return nErrorCount;
}
#else
	int TestVariant() { return 0; }
#endif

EA_RESTORE_VC_WARNING();
