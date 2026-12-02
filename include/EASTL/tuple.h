///////////////////////////////////////////////////////////////////////////////
// Copyright (c) Electronic Arts Inc. All rights reserved.
///////////////////////////////////////////////////////////////////////////////

#ifndef EASTL_TUPLE_H
#define EASTL_TUPLE_H

#include <EASTL/internal/config.h>
#include <EASTL/compare.h>
#include <EASTL/type_traits.h>
#include <EASTL/utility.h>

#include <EASTL/internal/tuple_fwd_decls.h>

EA_DISABLE_VC_WARNING(4623) // warning C4623: default constructor was implicitly defined as deleted
EA_DISABLE_VC_WARNING(4625) // warning C4625: copy constructor was implicitly defined as deleted
EA_DISABLE_VC_WARNING(4510) // warning C4510: default constructor could not be generated

#if EASTL_TUPLE_ENABLED

namespace eastl
{
// non-recursive tuple implementation based on libc++ tuple implementation and description at
// http://mitchnull.blogspot.ca/2012/06/c11-tuple-implementation-details-part-1.html

// TupleTypes helper
template <typename... Ts> struct TupleTypes {};

// tuple_size helper
template <typename T> struct tuple_size {};
template <typename T> struct tuple_size<const T>          : public tuple_size<T> {};
template <typename T> struct tuple_size<volatile T>       : public tuple_size<T> {};
template <typename T> struct tuple_size<const volatile T> : public tuple_size<T> {};

template <typename... Ts> struct tuple_size<TupleTypes<Ts...>> : public integral_constant<size_t, sizeof...(Ts)> {};
template <typename... Ts> struct tuple_size<tuple<Ts...>>      : public integral_constant<size_t, sizeof...(Ts)> {};

namespace Internal
{
	template <typename TupleIndices, typename... Ts>
	struct TupleImpl;

	// Always false, but dependent on I, so that a static_assert using it only fires on instantiation.
	template <size_t I>
	struct tuple_index_out_of_range : public false_type {};
} // namespace Internal

template <typename Indices, typename... Ts>
struct tuple_size<Internal::TupleImpl<Indices, Ts...>> : public integral_constant<size_t, sizeof...(Ts)>
{
};

// tuple_element helper to be able to isolate a type given an index
template <size_t I, typename T>
struct tuple_element
{
};

template <size_t I>
struct tuple_element<I, TupleTypes<>>
{
public:
	static_assert(Internal::tuple_index_out_of_range<I>::value, "tuple_element index out of range");
};

template <typename H, typename... Ts>
struct tuple_element<0, TupleTypes<H, Ts...>>
{
public:
	typedef H type;
};

template <size_t I, typename H, typename... Ts>
struct tuple_element<I, TupleTypes<H, Ts...>>
{
public:
	typedef tuple_element_t<I - 1, TupleTypes<Ts...>> type;
};

// specialization for tuple
template <size_t I, typename... Ts>
struct tuple_element<I, tuple<Ts...>>
{
public:
	typedef tuple_element_t<I, TupleTypes<Ts...>> type;
};

template <size_t I, typename T>
struct tuple_element<I, const T>
{
public:
	typedef add_const_t<tuple_element_t<I, T>> type;
};

template <size_t I, typename... Ts>
struct EA_REMOVE_AT_2026_APRIL tuple_element<I, volatile tuple<Ts...>>
{
public:
	typedef typename add_volatile<tuple_element_t<I, TupleTypes<Ts...>>>::type type;
};

template <size_t I, typename... Ts>
struct EA_REMOVE_AT_2026_APRIL tuple_element<I, const volatile tuple<Ts...>>
{
public:
	typedef typename add_cv<tuple_element_t<I, TupleTypes<Ts...>>>::type type;
};

// specialization for TupleImpl
template <size_t I, typename Indices, typename... Ts>
struct tuple_element<I, Internal::TupleImpl<Indices, Ts...>> : public tuple_element<I, tuple<Ts...>>
{
};

template <size_t I, typename Indices, typename... Ts>
struct tuple_element<I, const Internal::TupleImpl<Indices, Ts...>> : public tuple_element<I, const tuple<Ts...>>
{
};

template <size_t I, typename Indices, typename... Ts>
struct tuple_element<I, volatile Internal::TupleImpl<Indices, Ts...>> : public tuple_element<I, volatile tuple<Ts...>>
{
};

template <size_t I, typename Indices, typename... Ts>
struct tuple_element<I, const volatile Internal::TupleImpl<Indices, Ts...>> : public tuple_element<
																				 I, const volatile tuple<Ts...>>
{
};

// attempt to isolate index given a type
template <typename T, typename Tuple>
struct tuple_index
{
};

template <typename T>
struct tuple_index<T, TupleTypes<>>
{
	typedef void DuplicateTypeCheck;
	tuple_index() = delete; // tuple_index should only be used for compile-time assistance, and never be instantiated
	static const size_t index = 0;
};

template <typename T, typename... TsRest>
struct tuple_index<T, TupleTypes<T, TsRest...>>
{
	typedef int DuplicateTypeCheck;
	// after finding type T in the list of types, try to find type T in TsRest.
	// If we stumble back into this version of tuple_index, i.e. type T appears twice in the list of types, then DuplicateTypeCheck will be of type int, and the static_assert will fail.
	// If we don't, then we'll go through the version of tuple_index above, where all of the types have been exhausted, and DuplicateTypeCheck will be void.
	static_assert(is_void<typename tuple_index<T, TupleTypes<TsRest...>>::DuplicateTypeCheck>::value, "duplicate type T in tuple_vector::get<T>(); unique types must be provided in declaration, or only use get<size_t>()");

	static const size_t index = 0;
};

template <typename T, typename TsHead, typename... TsRest>
struct tuple_index<T, TupleTypes<TsHead, TsRest...>>
{
	typedef typename tuple_index<T, TupleTypes<TsRest...>>::DuplicateTypeCheck DuplicateTypeCheck;
	static const size_t index = tuple_index<T, TupleTypes<TsRest...>>::index + 1;
};

template <typename T, typename Indices, typename... Ts>
struct tuple_index<T, Internal::TupleImpl<Indices, Ts...>> : public tuple_index<T, TupleTypes<Ts...>>
{
};


namespace Internal
{
	// swallow
	//
	// Provides a vessel to expand variadic packs.
	//
	template <typename... Ts>
	EA_CPP14_CONSTEXPR void swallow(Ts&&...) EA_NOEXCEPT {}


	// TupleLeaf
	//
	template <size_t I, typename ValueType, bool IsEmpty = is_empty_v<ValueType>>
	class TupleLeaf;

	template <size_t I, typename ValueType, bool IsEmpty>
	inline EA_CPP20_CONSTEXPR void swap(TupleLeaf<I, ValueType, IsEmpty>& a, TupleLeaf<I, ValueType, IsEmpty>& b) EA_NOEXCEPT_IF(eastl::is_nothrow_swappable<ValueType>::value)
	{
		using eastl::swap; // Unqualified so that user-defined swaps are found via argument-dependent lookup.
		swap(a.getInternal(), b.getInternal());
	}

	// For tuple's const swap: a reference element swaps the referenced objects.
	template <size_t I, typename ValueType, bool IsEmpty>
	inline EA_CPP20_CONSTEXPR void swap(const TupleLeaf<I, ValueType, IsEmpty>& a, const TupleLeaf<I, ValueType, IsEmpty>& b) EA_NOEXCEPT_IF(eastl::is_nothrow_swappable<const ValueType>::value)
	{
		using eastl::swap;
		swap(a.getInternal(), b.getInternal());
	}

	template <size_t I, typename ValueType, bool IsEmpty>
	class TupleLeaf
	{
	public:
		EA_CONSTEXPR TupleLeaf() EA_NOEXCEPT_IF(eastl::is_nothrow_default_constructible<ValueType>::value) : mValue() {}

		// We shouldn't need this explicit constructor as it should be handled by the template below but OSX clang
		// is_constructible type trait incorrectly gives false for is_constructible<T&&, T&&>::value
		explicit EA_CONSTEXPR TupleLeaf(ValueType&& v) EA_NOEXCEPT_IF((eastl::is_nothrow_constructible<ValueType, ValueType&&>::value)) : mValue(eastl::forward<ValueType>(v)) {}

		// Excludes TupleLeaf so that it can't stand in for a deleted copy or move by building the element from the leaf.
		template <typename T, typename = enable_if_t<!is_same<remove_cvref_t<T>, TupleLeaf>::value && is_constructible<ValueType, T&&>::value>>
		explicit EA_CONSTEXPR TupleLeaf(T&& t) EA_NOEXCEPT_IF((eastl::is_nothrow_constructible<ValueType, T&&>::value))
			: mValue(eastl::forward<T>(t))
		{
		}

		TupleLeaf(const TupleLeaf&) = default;
		TupleLeaf(TupleLeaf&&) = default;

		// The standard requires the assignment for tuples to assign each element of the tuple,
		// in particular this should work for tuple<T&>. If we default the assignment(s) here,
		// TupleLeaf would have its assignment deleted when ValueType is a reference type
		// because it has a member of that type, then TupleImpl has the assignment deleted due
		// to the inheritance and then so does tuple<T&> because it has a member of type
		// TupleImpl. So we explicitly implement the assignment so it isn't deleted in tuple<T&>.
		// When ValueType isn't copy (move) assignable, the parameter is nonesuch instead, so this is no longer the
		// copy (move) assignment: the copy assignment is then implicitly deleted, as the standard requires for tuple.
		// The move assignment forwards the element like std::tuple's: a reference element is assigned from an lvalue,
		// i.e. the referenced object is copied, not moved from. Its exception specification is that assignment's.
		EA_CPP20_CONSTEXPR TupleLeaf& operator=(conditional_t<is_copy_assignable<ValueType>::value, const TupleLeaf&, const nonesuch&> t) EA_NOEXCEPT_IF(eastl::is_nothrow_copy_assignable<ValueType>::value)
		{
			mValue = t.getInternal();
			return *this;
		}
		EA_CPP20_CONSTEXPR TupleLeaf& operator=(conditional_t<is_move_assignable<ValueType>::value, TupleLeaf&&, nonesuch&&> t) EA_NOEXCEPT_IF((eastl::is_nothrow_assignable<ValueType&, ValueType>::value))
		{
			mValue = eastl::forward<ValueType>(t.getInternal());
			return *this;
		}

		template <typename T, typename = enable_if_t<!is_same<remove_cvref_t<T>, TupleLeaf>::value>>
		EA_CPP20_CONSTEXPR TupleLeaf& operator=(T&& t) EA_NOEXCEPT_IF((eastl::is_nothrow_assignable<ValueType&, T>::value))
		{
			mValue = eastl::forward<T>(t);
			return *this;
		}

		EA_CPP20_CONSTEXPR int swap(TupleLeaf& t) EA_NOEXCEPT_IF(eastl::is_nothrow_swappable<ValueType>::value)
		{
			eastl::Internal::swap(*this, t);
			return 0;
		}

		EA_CPP20_CONSTEXPR int swap(const TupleLeaf& t) const EA_NOEXCEPT_IF(eastl::is_nothrow_swappable<const ValueType>::value)
		{
			eastl::Internal::swap(*this, t);
			return 0;
		}

		EA_CPP14_CONSTEXPR ValueType& getInternal() EA_NOEXCEPT { return mValue; }
		EA_CONSTEXPR const ValueType& getInternal() const EA_NOEXCEPT { return mValue; }

	private:
		ValueType mValue;  
	};

	// TupleLeaf: partial specialization for empty class types, final or not. They are stored as members rather
	// than as base classes: the Empty Base Class Optimization lets the Microsoft ABI give distinct same-type
	// subobjects the same address (e.g. in tuple<Tag, tuple<Tag>>), and tuple's layout policy is the same on
	// every platform. Unlike the general leaf, the special members are defaulted, which keeps empty elements trivial.
	template <size_t I, typename ValueType>
	class TupleLeaf<I, ValueType, true>
	{
	public:
		TupleLeaf() = default;

		// We shouldn't need this explicit constructor as it should be handled by the template below but OSX clang
		// is_constructible type trait incorrectly gives false for is_constructible<T&&, T&&>::value
		explicit EA_CONSTEXPR TupleLeaf(ValueType&& v) EA_NOEXCEPT_IF((eastl::is_nothrow_constructible<ValueType, ValueType&&>::value)) : mValue(eastl::forward<ValueType>(v)) {}

		template <typename T, typename = enable_if_t<!is_same<remove_cvref_t<T>, TupleLeaf>::value && is_constructible<ValueType, T&&>::value>>
		explicit EA_CONSTEXPR TupleLeaf(T&& t) EA_NOEXCEPT_IF((eastl::is_nothrow_constructible<ValueType, T&&>::value))
			: mValue(eastl::forward<T>(t))
		{
		}

		TupleLeaf(const TupleLeaf&) = default;
		TupleLeaf(TupleLeaf&&) = default;
		TupleLeaf& operator=(const TupleLeaf&) = default;
		TupleLeaf& operator=(TupleLeaf&&) = default;

		template <typename T, typename = enable_if_t<!is_same<remove_cvref_t<T>, TupleLeaf>::value>>
		EA_CPP20_CONSTEXPR TupleLeaf& operator=(T&& t) EA_NOEXCEPT_IF((eastl::is_nothrow_assignable<ValueType&, T>::value))
		{
			mValue = eastl::forward<T>(t);
			return *this;
		}

		EA_CPP20_CONSTEXPR int swap(TupleLeaf& t) EA_NOEXCEPT_IF(eastl::is_nothrow_swappable<ValueType>::value)
		{
			eastl::Internal::swap(*this, t);
			return 0;
		}

		EA_CPP20_CONSTEXPR int swap(const TupleLeaf& t) const EA_NOEXCEPT_IF(eastl::is_nothrow_swappable<const ValueType>::value)
		{
			eastl::Internal::swap(*this, t);
			return 0;
		}

		EA_CPP14_CONSTEXPR ValueType& getInternal() EA_NOEXCEPT { return mValue; }
		EA_CONSTEXPR const ValueType& getInternal() const EA_NOEXCEPT { return mValue; }

	private:
		ValueType mValue;
	};



	// MakeTupleTypes
	//
	//
	template <typename TupleTypes, typename Tuple, size_t Start, size_t End>
	struct MakeTupleTypesImpl;

	template <typename... Types, typename Tuple, size_t Start, size_t End>
	struct MakeTupleTypesImpl<TupleTypes<Types...>, Tuple, Start, End>
	{
		typedef typename remove_reference<Tuple>::type TupleType;
		typedef typename MakeTupleTypesImpl<
			TupleTypes<Types..., typename conditional<is_lvalue_reference<Tuple>::value,
													  // append ref if Tuple is ref
													  tuple_element_t<Start, TupleType>&,
													  // append non-ref otherwise
													  tuple_element_t<Start, TupleType>>::type>,
			Tuple, Start + 1, End>::type type;
	};

	template <typename... Types, typename Tuple, size_t End>
	struct MakeTupleTypesImpl<TupleTypes<Types...>, Tuple, End, End>
	{
		typedef TupleTypes<Types...> type;
	};

	template <typename Tuple>
	using MakeTupleTypes_t = typename MakeTupleTypesImpl<TupleTypes<>, Tuple, 0,
														 tuple_size<typename remove_reference<Tuple>::type>::value>::type;


	// TupleImpl
	//
	//

	template <size_t... Indices, typename... Ts>
	struct TupleImpl<integer_sequence<size_t, Indices...>, Ts...> : public TupleLeaf<Indices, Ts>...
	{
		EA_CONSTEXPR TupleImpl() = default;

		// index_sequence changed to integer_sequence due to issues described below in VS2015 CTP 6. 
		// https://connect.microsoft.com/VisualStudio/feedback/details/1126958/error-in-template-parameter-pack-expansion-of-std-index-sequence
		// 
		template <typename... Us, typename... ValueTypes>
		explicit EA_CONSTEXPR TupleImpl(integer_sequence<size_t, Indices...>, TupleTypes<Us...>, ValueTypes&&... values)
			EA_NOEXCEPT_IF((eastl::conjunction<eastl::is_nothrow_constructible<Ts, ValueTypes&&>...>::value))
			: TupleLeaf<Indices, Ts>(eastl::forward<ValueTypes>(values))...
		{
		}

		TupleImpl(const TupleImpl&) = default;
		TupleImpl(TupleImpl&&) = default;
		TupleImpl& operator=(const TupleImpl&) = default;
		TupleImpl& operator=(TupleImpl&&) = default;

		// These (and TupleLeaf's operator=(T&&)) exclude their own class so that they can't stand in for a deleted
		// copy or move: tuple<NonMovable> must not be move constructible or assignable.
		template <typename OtherTuple, typename = enable_if_t<!is_same<remove_cvref_t<OtherTuple>, TupleImpl>::value>>
		EA_CONSTEXPR TupleImpl(OtherTuple&& t)
			EA_NOEXCEPT_IF((eastl::conjunction<eastl::is_nothrow_constructible<Ts, tuple_element_t<Indices, MakeTupleTypes_t<OtherTuple>>&&>...>::value))
			: TupleLeaf<Indices, Ts>(eastl::forward<tuple_element_t<Indices, MakeTupleTypes_t<OtherTuple>>>(get<Indices>(t)))...
		{
		}

		template <typename OtherTuple, typename = enable_if_t<!is_same<remove_cvref_t<OtherTuple>, TupleImpl>::value>>
		EA_CPP20_CONSTEXPR TupleImpl& operator=(OtherTuple&& t)
			EA_NOEXCEPT_IF((eastl::conjunction<eastl::is_nothrow_assignable<Ts&, tuple_element_t<Indices, MakeTupleTypes_t<OtherTuple>>&&>...>::value))
		{
			swallow(TupleLeaf<Indices, Ts>::operator=(
						eastl::forward<tuple_element_t<Indices, MakeTupleTypes_t<OtherTuple>>>(get<Indices>(t)))...);
			return *this;
		}

		EA_CPP20_CONSTEXPR void swap(TupleImpl& t) EA_NOEXCEPT_IF((eastl::conjunction<eastl::is_nothrow_swappable<Ts>...>::value)) { swallow(TupleLeaf<Indices, Ts>::swap(static_cast<TupleLeaf<Indices, Ts>&>(t))...); }
		EA_CPP20_CONSTEXPR void swap(const TupleImpl& t) const EA_NOEXCEPT_IF((eastl::conjunction<eastl::is_nothrow_swappable<const Ts>...>::value)) { swallow(TupleLeaf<Indices, Ts>::swap(static_cast<const TupleLeaf<Indices, Ts>&>(t))...); }
	};

	template <size_t I, typename Indices, typename... Ts>
	inline EA_CPP14_CONSTEXPR tuple_element_t<I, TupleImpl<Indices, Ts...>>& getImpl(TupleImpl<Indices, Ts...>& t) EA_NOEXCEPT
	{
		typedef tuple_element_t<I, TupleImpl<Indices, Ts...>> Type;
		return static_cast<TupleLeaf<I, Type>&>(t).getInternal();
	}

	template <size_t I, typename Indices, typename... Ts>
	inline EA_CPP14_CONSTEXPR const tuple_element_t<I, TupleImpl<Indices, Ts...>>& getImpl(const TupleImpl<Indices, Ts...>& t) EA_NOEXCEPT
	{
		typedef tuple_element_t<I, TupleImpl<Indices, Ts...>> Type;
		return static_cast<const TupleLeaf<I, Type>&>(t).getInternal();
	}

	template <size_t I, typename Indices, typename... Ts>
	inline EA_CPP14_CONSTEXPR tuple_element_t<I, TupleImpl<Indices, Ts...>>&& getImpl(TupleImpl<Indices, Ts...>&& t) EA_NOEXCEPT
	{
		typedef tuple_element_t<I, TupleImpl<Indices, Ts...>> Type;
		return static_cast<Type&&>(static_cast<TupleLeaf<I, Type>&>(t).getInternal());
	}

	template <size_t I, typename Indices, typename... Ts>
	inline EA_CPP14_CONSTEXPR const tuple_element_t<I, TupleImpl<Indices, Ts...>>&& getImpl(const TupleImpl<Indices, Ts...>&& t) EA_NOEXCEPT
	{
		typedef tuple_element_t<I, TupleImpl<Indices, Ts...>> Type;
		return static_cast<const Type&&>(static_cast<const TupleLeaf<I, Type>&>(t).getInternal());
	}

	template <typename T, typename Indices, typename... Ts>
	inline EA_CPP14_CONSTEXPR T& getImpl(TupleImpl<Indices, Ts...>& t) EA_NOEXCEPT
	{
		typedef tuple_index<T, TupleImpl<Indices, Ts...>> Index;
		return static_cast<TupleLeaf<Index::index, T>&>(t).getInternal();
	}

	template <typename T, typename Indices, typename... Ts>
	inline EA_CPP14_CONSTEXPR const T& getImpl(const TupleImpl<Indices, Ts...>& t) EA_NOEXCEPT
	{
		typedef tuple_index<T, TupleImpl<Indices, Ts...>> Index;
		return static_cast<const TupleLeaf<Index::index, T>&>(t).getInternal();
	}

	template <typename T, typename Indices, typename... Ts>
	inline EA_CPP14_CONSTEXPR T&& getImpl(TupleImpl<Indices, Ts...>&& t) EA_NOEXCEPT
	{
		typedef tuple_index<T, TupleImpl<Indices, Ts...>> Index;
		return static_cast<T&&>(static_cast<TupleLeaf<Index::index, T>&>(t).getInternal());
	}

	template <typename T, typename Indices, typename... Ts>
	inline EA_CPP14_CONSTEXPR const T&& getImpl(const TupleImpl<Indices, Ts...>&& t) EA_NOEXCEPT
	{
		typedef tuple_index<T, TupleImpl<Indices, Ts...>> Index;
		return static_cast<const T&&>(static_cast<const TupleLeaf<Index::index, T>&>(t).getInternal());
	}


	// TupleLike
	//
	// type-trait that determines if a type is an eastl::tuple or an eastl::pair. A volatile one isn't: get can't read its
	// elements, so it can't be the source of a conversion or an assignment.
	//
	template <typename T> struct TupleLike                   : public false_type {};
	template <typename T> struct TupleLike<const T>          : public TupleLike<T> {};

	template <typename... Ts>
	struct TupleLike<tuple<Ts...>> : public true_type {};

	template <typename First, typename Second>
	struct TupleLike<eastl::pair<First, Second>> : public true_type {};


	// TupleConvertible
	//
	//
	//
	template <bool IsSameSize, typename From, typename To>
	struct TupleConvertibleImpl : public false_type
	{
	};

	template <typename... FromTypes, typename... ToTypes>
	struct TupleConvertibleImpl<true, TupleTypes<FromTypes...>,	TupleTypes<ToTypes...>>
		: public integral_constant<bool, conjunction<is_convertible<FromTypes, ToTypes>...>::value>
	{
	};

	template <typename From, typename To,
			  bool = TupleLike<typename remove_reference<From>::type>::value,
			  bool = TupleLike<typename remove_reference<To>::type>::value>
	struct TupleConvertible : public false_type
	{
	};

	template <typename From, typename To>
	struct TupleConvertible<From, To, true, true>
		: public TupleConvertibleImpl<tuple_size<typename remove_reference<From>::type>::value ==
				tuple_size<typename remove_reference<To>::type>::value,
				MakeTupleTypes_t<From>, MakeTupleTypes_t<To>>
	{
	};


	// TupleConstructible
	//
	// Whether tuple's converting constructor from another tuple or a pair takes part, like std::tuple's: the sizes
	// match and each element is constructible from the source's element. A one-element tuple<T> also leaves the source
	// to the copy and move constructors when the element types are the same, and to the element constructor when T can
	// be built from the whole source (so tuple<any>(tuple<int>) holds the tuple). The same-type test comes first so
	// that copying a tuple<any> doesn't ask whether any is constructible from that tuple, which recurses.
	//
	template <bool IsSameSize, typename From, typename To, typename FromTuple>
	struct TupleConstructibleImpl : public false_type
	{
	};

	template <typename... FromTypes, typename... ToTypes, typename FromTuple>
	struct TupleConstructibleImpl<true, TupleTypes<FromTypes...>, TupleTypes<ToTypes...>, FromTuple>
		: public conjunction<is_constructible<ToTypes, FromTypes>...>
	{
	};

	template <typename FromType, typename ToType, typename FromTuple>
	struct TupleConstructibleImpl<true, TupleTypes<FromType>, TupleTypes<ToType>, FromTuple>
		: public conjunction<negation<is_same<ToType, tuple_element_t<0, remove_cvref_t<FromTuple>>>>,
		                     is_constructible<ToType, FromType>,
		                     negation<is_convertible<FromTuple, ToType>>,
		                     negation<is_constructible<ToType, FromTuple>>>
	{
	};

	template <typename From, typename To,
			  bool = TupleLike<typename remove_reference<From>::type>::value,
			  bool = TupleLike<typename remove_reference<To>::type>::value>
	struct TupleConstructible : public false_type
	{
	};

	template <typename From, typename To>
	struct TupleConstructible<From, To, true, true>
		: public TupleConstructibleImpl<tuple_size<typename remove_reference<From>::type>::value ==
				tuple_size<typename remove_reference<To>::type>::value,
				MakeTupleTypes_t<From>, MakeTupleTypes_t<To>, From>
	{
	};


	// TupleAssignable
	//
	// The assignment assigns to each element as an lvalue, so that's what is tested.
	//
	template <bool IsSameSize, typename Target, typename From>
	struct TupleAssignableImpl : public false_type
	{
	};

	template <typename... TargetTypes, typename... FromTypes>
	struct TupleAssignableImpl<true, TupleTypes<TargetTypes...>, TupleTypes<FromTypes...>>
		: public bool_constant<conjunction<is_assignable<TargetTypes&, FromTypes>...>::value>
	{
	};

	template <typename Target, typename From,
			  bool = TupleLike<typename remove_reference<Target>::type>::value,
			  bool = TupleLike<typename remove_reference<From>::type>::value>
	struct TupleAssignable : public false_type
	{
	};

	template <typename Target, typename From>
	struct TupleAssignable<Target, From, true, true>
		: public TupleAssignableImpl<
			tuple_size<typename remove_reference<Target>::type>::value ==
			tuple_size<typename remove_reference<From>::type>::value,
			MakeTupleTypes_t<Target>, MakeTupleTypes_t<From>>
	{
	};


	// TupleImplicitlyConvertible and TupleExplicitlyConvertible 
	//
	// helpers for constraining conditionally-explicit ctors
	//
	template <bool IsSameSize, typename TargetType, typename... FromTypes>
	struct TupleImplicitlyConvertibleImpl : public false_type
	{
	};


	template <typename... TargetTypes, typename... FromTypes>
	struct TupleImplicitlyConvertibleImpl<true, TupleTypes<TargetTypes...>, FromTypes...>
		: public conjunction<
		is_constructible<TargetTypes, FromTypes>...,
		is_convertible<FromTypes, TargetTypes>...>
	{
	};

	template <typename TargetTupleType, typename... FromTypes>
	struct TupleImplicitlyConvertible
		: public TupleImplicitlyConvertibleImpl<
		tuple_size<TargetTupleType>::value == sizeof...(FromTypes),
		MakeTupleTypes_t<TargetTupleType>, FromTypes...>::type
	{
	};

	template<typename TargetTupleType, typename... FromTypes>
	using TupleImplicitlyConvertible_t = enable_if_t<TupleImplicitlyConvertible<TargetTupleType, FromTypes...>::value, bool>;

	template <bool IsSameSize, typename TargetType, typename... FromTypes>
	struct TupleExplicitlyConvertibleImpl : public false_type
	{
	};

	template <typename... TargetTypes, typename... FromTypes>
	struct TupleExplicitlyConvertibleImpl<true, TupleTypes<TargetTypes...>, FromTypes...>
		: public conjunction<
			is_constructible<TargetTypes, FromTypes>...,
			negation<conjunction<is_convertible<FromTypes, TargetTypes>...>>>
	{
	};

	template <typename TargetTupleType, typename... FromTypes>
	struct TupleExplicitlyConvertible
		: public TupleExplicitlyConvertibleImpl<
		tuple_size<TargetTupleType>::value == sizeof...(FromTypes),
		MakeTupleTypes_t<TargetTupleType>, FromTypes...>::type
	{
	};

	template<typename TargetTupleType, typename... FromTypes>
	using TupleExplicitlyConvertible_t = enable_if_t<TupleExplicitlyConvertible<TargetTupleType, FromTypes...>::value, bool>;


	// TupleBindsTemporary and TupleBindsTemporaryFromTuple
	//
	// Whether initializing a tuple's elements from forwarded arguments, or from the forwarded elements of another tuple
	// or a pair, binds a reference element to a temporary (C++23's rule, applied in every language mode).
	//
	template <bool IsSameSize, typename From, typename To>
	struct TupleBindsTemporaryImpl : public false_type
	{
	};

	template <typename... FromTypes, typename... ToTypes>
	struct TupleBindsTemporaryImpl<true, TupleTypes<FromTypes...>, TupleTypes<ToTypes...>>
		: public disjunction<bool_constant<reference_constructs_from_temporary_v<ToTypes, FromTypes&&>>...>
	{
	};

	template <typename TargetTupleType, typename... FromTypes>
	struct TupleBindsTemporary
		: public TupleBindsTemporaryImpl<tuple_size<TargetTupleType>::value == sizeof...(FromTypes),
				TupleTypes<FromTypes...>, MakeTupleTypes_t<TargetTupleType>>
	{
	};

	template <typename From, typename To,
			  bool = TupleLike<typename remove_reference<From>::type>::value,
			  bool = TupleLike<typename remove_reference<To>::type>::value>
	struct TupleBindsTemporaryFromTuple : public false_type
	{
	};

	template <typename From, typename To>
	struct TupleBindsTemporaryFromTuple<From, To, true, true>
		: public TupleBindsTemporaryImpl<tuple_size<typename remove_reference<From>::type>::value ==
				tuple_size<typename remove_reference<To>::type>::value,
				MakeTupleTypes_t<From>, MakeTupleTypes_t<To>>
	{
	};


	// TupleEqual
	//
	//
	//
	template <size_t I>
	struct TupleEqual
	{
		template <typename Tuple1, typename Tuple2>
		EA_CONSTEXPR bool operator()(const Tuple1& t1, const Tuple2& t2)
		{
			static_assert(tuple_size<Tuple1>::value == tuple_size<Tuple2>::value, "comparing tuples of different sizes.");
			return TupleEqual<I - 1>()(t1, t2) && get<I - 1>(t1) == get<I - 1>(t2);
		}
	};

	template <>
	struct TupleEqual<0>
	{
		template <typename Tuple1, typename Tuple2>
		EA_CONSTEXPR bool operator()(const Tuple1&, const Tuple2&)
		{
			return true;
		}
	};

	// TupleLess
	//
	//
	//
	template <size_t I>
	struct TupleLess
	{
		template <typename Tuple1, typename Tuple2>
		EA_CONSTEXPR bool operator()(const Tuple1& t1, const Tuple2& t2)
		{
			static_assert(tuple_size<Tuple1>::value == tuple_size<Tuple2>::value, "comparing tuples of different sizes.");
			return TupleLess<I - 1>()(t1, t2) || (!TupleLess<I - 1>()(t2, t1) && get<I - 1>(t1) < get<I - 1>(t2));
		}
	};

	template <>
	struct TupleLess<0>
	{
		template <typename Tuple1, typename Tuple2>
		EA_CONSTEXPR bool operator()(const Tuple1&, const Tuple2&)
		{
			return false;
		}
	};


	// MakeTupleReturnImpl
	//
	//
	//
	template <typename T> struct MakeTupleReturnImpl                       { typedef T type; };
	template <typename T> struct MakeTupleReturnImpl<reference_wrapper<T>> { typedef T& type; };

	template <typename T>
	using MakeTupleReturn_t = typename MakeTupleReturnImpl<decay_t<T>>::type;

#if defined(EA_COMPILER_HAS_THREE_WAY_COMPARISON)
	template <typename... T1s, typename... T2s, size_t... Is>
	constexpr auto TupleThreeWay(const tuple<T1s...>& t1, const tuple<T2s...>& t2, index_sequence<Is...>)
	{
		std::common_comparison_category_t<synth_three_way_result<T1s, T2s>...> result = std::strong_ordering::equal;
		(void)((result = synth_three_way{}(get<Is>(t1), get<Is>(t2)), result != 0) || ...);
		return result;
	}
#endif
}  // namespace Internal



// tuple
//
// eastl::tuple is a fixed-size container of heterogeneous values. It is a
// generalization of eastl::pair which hold only two heterogeneous values.
//
// https://en.cppreference.com/w/cpp/utility/tuple
//
template <typename... Ts>
class tuple;

template <typename T, typename... Ts>
class tuple<T, Ts...>
{
public:
	// Like std::tuple's, the default constructor takes part only when every element is default constructible, and
	// it's explicit when an element's default constructor is. The leaves value-initialize the elements.
	template <typename T2 = T,
		enable_if_t<conjunction<is_default_constructible<T2>, is_default_constructible<Ts>...>::value &&
		            conjunction<Internal::is_implicitly_default_constructible<T2>,
		                        Internal::is_implicitly_default_constructible<Ts>...>::value, int> = 0>
	EA_CONSTEXPR tuple() EA_NOEXCEPT_IF((eastl::conjunction<eastl::is_nothrow_default_constructible<T2>, eastl::is_nothrow_default_constructible<Ts>...>::value))
	{
	}

	template <typename T2 = T,
		enable_if_t<conjunction<is_default_constructible<T2>, is_default_constructible<Ts>...>::value &&
		            !conjunction<Internal::is_implicitly_default_constructible<T2>,
		                         Internal::is_implicitly_default_constructible<Ts>...>::value, int> = 0>
	explicit EA_CONSTEXPR tuple() EA_NOEXCEPT_IF((eastl::conjunction<eastl::is_nothrow_default_constructible<T2>, eastl::is_nothrow_default_constructible<Ts>...>::value))
	{
	}

	template <typename T2 = T, 
		Internal::TupleImplicitlyConvertible_t<tuple, const T2&, const Ts&...> = 0>
	EA_CONSTEXPR tuple(const T& t, const Ts&... ts) EA_NOEXCEPT_IF((eastl::conjunction<eastl::is_nothrow_copy_constructible<T2>, eastl::is_nothrow_copy_constructible<Ts>...>::value))
		: mImpl(make_index_sequence<sizeof...(Ts) + 1>{}, Internal::MakeTupleTypes_t<tuple>{}, t, ts...)
	{
	}

	template <typename T2 = T, 
		Internal::TupleExplicitlyConvertible_t<tuple, const T2&, const Ts&...> = 0>
	explicit EA_CONSTEXPR tuple(const T& t, const Ts&... ts) EA_NOEXCEPT_IF((eastl::conjunction<eastl::is_nothrow_copy_constructible<T2>, eastl::is_nothrow_copy_constructible<Ts>...>::value))
		: mImpl(make_index_sequence<sizeof...(Ts) + 1>{}, Internal::MakeTupleTypes_t<tuple>{}, t, ts...)
	{
	}

	// A one-element tuple doesn't take a tuple of its own type here: that's the copy or move constructor's job. This is
	// checked before the element's constructibility, which could recurse into the tuple's own (e.g. for tuple<any>).
	template <typename U, typename... Us,
		enable_if_t<sizeof...(Ts) != 0 || !is_same<remove_cvref_t<U>, tuple>::value, bool> = false,
		Internal::TupleImplicitlyConvertible_t<tuple, U, Us...> = 0,
		enable_if_t<!Internal::TupleBindsTemporary<tuple, U, Us...>::value, bool> = false>
		EA_CONSTEXPR tuple(U&& u, Us&&... us)
			EA_NOEXCEPT_IF(EA_NOEXCEPT_EXPR(Impl(make_index_sequence<sizeof...(Us) + 1>{}, Internal::MakeTupleTypes_t<tuple>{}, eastl::declval<U>(), eastl::declval<Us>()...)))
			: mImpl(make_index_sequence<sizeof...(Us) + 1>{}, Internal::MakeTupleTypes_t<tuple>{}, eastl::forward<U>(u),
					eastl::forward<Us>(us)...)
	{
	}

	template <typename U, typename... Us,
		enable_if_t<sizeof...(Ts) != 0 || !is_same<remove_cvref_t<U>, tuple>::value, bool> = false,
		Internal::TupleExplicitlyConvertible_t<tuple, U, Us...> = 0,
		enable_if_t<!Internal::TupleBindsTemporary<tuple, U, Us...>::value, bool> = false>
		explicit EA_CONSTEXPR tuple(U&& u, Us&&... us)
			EA_NOEXCEPT_IF(EA_NOEXCEPT_EXPR(Impl(make_index_sequence<sizeof...(Us) + 1>{}, Internal::MakeTupleTypes_t<tuple>{}, eastl::declval<U>(), eastl::declval<Us>()...)))
			: mImpl(make_index_sequence<sizeof...(Us) + 1>{}, Internal::MakeTupleTypes_t<tuple>{}, eastl::forward<U>(u),
					eastl::forward<Us>(us)...)
	{
	}

	// Deleted rather than left out when a reference element would bind a temporary, like std::tuple's in C++23 (applied
	// in every language mode), so that tuple(const T&, const Ts&...) can't bind the same temporary instead. Like
	// std::tuple's, it leaves a one-element tuple's own type to the copy and move constructors (e.g. for a
	// tuple<const any&>, whose element could be built from the tuple through a temporary).
	template <typename U, typename... Us,
		enable_if_t<sizeof...(Ts) != 0 || !is_same<remove_cvref_t<U>, tuple>::value, bool> = false,
		enable_if_t<(Internal::TupleImplicitlyConvertible<tuple, U, Us...>::value ||
		             Internal::TupleExplicitlyConvertible<tuple, U, Us...>::value) &&
		            Internal::TupleBindsTemporary<tuple, U, Us...>::value, bool> = false>
	tuple(U&& u, Us&&... us) = delete;

	// Converting constructors from another tuple or a pair, of any value category. Like the element constructors,
	// they're explicit exactly when an element conversion isn't implicit.
	template <typename OtherTuple,
			  enable_if_t<Internal::TupleConstructible<OtherTuple, tuple>::value &&
			              !Internal::TupleBindsTemporaryFromTuple<OtherTuple, tuple>::value &&
			              Internal::TupleConvertible<OtherTuple, tuple>::value, bool> = false>
	EA_CONSTEXPR tuple(OtherTuple&& t) EA_NOEXCEPT_IF(EA_NOEXCEPT_EXPR(Impl(eastl::declval<OtherTuple>())))
		: mImpl(eastl::forward<OtherTuple>(t))
	{
	}

	template <typename OtherTuple,
			  enable_if_t<Internal::TupleConstructible<OtherTuple, tuple>::value &&
			              !Internal::TupleBindsTemporaryFromTuple<OtherTuple, tuple>::value &&
			              !Internal::TupleConvertible<OtherTuple, tuple>::value, bool> = false>
	explicit EA_CONSTEXPR tuple(OtherTuple&& t) EA_NOEXCEPT_IF(EA_NOEXCEPT_EXPR(Impl(eastl::declval<OtherTuple>())))
		: mImpl(eastl::forward<OtherTuple>(t))
	{
	}

	template <typename OtherTuple,
			  typename enable_if<Internal::TupleAssignable<tuple, OtherTuple>::value, bool>::type = false>
	EA_CPP20_CONSTEXPR tuple& operator=(OtherTuple&& t) EA_NOEXCEPT_IF(EA_NOEXCEPT_EXPR(mImpl.operator=(eastl::declval<OtherTuple>())))
	{
		mImpl.operator=(eastl::forward<OtherTuple>(t));
		return *this;
	}

	EA_CPP20_CONSTEXPR void swap(tuple& t) EA_NOEXCEPT_IF(EA_NOEXCEPT_EXPR(mImpl.swap(t.mImpl))) { mImpl.swap(t.mImpl); }

	// C++23: swaps the elements of const tuples, i.e. the objects that a tuple of references refers to. This is what
	// swap(*a, *b) uses for an iterator whose reference is a tuple of references (tuple_vector's). A template so that
	// it's only instantiated when called: explicitly instantiating or dll-exporting a tuple<int> must still compile.
	template <int = 0>
	EA_CPP20_CONSTEXPR void swap(const tuple& t) const EA_NOEXCEPT_IF(EA_NOEXCEPT_EXPR(mImpl.swap(t.mImpl))) { mImpl.swap(t.mImpl); }

private:
	typedef Internal::TupleImpl<make_index_sequence<sizeof...(Ts) + 1>, T, Ts...> Impl;
	Impl mImpl;

	template <size_t I, typename... Ts_>
	friend EA_CPP14_CONSTEXPR tuple_element_t<I, tuple<Ts_...>>& get(tuple<Ts_...>& t) EA_NOEXCEPT;

	template <size_t I, typename... Ts_>
	friend EA_CPP14_CONSTEXPR const tuple_element_t<I, tuple<Ts_...>>& get(const tuple<Ts_...>& t) EA_NOEXCEPT;

	template <size_t I, typename... Ts_>
	friend EA_CPP14_CONSTEXPR tuple_element_t<I, tuple<Ts_...>>&& get(tuple<Ts_...>&& t) EA_NOEXCEPT;

	template <size_t I, typename... Ts_>
	friend EA_CPP14_CONSTEXPR const tuple_element_t<I, tuple<Ts_...>>&& get(const tuple<Ts_...>&& t) EA_NOEXCEPT;

	template <typename T_, typename... ts_>
	friend EA_CPP14_CONSTEXPR T_& get(tuple<ts_...>& t) EA_NOEXCEPT;

	template <typename T_, typename... ts_>
	friend EA_CPP14_CONSTEXPR const T_& get(const tuple<ts_...>& t) EA_NOEXCEPT;

	template <typename T_, typename... ts_>
	friend EA_CPP14_CONSTEXPR T_&& get(tuple<ts_...>&& t) EA_NOEXCEPT;

	template <typename T_, typename... ts_>
	friend EA_CPP14_CONSTEXPR const T_&& get(const tuple<ts_...>&& t) EA_NOEXCEPT;
};

// template specialization for an empty tuple
template <>
class tuple<>
{
public:
	EA_CPP20_CONSTEXPR void swap(tuple&) EA_NOEXCEPT {}
	EA_CPP20_CONSTEXPR void swap(const tuple&) const EA_NOEXCEPT {}
};

template <size_t I, typename... Ts>
inline EA_CPP14_CONSTEXPR tuple_element_t<I, tuple<Ts...>>& get(tuple<Ts...>& t) EA_NOEXCEPT
{
	return Internal::getImpl<I>(t.mImpl);
}

template <size_t I, typename... Ts>
inline EA_CPP14_CONSTEXPR const tuple_element_t<I, tuple<Ts...>>& get(const tuple<Ts...>& t) EA_NOEXCEPT
{
	return Internal::getImpl<I>(t.mImpl);
}

template <size_t I, typename... Ts>
inline EA_CPP14_CONSTEXPR tuple_element_t<I, tuple<Ts...>>&& get(tuple<Ts...>&& t) EA_NOEXCEPT
{
	return Internal::getImpl<I>(eastl::move(t.mImpl));
}

template <size_t I, typename... Ts>
inline EA_CPP14_CONSTEXPR const tuple_element_t<I, tuple<Ts...>>&& get(const tuple<Ts...>&& t) EA_NOEXCEPT
{
	return Internal::getImpl<I>(eastl::move(t.mImpl));
}

template <typename T, typename... Ts>
inline EA_CPP14_CONSTEXPR T& get(tuple<Ts...>& t) EA_NOEXCEPT
{
	return Internal::getImpl<T>(t.mImpl);
}

template <typename T, typename... Ts>
inline EA_CPP14_CONSTEXPR const T& get(const tuple<Ts...>& t) EA_NOEXCEPT
{
	return Internal::getImpl<T>(t.mImpl);
}

template <typename T, typename... Ts>
inline EA_CPP14_CONSTEXPR T&& get(tuple<Ts...>&& t) EA_NOEXCEPT
{
	return Internal::getImpl<T>(eastl::move(t.mImpl));
}

template <typename T, typename... Ts>
inline EA_CPP14_CONSTEXPR const T&& get(const tuple<Ts...>&& t) EA_NOEXCEPT
{
	return Internal::getImpl<T>(eastl::move(t.mImpl));
}

template <typename... Ts, typename eastl::enable_if<eastl::conjunction<eastl::is_swappable<Ts>...>::value, int>::type = 0>
inline EA_CPP20_CONSTEXPR void swap(tuple<Ts...>& a, tuple<Ts...>& b) EA_NOEXCEPT_IF(EA_NOEXCEPT_EXPR(a.swap(b)))
{
	a.swap(b);
}

// C++23: only for element types that can be swapped as const, e.g. references.
template <typename... Ts, typename eastl::enable_if<eastl::conjunction<eastl::is_swappable<const Ts>...>::value, int>::type = 0>
inline EA_CPP20_CONSTEXPR void swap(const tuple<Ts...>& a, const tuple<Ts...>& b) EA_NOEXCEPT_IF(EA_NOEXCEPT_EXPR(a.swap(b)))
{
	a.swap(b);
}


// tuple operators
//
//
template <typename... T1s, typename... T2s>
inline EA_CONSTEXPR bool operator==(const tuple<T1s...>& t1, const tuple<T2s...>& t2)
{
	return Internal::TupleEqual<sizeof...(T1s)>()(t1, t2);
}

#if defined(EA_COMPILER_HAS_THREE_WAY_COMPARISON)
template <typename... T1s, typename... T2s>
inline constexpr std::common_comparison_category_t<synth_three_way_result<T1s, T2s>...> operator<=>(const tuple<T1s...>& t1, const tuple<T2s...>& t2)
{
	return Internal::TupleThreeWay(t1, t2, make_index_sequence<sizeof...(T1s)>{});
}
#else
template <typename... T1s, typename... T2s>
inline EA_CONSTEXPR bool operator<(const tuple<T1s...>& t1, const tuple<T2s...>& t2)
{
	return Internal::TupleLess<sizeof...(T1s)>()(t1, t2);
}

template <typename... T1s, typename... T2s> inline EA_CONSTEXPR bool operator!=(const tuple<T1s...>& t1, const tuple<T2s...>& t2) { return !(t1 == t2); }
template <typename... T1s, typename... T2s> inline EA_CONSTEXPR bool operator> (const tuple<T1s...>& t1, const tuple<T2s...>& t2) { return t2 < t1; }
template <typename... T1s, typename... T2s> inline EA_CONSTEXPR bool operator<=(const tuple<T1s...>& t1, const tuple<T2s...>& t2) { return !(t2 < t1); }
template <typename... T1s, typename... T2s> inline EA_CONSTEXPR bool operator>=(const tuple<T1s...>& t1, const tuple<T2s...>& t2) { return !(t1 < t2); }
#endif

namespace Internal
{
	// tuple_cat helpers
	//
	//
	//

	// TupleCat2Impl
	template <typename Tuple1, typename Is1, typename Tuple2, typename Is2>
	struct TupleCat2Impl;

	template <typename... T1s, size_t... I1s, typename... T2s, size_t... I2s>
	struct TupleCat2Impl<tuple<T1s...>, index_sequence<I1s...>, tuple<T2s...>, index_sequence<I2s...>>
	{
		using ResultType = tuple<T1s..., T2s...>;

		template <typename Tuple1, typename Tuple2>
		static inline EA_CONSTEXPR ResultType DoCat2(Tuple1&& t1, Tuple2&& t2)
		{
			return ResultType(get<I1s>(eastl::forward<Tuple1>(t1))..., get<I2s>(eastl::forward<Tuple2>(t2))...);
		}
	};

	// TupleCat2
	template <typename Tuple1, typename Tuple2>
	struct TupleCat2;

	template <typename... T1s, typename... T2s>
	struct TupleCat2<tuple<T1s...>, tuple<T2s...>>
	{
		using Is1        = make_index_sequence<sizeof...(T1s)>;
		using Is2        = make_index_sequence<sizeof...(T2s)>;
		using TCI        = TupleCat2Impl<tuple<T1s...>, Is1, tuple<T2s...>, Is2>;
		using ResultType = typename TCI::ResultType;

		template <typename Tuple1, typename Tuple2>
		static inline EA_CONSTEXPR ResultType DoCat2(Tuple1&& t1, Tuple2&& t2)
		{
			return TCI::DoCat2(eastl::forward<Tuple1>(t1), eastl::forward<Tuple2>(t2));
		}
	};

	// TupleCat
	template <typename... Tuples>
	struct TupleCat;

	template <typename Tuple1, typename Tuple2, typename... TuplesRest>
	struct TupleCat<Tuple1, Tuple2, TuplesRest...>
	{
		using TC2             = TupleCat2<Tuple1, Tuple2>;
		using FirstResultType = typename TupleCat2<Tuple1, Tuple2>::ResultType;
		using ResultType      = typename TupleCat<FirstResultType, TuplesRest...>::ResultType;

		template <typename TupleArg1, typename TupleArg2, typename... TupleArgsRest>
		static inline EA_CONSTEXPR ResultType DoCat(TupleArg1&& t1, TupleArg2&& t2, TupleArgsRest&&... ts)
		{
			return TupleCat<FirstResultType, TuplesRest...>::DoCat(
				TC2::DoCat2(eastl::forward<TupleArg1>(t1), eastl::forward<TupleArg2>(t2)),
				eastl::forward<TupleArgsRest>(ts)...);
		}
	};

	template <typename Tuple1, typename Tuple2>
	struct TupleCat<Tuple1, Tuple2>
	{
		using TC2 = TupleCat2<Tuple1, Tuple2>;
		using ResultType = typename TC2::ResultType;

		template <typename TupleArg1, typename TupleArg2>
		static inline EA_CONSTEXPR ResultType DoCat(TupleArg1&& t1, TupleArg2&& t2)
		{
			return TC2::DoCat2(eastl::forward<TupleArg1>(t1), eastl::forward<TupleArg2>(t2));
		}
	};

	template <typename... Ts>
	struct TupleCat<tuple<Ts...>>
	{
		using ResultType = tuple<Ts...>;
		
		template <typename TupleArg>
		static inline EA_CONSTEXPR tuple<Ts...> DoCat(TupleArg&& t)
		{
			return eastl::forward<TupleArg>(t);
		}
	};

	template <>
	struct TupleCat<>
	{
		using ResultType = tuple<>;
		
		static inline EA_CONSTEXPR tuple<> DoCat()
		{
			return {};
		}
	};
}
	
// tuple_cat 
//
//
template <typename... Tuples>
inline EA_CONSTEXPR typename Internal::TupleCat<eastl::remove_cvref_t<Tuples>...>::ResultType tuple_cat(Tuples&&... ts)
{
	return Internal::TupleCat<eastl::remove_cvref_t<Tuples>...>::DoCat(eastl::forward<Tuples>(ts)...);
}


// make_tuple 
//
//
template <typename... Ts>
inline EA_CONSTEXPR tuple<Internal::MakeTupleReturn_t<Ts>...> make_tuple(Ts&&... values)
{
	return tuple<Internal::MakeTupleReturn_t<Ts>...>(eastl::forward<Ts>(values)...);
}


// forward_as_tuple 
//
//
template <typename... Ts>
inline EA_CONSTEXPR tuple<Ts&&...> forward_as_tuple(Ts&&... ts) EA_NOEXCEPT
{
	return tuple<Ts&&...>(eastl::forward<Ts&&>(ts)...);
}


// ignore 
//
// An object of unspecified type such that any value can be assigned to it with no effect.
//
// https://en.cppreference.com/w/cpp/utility/tuple/ignore
//
namespace Internal 
{
	struct ignore_t
	{
		ignore_t() = default;

		template <typename T>
		EA_CONSTEXPR const ignore_t& operator=(const T&) const EA_NOEXCEPT
		{
			return *this;
		}
	};
}// namespace Internal

EASTL_CPP17_INLINE_VARIABLE EA_CONSTEXPR Internal::ignore_t ignore{};


// tie 
//
// Creates a tuple of lvalue references to its arguments or instances of eastl::ignore.
//
// https://en.cppreference.com/w/cpp/utility/tuple/tie
//
template <typename... Ts>
inline EA_CONSTEXPR tuple<Ts&...> tie(Ts&... ts) EA_NOEXCEPT
{
	return tuple<Ts&...>(ts...);
}


// apply
//
// Invoke a callable object using a tuple to supply the arguments. 
//
// http://en.cppreference.com/w/cpp/utility/apply
//
namespace detail
{
	template <class F, class Tuple, size_t... I>
	EA_CONSTEXPR decltype(auto) apply_impl(F&& f, Tuple&& t, index_sequence<I...>) EA_NOEXCEPT_IF(EA_NOEXCEPT_EXPR(eastl::invoke(eastl::forward<F>(f), get<I>(eastl::forward<Tuple>(t))...)))
	{
		return eastl::invoke(eastl::forward<F>(f), get<I>(eastl::forward<Tuple>(t))...);
	}
} // namespace detail

template <class F, class Tuple>
EA_CONSTEXPR decltype(auto) apply(F&& f, Tuple&& t)
	EA_NOEXCEPT_IF(EA_NOEXCEPT_EXPR(detail::apply_impl(eastl::forward<F>(f), eastl::forward<Tuple>(t), make_index_sequence<tuple_size_v<remove_reference_t<Tuple>>>{})))
{
	return detail::apply_impl(eastl::forward<F>(f), eastl::forward<Tuple>(t),
		                      make_index_sequence<tuple_size_v<remove_reference_t<Tuple>>>{});
}


// make_from_tuple
//
// Construct an object of type T, using the elements of the tuple as the arguments to the constructor.
//
// https://en.cppreference.com/w/cpp/utility/make_from_tuple
//
namespace detail
{
template <typename T, typename Tuple, size_t... I>
constexpr eastl::enable_if_t<eastl::is_constructible_v<T, decltype(eastl::get<I>(eastl::declval<Tuple>()))...>, T> make_from_tuple_impl(Tuple&& t, eastl::index_sequence<I...>)
	EA_NOEXCEPT_IF((eastl::is_nothrow_constructible_v<T, decltype(eastl::get<I>(eastl::declval<Tuple>()))...>))
{
	// C++23's Mandates, applied in every language mode.
	static_assert(sizeof...(I) != 1 ||
	              !eastl::disjunction<eastl::bool_constant<Internal::reference_constructs_from_temporary_v<T, decltype(eastl::get<I>(eastl::declval<Tuple>()))>>...>::value,
	              "make_from_tuple: T would be a reference bound to a temporary");
	return T(eastl::get<I>(eastl::forward<Tuple>(t))...);
}
}  // namespace detail

template <typename T, typename Tuple>
constexpr T make_from_tuple(Tuple&& t)
	EA_NOEXCEPT_IF(EA_NOEXCEPT_EXPR(detail::make_from_tuple_impl<T>(eastl::forward<Tuple>(t), eastl::make_index_sequence<eastl::tuple_size_v<eastl::remove_reference_t<Tuple>>>{})))
{
	return detail::make_from_tuple_impl<T>(eastl::forward<Tuple>(t), eastl::make_index_sequence<eastl::tuple_size_v<eastl::remove_reference_t<Tuple>>>{});
}

}  // namespace eastl

///////////////////////////////////////////////////////////////
// C++17 structured bindings support for eastl::tuple
//
#ifndef EA_COMPILER_NO_STRUCTURED_BINDING
// we can't forward declare tuple_size and tuple_element because some std implementations
// don't declare it in the std namespace, but instead alias it.
#include <tuple>

	namespace std
	{
		template <class... Ts>
		struct tuple_size<::eastl::tuple<Ts...>> : public ::eastl::integral_constant<size_t, sizeof...(Ts)>
		{
		};

		template <size_t I, class... Ts>
		struct tuple_element<I, ::eastl::tuple<Ts...>> : public ::eastl::tuple_element<I, ::eastl::tuple<Ts...>>
		{
		};
	}
#endif


#endif  // EASTL_TUPLE_ENABLED
EA_RESTORE_VC_WARNING()
EA_RESTORE_VC_WARNING()
EA_RESTORE_VC_WARNING()
#endif  // EASTL_TUPLE_H
