///////////////////////////////////////////////////////////////////////////////
// Copyright (c) Electronic Arts Inc. All rights reserved.
///////////////////////////////////////////////////////////////////////////////

///////////////////////////////////////////////////////////////////////////////
// tuple_vector is a data container that is designed to abstract and simplify
// the handling of a "structure of arrays" layout of data in memory. In
// particular, it mimics the interface of vector, including functionality to do
// inserts, erases, push_backs, and random-access. It also provides a
// RandomAccessIterator and corresponding functionality, making it compatible
// with most STL (and STL-esque) algorithms such as ranged-for loops, find_if,
// remove_if, or sort.

// When used or applied properly, this container can improve performance of
// some algorithms through cache-coherent data accesses or allowing for
// sensible SIMD programming, while keeping the structure of a single
// container, to permit a developer to continue to use existing algorithms in
// STL and the like.
//
// Consult doc/Bonus/tuple_vector_readme.md for more information.
///////////////////////////////////////////////////////////////////////////////

#ifndef EASTL_TUPLEVECTOR_H
#define EASTL_TUPLEVECTOR_H

#include <EASTL/bonus/compressed_pair.h>
#include <EASTL/finally.h>
#include <EASTL/internal/config.h>
#include <EASTL/iterator.h>
#include <EASTL/memory.h>
#include <EASTL/tuple.h>
#include <EASTL/utility.h>
#if EASTL_EXCEPTIONS_ENABLED
#include <stdexcept>
#endif

#if defined(EA_PRAGMA_ONCE_SUPPORTED)
	#pragma once // Some compilers (e.g. VC++) benefit significantly from using this. We've measured 3-4% build speed improvements in apps as a result.
#endif

EA_DISABLE_VC_WARNING(4244) // warning C4244: 'conversion from '___' to '___', possible loss of data
EA_DISABLE_VC_WARNING(4623) // warning C4623: default constructor was implicitly defined as deleted
EA_DISABLE_VC_WARNING(4625) // warning C4625: copy constructor was implicitly defined as deleted
EA_DISABLE_VC_WARNING(4510) // warning C4510: default constructor could not be generated

namespace eastl
{
	/// EASTL_TUPLE_VECTOR_DEFAULT_NAME
	///
	/// Defines a default container name in the absence of a user-provided name.
	///
	#ifndef EASTL_TUPLE_VECTOR_DEFAULT_NAME
	#define EASTL_TUPLE_VECTOR_DEFAULT_NAME EASTL_DEFAULT_NAME_PREFIX " tuple-vector" // Unless the user overrides something, this is "EASTL tuple-vector".
	#endif


	/// EASTL_TUPLE_VECTOR_DEFAULT_ALLOCATOR
	///
	#ifndef EASTL_TUPLE_VECTOR_DEFAULT_ALLOCATOR
	#define EASTL_TUPLE_VECTOR_DEFAULT_ALLOCATOR allocator_type(EASTL_TUPLE_VECTOR_DEFAULT_NAME)
	#endif

namespace TupleVecInternal
{

// forward declarations
template <eastl_size_t I, typename... Ts>
struct tuplevec_element;

template <eastl_size_t I, typename... Ts>
using tuplevec_element_t = typename tuplevec_element<I, Ts...>::type;

template <typename... Ts>
struct TupleTypes {};

template <typename Allocator, typename Indices, typename... Ts>
class TupleVecImpl;

template <typename... Ts>
struct TupleRecurser;

template <eastl_size_t I, typename... Ts>
struct TupleIndexRecurser;

template <eastl_size_t I, typename T>
struct TupleVecLeaf;

template <typename Indices, typename... Ts>
struct TupleVecIter;

// Always false, but dependent on I, so that a static_assert using it only fires on instantiation.
template <eastl_size_t I>
struct tuplevec_index_out_of_range : public false_type {};

// tuplevec_element helper to be able to isolate a type given an index
template <eastl_size_t I>
struct tuplevec_element<I>
{
	static_assert(tuplevec_index_out_of_range<I>::value, "tuplevec_element index out of range");
};

template <typename T, typename... Ts>
struct tuplevec_element<0, T, Ts...>
{
	tuplevec_element() = delete; // tuplevec_element should only be used for compile-time assistance, and never be instantiated
	typedef T type;
};

template <eastl_size_t I, typename T, typename... Ts>
struct tuplevec_element<I, T, Ts...>
{
	typedef tuplevec_element_t<I - 1, Ts...> type;
};

// attempt to isolate index given a type
template <typename T, typename TupleVector>
struct tuplevec_index
{
};

template <typename T>
struct tuplevec_index<T, TupleTypes<>>
{
	typedef void DuplicateTypeCheck;
	tuplevec_index() = delete; // tuplevec_index should only be used for compile-time assistance, and never be instantiated
	static const eastl_size_t index = 0;
};

template <typename T, typename... TsRest>
struct tuplevec_index<T, TupleTypes<T, TsRest...>>
{
	typedef int DuplicateTypeCheck;
	static_assert(is_void<typename tuplevec_index<T, TupleTypes<TsRest...>>::DuplicateTypeCheck>::value, "duplicate type T in tuple_vector::get<T>(); unique types must be provided in declaration, or only use get<eastl_size_t>()");

	static const eastl_size_t index = 0;
};

template <typename T, typename Ts, typename... TsRest>
struct tuplevec_index<T, TupleTypes<Ts, TsRest...>>
{
	typedef typename tuplevec_index<T, TupleTypes<TsRest...>>::DuplicateTypeCheck DuplicateTypeCheck;
	static const eastl_size_t index = tuplevec_index<T, TupleTypes<TsRest...>>::index + 1;
};

template <typename Allocator, typename T, typename Indices, typename... Ts>
struct tuplevec_index<T, TupleVecImpl<Allocator, Indices, Ts...>> : public tuplevec_index<T, TupleTypes<Ts...>>
{
};


// helper to calculate the layout of the allocations for the tuple of types (esp. to take alignment into account)
template <>
struct TupleRecurser<>
{
	typedef eastl_size_t size_type;

	// This class should never be instantiated. This is just a helper for working with static functions when anonymous functions don't work
	// and provide some other utilities
	TupleRecurser() = delete;
		
	static EA_CONSTEXPR size_type GetTotalAlignment()
	{
		return 0;
	}

	static EA_CONSTEXPR size_type GetTotalAllocationSize(size_type capacity, size_type offset)
	{
		EA_UNUSED(capacity);
		return offset;
	}

	template<typename Allocator, size_type I, typename Indices, typename... VecTypes>
	static pair<void*, size_type> DoAllocate(TupleVecImpl<Allocator, Indices, VecTypes...> &vec, void** ppNewLeaf, size_type capacity, size_type offset)
	{
		EA_UNUSED(ppNewLeaf);

		// If n is zero, then we allocate no memory and just return NULL. 
		// This is fine, as our default ctor initializes with NULL pointers. 
		size_type alignment = TupleRecurser<VecTypes...>::GetTotalAlignment();
		void* ptr = capacity ? allocate_memory(vec.get_allocator(), offset, alignment, 0) : nullptr;

	#if EASTL_ASSERT_ENABLED
		if (EASTL_UNLIKELY((size_t)ptr & (alignment - 1)) != 0)
		{
			EASTL_FAIL_MSG("tuple_vector::DoAllocate -- memory not alignment at requested alignment");
		}
	#endif

		return make_pair(ptr, offset);
	}

	template<typename TupleVecImplType, size_type I>
	static void SetNewData(TupleVecImplType &vec, void* pData, size_type capacity, size_type offset) 
	{ 
		EA_UNUSED(vec);
		EA_UNUSED(pData);
		EA_UNUSED(capacity);
		EA_UNUSED(offset);
	}
};

template <typename T, typename... Ts>
struct TupleRecurser<T, Ts...> : TupleRecurser<Ts...>
{
	typedef eastl_size_t size_type;
	
	static EA_CONSTEXPR size_type GetTotalAlignment()
	{
		return max(static_cast<size_type>(alignof(T)), TupleRecurser<Ts...>::GetTotalAlignment());
	}

	static EA_CONSTEXPR size_type GetTotalAllocationSize(size_type capacity, size_type offset)
	{
		return TupleRecurser<Ts...>::GetTotalAllocationSize(capacity, CalculateAllocationSize(offset, capacity));
	}

	template<typename Allocator, size_type I, typename Indices, typename... VecTypes>
	static pair<void*, size_type> DoAllocate(TupleVecImpl<Allocator, Indices, VecTypes...> &vec, void** ppNewLeaf, size_type capacity, size_type offset)
	{
		size_type allocationOffset = CalculatAllocationOffset(offset);
		size_type allocationSize = CalculateAllocationSize(offset, capacity);
		pair<void*, size_type> allocation = TupleRecurser<Ts...>::template DoAllocate<Allocator, I + 1, Indices, VecTypes...>(
			vec, ppNewLeaf, capacity, allocationSize);
		ppNewLeaf[I] = (void*)((uintptr_t)(allocation.first) + allocationOffset);
		return allocation;
	}

	template<typename TupleVecImplType, size_type I>
	static void SetNewData(TupleVecImplType &vec, void* pData, size_type capacity, size_type offset)
	{
		size_type allocationOffset = CalculatAllocationOffset(offset);
		size_type allocationSize = CalculateAllocationSize(offset, capacity);
		vec.TupleVecLeaf<I, T>::mpData = (T*)((uintptr_t)pData + allocationOffset);
		TupleRecurser<Ts...>::template SetNewData<TupleVecImplType, I + 1>(vec, pData, capacity, allocationSize);
	}

private:
	static EA_CONSTEXPR size_type CalculateAllocationSize(size_type offset, size_type capacity)
	{
		return CalculatAllocationOffset(offset) + sizeof(T) * capacity;
	}

	static EA_CONSTEXPR size_type CalculatAllocationOffset(size_type offset) { return (offset + alignof(T) - 1) & (~alignof(T) + 1); }
};

template <eastl_size_t I, typename T>
struct TupleVecLeaf
{
	typedef eastl_size_t size_type;

	// Moves (copies, where moving may throw and copying is possible) [0, pos) to pDest and [pos, numElements) to
	// pDest + pos + n, all or nothing. The elements here are left to the caller.
	void DoUninitializedMoveWithGap(size_type pos, size_type numElements, size_type n, T* pDest)
	{
		eastl::uninitialized_move_if_noexcept(mpData, mpData + pos, pDest);
#if EASTL_EXCEPTIONS_ENABLED
		try
		{
#endif
			eastl::uninitialized_move_if_noexcept(mpData + pos, mpData + numElements, pDest + pos + n);
#if EASTL_EXCEPTIONS_ENABLED
		}
		catch (...)
		{
			eastl::destruct(pDest, pDest + pos);
			throw;
		}
#endif
	}

	// The in-place insertions set nConstructed to the number of elements they have constructed past numElements, which the
	// caller destroys if a later step (or another leaf) throws.
	void DoInsertAndFill(size_type pos, size_type n, size_type numElements, const T& arg, size_type& nConstructed)
	{
		T* pDest = mpData + pos;
		T* pDataEnd = mpData + numElements;
		const T temp = arg;
		const size_type nExtra = (numElements - pos);
		if (n < nExtra) // If the inserted values are entirely within initialized memory (i.e. are before mpEnd)...
		{
			eastl::uninitialized_move(pDataEnd - n, pDataEnd, pDataEnd);
			nConstructed = n;
			eastl::move_backward(pDest, pDataEnd - n, pDataEnd); // We need move_backward because of potential overlap issues.
			eastl::fill(pDest, pDest + n, temp);
		}
		else
		{
			eastl::uninitialized_fill_n(pDataEnd, n - nExtra, temp);
			nConstructed = n - nExtra;
			eastl::uninitialized_move(pDest, pDataEnd, pDataEnd + n - nExtra);
			nConstructed = n;
			eastl::fill(pDest, pDataEnd, temp);
		}
	}

	void DoInsertRange(T* pSrcBegin, T* pSrcEnd, T* pDestBegin, size_type numDataElements, size_type& nConstructed)
	{
		size_type pos = static_cast<size_type>(pDestBegin - mpData);
		size_type n = static_cast<size_type>(pSrcEnd - pSrcBegin);
		T* pDataEnd = mpData + numDataElements;
		const size_type nExtra = numDataElements - pos;
		if (n < nExtra) // If the inserted values are entirely within initialized memory (i.e. are before mpEnd)...
		{
			eastl::uninitialized_move(pDataEnd - n, pDataEnd, pDataEnd);
			nConstructed = n;
			eastl::move_backward(pDestBegin, pDataEnd - n, pDataEnd); // We need move_backward because of potential overlap issues.
			eastl::copy(pSrcBegin, pSrcEnd, pDestBegin);
		}
		else
		{
			eastl::uninitialized_copy(pSrcEnd - (n - nExtra), pSrcEnd, pDataEnd);
			nConstructed = n - nExtra;
			eastl::uninitialized_move(pDestBegin, pDataEnd, pDataEnd + n - nExtra);
			nConstructed = n;
			eastl::copy(pSrcBegin, pSrcEnd - (n - nExtra), pDestBegin);
		}
	}

	void DoInsertValue(size_type pos, size_type numElements, T&& arg, size_type& nConstructed)
	{
		T* pDest = mpData + pos;
		T* pDataEnd = mpData + numElements;

		eastl::uninitialized_move(pDataEnd - 1, pDataEnd, pDataEnd);
		nConstructed = 1;
		eastl::move_backward(pDest, pDataEnd - 1, pDataEnd); // We need move_backward because of potential overlap issues.
		*pDest = eastl::forward<T>(arg); // Assigned (it was destroyed and constructed), so that an exception leaves no destroyed element.
	}

	T* mpData = nullptr;
};

// swallow allows for parameter pack expansion of arguments as means of expanding operations performed
// if a void function is used for operation expansion, it should be wrapped in (..., 0) so that the compiler
// thinks it has a parameter to pass into the function
template <typename... Ts>
void swallow(Ts&&...) { }

inline bool variadicAnd(bool cond) { return cond; }

template <typename... Bools>
inline bool variadicAnd(bool cond, Bools... conds) { return cond && variadicAnd(conds...); }

// Helper struct to check for strict compatibility between two iterators, whilst still allowing for
// conversion between TupleVecImpl<Ts...>::iterator and TupleVecImpl<Ts...>::const_iterator. 
template <bool IsSameSize, typename From, typename To>
struct TupleVecIterCompatibleImpl : public false_type { };
	
template<>
struct TupleVecIterCompatibleImpl<true, TupleTypes<>, TupleTypes<>> : public true_type { };

template <typename From, typename... FromRest, typename To, typename... ToRest>
struct TupleVecIterCompatibleImpl<true, TupleTypes<From, FromRest...>, TupleTypes<To, ToRest...>> : public integral_constant<bool,
		TupleVecIterCompatibleImpl<true, TupleTypes<FromRest...>, TupleTypes<ToRest...>>::value &&
		is_same<typename remove_const<From>::type, typename remove_const<To>::type>::value >
{ };

template <typename From, typename To>
struct TupleVecIterCompatible;

template<typename... Us, typename... Ts>
struct TupleVecIterCompatible<TupleTypes<Us...>, TupleTypes<Ts...>> :
	public TupleVecIterCompatibleImpl<sizeof...(Us) == sizeof...(Ts), TupleTypes<Us...>, TupleTypes<Ts...>>
{ };

// The Iterator operates by storing a persistent index internally,
// and resolving the tuple of pointers to the various parts of the original tupleVec when dereferenced.
// While resolving the tuple is a non-zero operation, it consistently generated better code than the alternative of
// storing - and harmoniously updating on each modification - a full tuple of pointers to the tupleVec's data
template <eastl_size_t... Indices, typename... Ts>
struct TupleVecIter<index_sequence<Indices...>, Ts...>
{
private:
	typedef TupleVecIter<index_sequence<Indices...>, Ts...> this_type;
	typedef eastl_size_t size_type;

	template<typename U, typename... Us> 
	friend struct TupleVecIter;

	template<typename U, typename V, typename... Us>
	friend class TupleVecImpl;

	// Qualified, since an unqualified friend would declare a new TupleVecInternal::move_iterator.
	template<typename U>
	friend class eastl::move_iterator;
public:
	typedef eastl::random_access_iterator_tag iterator_category;
	typedef tuple<Ts...> value_type;
	typedef eastl_ssize_t difference_type;
	typedef tuple<Ts*...> pointer;
	typedef tuple<Ts&... > reference;

	TupleVecIter() EA_NOEXCEPT = default;

	template<typename VecImplType>
	TupleVecIter(VecImplType* tupleVec, size_type index) EA_NOEXCEPT
		: mIndex(index)
		, mpData{(void*)tupleVec->TupleVecLeaf<Indices, Ts>::mpData...}
	{ }

	template <typename OtherIndicesType, typename... Us,
			  typename = typename enable_if<TupleVecIterCompatible<TupleTypes<Us...>, TupleTypes<Ts...>>::value, bool>::type>
	TupleVecIter(const TupleVecIter<OtherIndicesType, Us...>& other) EA_NOEXCEPT
		: mIndex(other.mIndex)
		, mpData{other.mpData[Indices]...}
	{
	}

	bool operator==(const TupleVecIter& other) const EA_NOEXCEPT { return mIndex == other.mIndex && mpData[0] == other.mpData[0]; }
	bool operator!=(const TupleVecIter& other) const EA_NOEXCEPT { return mIndex != other.mIndex || mpData[0] != other.mpData[0]; }
	reference operator*() const EA_NOEXCEPT { return MakeReference(); }

	// Moves the elements through a tuple of rvalue references, like move_iterator<TupleVecIter> below.
	friend tuple<Ts&&...> iter_move(const this_type& it) EA_NOEXCEPT
	{
		return tuple<Ts&&...>(eastl::move(((Ts*)it.mpData[Indices])[it.mIndex])...);
	}

	this_type& operator++() EA_NOEXCEPT { ++mIndex; return *this; }
	this_type operator++(int) EA_NOEXCEPT
	{
		this_type temp = *this;
		++mIndex;
		return temp;
	}

	this_type& operator--() EA_NOEXCEPT { --mIndex; return *this; }
	this_type operator--(int) EA_NOEXCEPT
	{
		this_type temp = *this;
		--mIndex;
		return temp;
	}

	this_type& operator+=(difference_type n) EA_NOEXCEPT { mIndex += n; return *this; }
	this_type operator+(difference_type n) const EA_NOEXCEPT
	{
		this_type temp = *this;
		return temp += n;
	}
	friend this_type operator+(difference_type n, const this_type& rhs) EA_NOEXCEPT
	{
		this_type temp = rhs;
		return temp += n;
	}

	this_type& operator-=(difference_type n) EA_NOEXCEPT { mIndex -= n; return *this; }
	this_type operator-(difference_type n) const EA_NOEXCEPT
	{
		this_type temp = *this;
		return temp -= n;
	}
	friend this_type operator-(difference_type n, const this_type& rhs) EA_NOEXCEPT
	{
		this_type temp = rhs;
		return temp -= n;
	}

	difference_type operator-(const this_type& rhs) const EA_NOEXCEPT { return difference_type(mIndex - rhs.mIndex); }
	bool operator<(const this_type& rhs) const EA_NOEXCEPT { return mIndex < rhs.mIndex; }
	bool operator>(const this_type& rhs) const EA_NOEXCEPT { return mIndex > rhs.mIndex; }
	bool operator>=(const this_type& rhs) const EA_NOEXCEPT { return mIndex >= rhs.mIndex; }
	bool operator<=(const this_type& rhs) const EA_NOEXCEPT { return mIndex <= rhs.mIndex; }

	reference operator[](const size_type n) const EA_NOEXCEPT
	{
		return *(*this + n);
	}

private:

	value_type MakeValue() const
	{
		return value_type(((Ts*)mpData[Indices])[mIndex]...);
	}

	reference MakeReference() const EA_NOEXCEPT
	{
		return reference(((Ts*)mpData[Indices])[mIndex]...);
	}

	pointer MakePointer() const EA_NOEXCEPT
	{
		return pointer(&((Ts*)mpData[Indices])[mIndex]...);
	}

	size_type mIndex = 0;
	const void* mpData[sizeof...(Ts)];
};

// TupleVecImpl
template <typename Allocator, eastl_size_t... Indices, typename... Ts>
class TupleVecImpl<Allocator, index_sequence<Indices...>, Ts...> : public TupleVecLeaf<Indices, Ts>...
{
	typedef Allocator	allocator_type;
	EASTL_ALLOCATOR_EXPLICIT_CHECK(Allocator);
	typedef index_sequence<Indices...> index_sequence_type;
	typedef TupleVecImpl<Allocator, index_sequence_type, Ts...> this_type;
	typedef TupleVecImpl<Allocator, index_sequence_type, const Ts...> const_this_type;

public:
	typedef TupleVecInternal::TupleVecIter<index_sequence_type, Ts...> iterator;
	typedef TupleVecInternal::TupleVecIter<index_sequence_type, const Ts...> const_iterator;
	typedef eastl::reverse_iterator<iterator> reverse_iterator;
	typedef eastl::reverse_iterator<const_iterator> const_reverse_iterator;
	typedef eastl_size_t size_type;
	typedef eastl::tuple<Ts...> value_tuple;
	typedef eastl::tuple<Ts&...> reference_tuple;
	typedef eastl::tuple<const Ts&...> const_reference_tuple;
	typedef eastl::tuple<Ts*...> ptr_tuple;
	typedef eastl::tuple<const Ts*...> const_ptr_tuple;
	typedef eastl::tuple<Ts&&...> rvalue_tuple;

	TupleVecImpl() EA_NOEXCEPT_IF(EA_NOEXCEPT_EXPR(EASTL_TUPLE_VECTOR_DEFAULT_ALLOCATOR))
		: mDataSizeAndAllocator(0, EASTL_TUPLE_VECTOR_DEFAULT_ALLOCATOR)
	{}

	explicit TupleVecImpl(const allocator_type& allocator) EA_NOEXCEPT
		: mDataSizeAndAllocator(0, allocator)
	{}

	TupleVecImpl(this_type&& x) EA_NOEXCEPT
		: mDataSizeAndAllocator(0, eastl::move(x.get_allocator()))
	{
		DoSwap(x);
	}

	// The constructors below delegate to TupleVecImpl(allocator), so that the destructor frees the block if constructing
	// the elements throws (the construction destroys the elements it had constructed).
	TupleVecImpl(this_type&& x, const Allocator& allocator) 
		: TupleVecImpl(allocator)
	{
		if (get_allocator() == x.get_allocator()) // If allocators are equivalent, then we can safely swap member-by-member
		{
			DoSwap(x);
		}
		else
		{
			// Unequal allocators: move the elements one by one into storage from the given allocator, and leave x empty.
			DoInitFromIterator(eastl::make_move_iterator(x.begin()), eastl::make_move_iterator(x.end()));
			x.clear();
		}
	}

	TupleVecImpl(const this_type& x) 
		: TupleVecImpl(x.get_allocator())
	{
		DoInitFromIterator(x.begin(), x.end());
	}

	template<typename OtherAllocator>
	TupleVecImpl(const TupleVecImpl<OtherAllocator, index_sequence_type, Ts...>& x, const Allocator& allocator)  
		: TupleVecImpl(allocator)
	{
		DoInitFromIterator(x.begin(), x.end());
	}

	template<typename MoveIterBase>
	TupleVecImpl(move_iterator<MoveIterBase> begin, move_iterator<MoveIterBase> end, const allocator_type& allocator = EASTL_TUPLE_VECTOR_DEFAULT_ALLOCATOR)
		: TupleVecImpl(allocator)
	{
		DoInitFromIterator(begin, end);
	}

	TupleVecImpl(const_iterator begin, const_iterator end, const allocator_type& allocator = EASTL_TUPLE_VECTOR_DEFAULT_ALLOCATOR)
		: TupleVecImpl(allocator)
	{
		DoInitFromIterator(begin, end);
	}

	TupleVecImpl(size_type n, const allocator_type& allocator = EASTL_TUPLE_VECTOR_DEFAULT_ALLOCATOR)
		: TupleVecImpl(allocator)
	{
		DoInitDefaultFill(n);
	}

	TupleVecImpl(size_type n, const Ts&... args) 
		: TupleVecImpl(EASTL_TUPLE_VECTOR_DEFAULT_ALLOCATOR)
	{
		DoInitFillArgs(n, args...);
	}

	TupleVecImpl(size_type n, const Ts&... args, const allocator_type& allocator) 
		: TupleVecImpl(allocator)
	{
		DoInitFillArgs(n, args...);
	}

	TupleVecImpl(size_type n, const_reference_tuple tup, const allocator_type& allocator = EASTL_TUPLE_VECTOR_DEFAULT_ALLOCATOR)
		: TupleVecImpl(allocator)
	{
		DoInitFillTuple(n, tup);
	}

	TupleVecImpl(const value_tuple* first, const value_tuple* last, const allocator_type& allocator = EASTL_TUPLE_VECTOR_DEFAULT_ALLOCATOR)
		: TupleVecImpl(allocator)
	{
		DoInitFromTupleArray(first, last);
	}

	TupleVecImpl(std::initializer_list<value_tuple> iList, const allocator_type& allocator = EASTL_TUPLE_VECTOR_DEFAULT_ALLOCATOR)
		: TupleVecImpl(allocator)
	{
		DoInitFromTupleArray(iList.begin(), iList.end());
	}

protected:
	// ctor to provide a pre-allocated field of data that the container will own, specifically for fixed_tuple_vector
	TupleVecImpl(const allocator_type& allocator, void* pData, size_type capacity, size_type dataSize) EA_NOEXCEPT
		: mpData(pData), mNumCapacity(capacity), mDataSizeAndAllocator(dataSize, allocator)
	{
		TupleRecurser<Ts...>::template SetNewData<this_type, 0>(*this, mpData, mNumCapacity, 0);
	}

public:
	~TupleVecImpl()
	{ 
		swallow((eastl::destruct(TupleVecLeaf<Indices, Ts>::mpData, TupleVecLeaf<Indices, Ts>::mpData + mNumElements), 0)...);
		if (mpData)
			EASTLFree(get_allocator(), mpData, internalDataSize()); 
	}

	void assign(size_type n, const Ts&... args)
	{
		if (n > mNumCapacity)
		{
			this_type temp(n, args..., get_allocator()); // We have little choice but to reallocate with new memory.
			DoSwap(temp); // temp's allocator is a copy of ours, so we take its storage.
		}
		else if (n > mNumElements) // If n > mNumElements ...
		{
			size_type oldNumElements = mNumElements;
			swallow((eastl::fill(TupleVecLeaf<Indices, Ts>::mpData, TupleVecLeaf<Indices, Ts>::mpData + oldNumElements, args), 0)...);
			const auto argTuple = eastl::forward_as_tuple(args...);
			DoAppend(n - oldNumElements, mNumCapacity, [&](auto* pLeaf, auto index)
				{ eastl::uninitialized_fill(pLeaf, pLeaf + (n - oldNumElements), eastl::get<decltype(index)::value>(argTuple)); });
		}
		else // else 0 <= n <= mNumElements
		{
			swallow((eastl::fill(TupleVecLeaf<Indices, Ts>::mpData, TupleVecLeaf<Indices, Ts>::mpData + n, args), 0)...);
			erase(begin() + n, end());
		}
	}

	void assign(const_iterator first, const_iterator last)
	{
#if EASTL_ASSERT_ENABLED
		if (EASTL_UNLIKELY(!validate_iterator_pair(first, last)))
			EASTL_FAIL_MSG("tuple_vector::assign -- invalid iterator pair");
#endif
		size_type newNumElements = last - first;
		if (newNumElements > mNumCapacity)
		{
			this_type temp(first, last, get_allocator());
			DoSwap(temp); // temp's allocator is a copy of ours, so we take its storage.
		}
		else
		{
			const void* ppOtherData[sizeof...(Ts)] = {first.mpData[Indices]...};
			size_type firstIdx = first.mIndex;
			size_type lastIdx = last.mIndex;
			if (newNumElements > mNumElements) // If n > mNumElements ...
			{
				size_type oldNumElements = mNumElements;
				swallow((eastl::copy((Ts*)(ppOtherData[Indices]) + firstIdx,
						       (Ts*)(ppOtherData[Indices]) + firstIdx + oldNumElements,
						       TupleVecLeaf<Indices, Ts>::mpData), 0)...);
				DoAppend(newNumElements - oldNumElements, mNumCapacity, [&](auto* pLeaf, auto index)
				{
					const auto* pSource = static_cast<const eastl::remove_pointer_t<decltype(pLeaf)>*>(ppOtherData[decltype(index)::value]);
					eastl::uninitialized_copy(pSource + firstIdx + oldNumElements, pSource + lastIdx, pLeaf);
				});
			}
			else // else 0 <= n <= mNumElements
			{
				swallow((eastl::copy((Ts*)(ppOtherData[Indices]) + firstIdx, (Ts*)(ppOtherData[Indices]) + lastIdx,
						       TupleVecLeaf<Indices, Ts>::mpData), 0)...);
				erase(begin() + newNumElements, end());
			}
		}
	}

	void assign(const value_tuple* first, const value_tuple* last)
	{
#if EASTL_ASSERT_ENABLED
		if (EASTL_UNLIKELY(first > last || first == nullptr || last == nullptr))
			EASTL_FAIL_MSG("tuple_vector::assign from tuple array -- invalid ptrs");
#endif
        size_type newNumElements = static_cast<size_type>(last - first);
		if (newNumElements > mNumCapacity)
		{
			this_type temp(first, last, get_allocator());
			DoSwap(temp); // temp's allocator is a copy of ours, so we take its storage.
		}
		else
		{
			if (newNumElements > mNumElements) // If n > mNumElements ...
			{
				size_type oldNumElements = mNumElements;
				
				DoCopyFromTupleArray(begin(), begin() + oldNumElements, first);
				DoAppend(newNumElements - oldNumElements, mNumCapacity, [&](auto* pLeaf, auto index)
					{ this->template DoUninitializedCopyFromTupleArray<decltype(index)::value>(pLeaf, first + oldNumElements, last); });
			}
			else // else 0 <= n <= mNumElements
			{
				DoCopyFromTupleArray(begin(), begin() + newNumElements, first);
				erase(begin() + newNumElements, end());
			}
		}
	}

	reference_tuple push_back()
	{
		DoAppend(1, GetNewCapacity(mNumElements + 1), [&](auto* pLeaf, auto) { detail::allocator_construct(get_allocator(), pLeaf); });
		return back();
	}

	void push_back(const Ts&... args)
	{
		const auto argTuple = eastl::forward_as_tuple(args...);
		DoAppend(1, GetNewCapacity(mNumElements + 1), [&](auto* pLeaf, auto index)
			{ detail::allocator_construct(get_allocator(), pLeaf, eastl::get<decltype(index)::value>(argTuple)); });
	}

	void push_back_uninitialized()
	{
		size_type oldNumElements = mNumElements;
		DoGrow(oldNumElements + 1);
		mNumElements = oldNumElements + 1;
	}
	
	reference_tuple emplace_back(Ts&&... args)
	{
		auto argTuple = eastl::forward_as_tuple(eastl::forward<Ts>(args)...);
		DoAppend(1, GetNewCapacity(mNumElements + 1), [&](auto* pLeaf, auto index)
			{ detail::allocator_construct(get_allocator(), pLeaf, eastl::get<decltype(index)::value>(eastl::move(argTuple))); });
		return back();
	}

	iterator emplace(const_iterator pos, Ts&&... args)
	{
#if EASTL_ASSERT_ENABLED
		if (EASTL_UNLIKELY(validate_iterator(pos) == isf_none))
			EASTL_FAIL_MSG("tuple_vector::emplace -- invalid iterator");
#endif
		size_type firstIdx = pos - cbegin();
		size_type oldNumElements = mNumElements;
		size_type newNumElements = mNumElements + 1;
		auto argTuple = eastl::forward_as_tuple(eastl::forward<Ts>(args)...);
		auto construct = [&](auto* pLeaf, auto index)
			{ detail::allocator_construct(get_allocator(), pLeaf, eastl::get<decltype(index)::value>(eastl::move(argTuple))); };
		if (firstIdx == oldNumElements)
		{
			DoAppend(1, eastl::max(GetNewCapacity(mNumCapacity), newNumElements), construct);
		}
		else if (newNumElements > mNumCapacity)
		{
			DoReallocateWithGap(eastl::max(GetNewCapacity(mNumCapacity), newNumElements), firstIdx, 1, construct);
		}
		else
		{
			size_type nConstructed[sizeof...(Ts)] = {}; // Past the end, in each leaf.
#if EASTL_EXCEPTIONS_ENABLED
			try
			{
#endif
				swallow((TupleVecLeaf<Indices, Ts>::DoInsertValue(firstIdx, oldNumElements, eastl::forward<Ts>(args), nConstructed[Indices]), 0)...);
#if EASTL_EXCEPTIONS_ENABLED
			}
			catch (...)
			{
				DoDestroyPastEnd(nConstructed);
				throw;
			}
#endif
			mNumElements = newNumElements;
		}
		return begin() + firstIdx;
	}

	iterator insert(const_iterator pos, size_type n, const Ts&... args)
	{
#if EASTL_ASSERT_ENABLED
		if (EASTL_UNLIKELY(validate_iterator(pos) == isf_none))
			EASTL_FAIL_MSG("tuple_vector::insert -- invalid iterator");
#endif
		size_type firstIdx = pos - cbegin();
		size_type oldNumElements = mNumElements;
		size_type newNumElements = mNumElements + n;
		const auto argTuple = eastl::forward_as_tuple(args...);
		auto construct = [&](auto* pLeaf, auto index) { eastl::uninitialized_fill(pLeaf, pLeaf + n, eastl::get<decltype(index)::value>(argTuple)); };
		if (firstIdx == oldNumElements)
		{
			DoAppend(n, eastl::max(GetNewCapacity(mNumCapacity), newNumElements), construct);
		}
		else if (newNumElements > mNumCapacity)
		{
			DoReallocateWithGap(eastl::max(GetNewCapacity(mNumCapacity), newNumElements), firstIdx, n, construct);
		}
		else
		{
			size_type nConstructed[sizeof...(Ts)] = {}; // Past the end, in each leaf.
#if EASTL_EXCEPTIONS_ENABLED
			try
			{
#endif
				swallow((TupleVecLeaf<Indices, Ts>::DoInsertAndFill(firstIdx, n, oldNumElements, args, nConstructed[Indices]), 0)...);
#if EASTL_EXCEPTIONS_ENABLED
			}
			catch (...)
			{
				DoDestroyPastEnd(nConstructed);
				throw;
			}
#endif
			mNumElements = newNumElements;
		}
		return begin() + firstIdx;
	}

	iterator insert(const_iterator pos, const_iterator first, const_iterator last)
	{
#if EASTL_ASSERT_ENABLED
		if (EASTL_UNLIKELY(validate_iterator(pos) == isf_none))
			EASTL_FAIL_MSG("tuple_vector::insert -- invalid iterator");
		if (EASTL_UNLIKELY(!validate_iterator_pair(first, last)))
			EASTL_FAIL_MSG("tuple_vector::insert -- invalid iterator pair");
#endif
		size_type posIdx = pos - cbegin();
		size_type firstIdx = first.mIndex;
		size_type lastIdx = last.mIndex;
		size_type numToInsert = last - first;
		size_type oldNumElements = mNumElements;
		size_type newNumElements = oldNumElements + numToInsert;
		const void* ppOtherData[sizeof...(Ts)] = {first.mpData[Indices]...};
		auto construct = [&](auto* pLeaf, auto index)
		{
			const auto* pSource = static_cast<const eastl::remove_pointer_t<decltype(pLeaf)>*>(ppOtherData[decltype(index)::value]);
			eastl::uninitialized_copy(pSource + firstIdx, pSource + lastIdx, pLeaf);
		};
		if (posIdx == oldNumElements)
		{
			DoAppend(numToInsert, eastl::max(GetNewCapacity(mNumCapacity), newNumElements), construct);
		}
		else if (newNumElements > mNumCapacity)
		{
			DoReallocateWithGap(eastl::max(GetNewCapacity(mNumCapacity), newNumElements), posIdx, numToInsert, construct);
		}
		else
		{
			size_type nConstructed[sizeof...(Ts)] = {}; // Past the end, in each leaf.
#if EASTL_EXCEPTIONS_ENABLED
			try
			{
#endif
				swallow((TupleVecLeaf<Indices, Ts>::DoInsertRange(
					(Ts*)(ppOtherData[Indices]) + firstIdx, (Ts*)(ppOtherData[Indices]) + lastIdx,
					TupleVecLeaf<Indices, Ts>::mpData + posIdx, oldNumElements, nConstructed[Indices]), 0)...);
#if EASTL_EXCEPTIONS_ENABLED
			}
			catch (...)
			{
				DoDestroyPastEnd(nConstructed);
				throw;
			}
#endif
			mNumElements = newNumElements;
		}
		return begin() + posIdx;
	}

	iterator insert(const_iterator pos, const value_tuple* first, const value_tuple* last)
	{
#if EASTL_ASSERT_ENABLED
		if (EASTL_UNLIKELY(validate_iterator(pos) == isf_none))
			EASTL_FAIL_MSG("tuple_vector::insert -- invalid iterator");
		if (EASTL_UNLIKELY(first > last || first == nullptr || last == nullptr))
			EASTL_FAIL_MSG("tuple_vector::insert -- invalid source pointers");
#endif
		size_type posIdx = pos - cbegin();
		size_type numToInsert = static_cast<size_type>(last - first);
		size_type oldNumElements = mNumElements;
		size_type newNumElements = oldNumElements + numToInsert;
		auto construct = [&](auto* pLeaf, auto index) { this->template DoUninitializedCopyFromTupleArray<decltype(index)::value>(pLeaf, first, last); };
		if (posIdx == oldNumElements)
		{
			DoAppend(numToInsert, eastl::max(GetNewCapacity(mNumCapacity), newNumElements), construct);
		}
		else if (newNumElements > mNumCapacity)
		{
			DoReallocateWithGap(eastl::max(GetNewCapacity(mNumCapacity), newNumElements), posIdx, numToInsert, construct);
		}
		else
		{
			const size_type nExtra = oldNumElements - posIdx;
			void* ppDataEnd[sizeof...(Ts)] = { (void*)(TupleVecLeaf<Indices, Ts>::mpData + oldNumElements)... };
			void* ppDataBegin[sizeof...(Ts)] = { (void*)(TupleVecLeaf<Indices, Ts>::mpData + posIdx)... };
			size_type nConstructed = 0; // Past the end, in every leaf.
#if EASTL_EXCEPTIONS_ENABLED
			try
			{
#endif
				if (numToInsert < nExtra) // If the inserted values are entirely within initialized memory (i.e. are before mpEnd)...
				{
					DoConstructLeaves(ppDataEnd, [&](auto* pDataEnd, auto) { eastl::uninitialized_move(pDataEnd - numToInsert, pDataEnd, pDataEnd); },
						[&](auto* pDataEnd) { eastl::destruct(pDataEnd, pDataEnd + numToInsert); });
					nConstructed = numToInsert;
					// We need move_backward because of potential overlap issues.
					swallow((eastl::move_backward((Ts*)ppDataBegin[Indices],
						(Ts*)ppDataEnd[Indices] - numToInsert, (Ts*)ppDataEnd[Indices]), 0)...); 
					
					DoCopyFromTupleArray(pos, pos + numToInsert, first);
				}
				else
				{
					// The new elements past the end first and then the moved ones after them, so that what has been constructed
					// past the end is contiguous.
					size_type numToInitialize = numToInsert - nExtra;
					DoConstructLeaves(ppDataEnd, [&](auto* pDataEnd, auto index)
						{ this->template DoUninitializedCopyFromTupleArray<decltype(index)::value>(pDataEnd, first + nExtra, last); },
						[&](auto* pDataEnd) { eastl::destruct(pDataEnd, pDataEnd + numToInitialize); });
					nConstructed = numToInitialize;
					DoConstructLeaves(ppDataEnd, [&](auto* pDataEnd, auto index)
						{ eastl::uninitialized_move((decltype(pDataEnd))ppDataBegin[decltype(index)::value], pDataEnd, pDataEnd + numToInitialize); },
						[&](auto* pDataEnd) { eastl::destruct(pDataEnd + numToInitialize, pDataEnd + numToInsert); });
					nConstructed = numToInsert;

					DoCopyFromTupleArray(pos, begin() + oldNumElements, first);
				}
#if EASTL_EXCEPTIONS_ENABLED
			}
			catch (...)
			{
				swallow((eastl::destruct(TupleVecLeaf<Indices, Ts>::mpData + oldNumElements,
						           TupleVecLeaf<Indices, Ts>::mpData + oldNumElements + nConstructed), 0)...);
				throw;
			}
#endif
			EA_UNUSED(nConstructed);
			mNumElements = newNumElements;
		}
		return begin() + posIdx;
	}

	iterator erase(const_iterator first, const_iterator last) EA_NOEXCEPT_IF(eastl::conjunction<eastl::is_nothrow_move_assignable<Ts>...>::value)
	{
#if EASTL_ASSERT_ENABLED
		if (EASTL_UNLIKELY(validate_iterator(first) == isf_none || validate_iterator(last) == isf_none))
			EASTL_FAIL_MSG("tuple_vector::erase -- invalid iterator");
		if (EASTL_UNLIKELY(!validate_iterator_pair(first, last)))
			EASTL_FAIL_MSG("tuple_vector::erase -- invalid iterator pair");
#endif
		if (first != last)
		{
			size_type firstIdx = first - cbegin();
			size_type lastIdx = last - cbegin();
			size_type oldNumElements = mNumElements;
			size_type newNumElements = oldNumElements - (lastIdx - firstIdx);
			mNumElements = newNumElements;
			// The elements past the new end are destroyed even if a move assignment throws, so that every leaf keeps
			// newNumElements elements (with unspecified values then, as after vector's erase).
			const auto destroyTail = eastl::make_finally([&]
				{ swallow((eastl::destruct(TupleVecLeaf<Indices, Ts>::mpData + newNumElements, TupleVecLeaf<Indices, Ts>::mpData + oldNumElements), 0)...); });
			swallow((eastl::move(TupleVecLeaf<Indices, Ts>::mpData + lastIdx,
					       TupleVecLeaf<Indices, Ts>::mpData + oldNumElements,
					       TupleVecLeaf<Indices, Ts>::mpData + firstIdx), 0)...);
		}
		return begin() + first.mIndex;
	}
	
	iterator erase_unsorted(const_iterator pos) EA_NOEXCEPT_IF(eastl::conjunction<eastl::is_nothrow_move_assignable<Ts>...>::value)
	{
#if EASTL_ASSERT_ENABLED
		if (EASTL_UNLIKELY(validate_iterator(pos) == isf_none))
			EASTL_FAIL_MSG("tuple_vector::erase_unsorted -- invalid iterator");
#endif
		size_type oldNumElements = mNumElements;
		size_type newNumElements = oldNumElements - 1;
		mNumElements = newNumElements;
		// The element past the new end is destroyed even if the move assignment throws (see erase).
		const auto destroyTail = eastl::make_finally([&]
			{ swallow((eastl::destruct(TupleVecLeaf<Indices, Ts>::mpData + newNumElements, TupleVecLeaf<Indices, Ts>::mpData + oldNumElements), 0)...); });
		swallow((eastl::move(TupleVecLeaf<Indices, Ts>::mpData + newNumElements,
				       TupleVecLeaf<Indices, Ts>::mpData + oldNumElements,
				       TupleVecLeaf<Indices, Ts>::mpData + (pos - begin())), 0)...);
		return begin() + pos.mIndex;
	}

	void resize(size_type n)
	{
		size_type oldNumElements = mNumElements;
		if (n > oldNumElements)
		{
			DoAppend(n - oldNumElements, eastl::max<size_type>(GetNewCapacity(mNumCapacity), n), [&](auto* pLeaf, auto)
				{ eastl::uninitialized_value_construct_n(pLeaf, n - oldNumElements); });
		}
		else
		{
			mNumElements = n;
			swallow((eastl::destruct(TupleVecLeaf<Indices, Ts>::mpData + n,
					           TupleVecLeaf<Indices, Ts>::mpData + oldNumElements), 0)...);
		}
	}

	void resize(size_type n, const Ts&... args)
	{
		size_type oldNumElements = mNumElements;
		if (n > oldNumElements)
		{
			const auto argTuple = eastl::forward_as_tuple(args...);
			DoAppend(n - oldNumElements, eastl::max<size_type>(GetNewCapacity(mNumCapacity), n), [&](auto* pLeaf, auto index)
				{ eastl::uninitialized_fill(pLeaf, pLeaf + (n - oldNumElements), eastl::get<decltype(index)::value>(argTuple)); });
		}
		else
		{
			mNumElements = n;
			swallow((eastl::destruct(TupleVecLeaf<Indices, Ts>::mpData + n,
					           TupleVecLeaf<Indices, Ts>::mpData + oldNumElements), 0)...);
		}
	}

	void reserve(size_type n)
	{
		DoConditionalReallocate(n);
	}

	void shrink_to_fit()
	{
		this_type temp(move_iterator<iterator>(begin()), move_iterator<iterator>(end()), get_allocator());
		DoSwap(temp); // temp's allocator is a copy of ours, so we take its storage.
	}

	void clear() EA_NOEXCEPT
	{
		size_type oldNumElements = mNumElements;
		mNumElements = 0;
		swallow((eastl::destruct(TupleVecLeaf<Indices, Ts>::mpData, TupleVecLeaf<Indices, Ts>::mpData + oldNumElements), 0)...);
	}

	void pop_back() EA_NOEXCEPT
	{
#if EASTL_ASSERT_ENABLED
		if (EASTL_UNLIKELY(mNumElements <= 0))
			EASTL_FAIL_MSG("tuple_vector::pop_back -- container is empty");
#endif
		size_type oldNumElements = mNumElements--;
		swallow((eastl::destruct(TupleVecLeaf<Indices, Ts>::mpData + oldNumElements - 1,
				           TupleVecLeaf<Indices, Ts>::mpData + oldNumElements), 0)...);
	}

	// EASTL behaves as if propagate_on_container_swap were true: the allocator is swapped along with the storage (a
	// fixed_tuple_vector's elements are exchanged instead).
	void swap(this_type& x) EA_NOEXCEPT_IF(eastl::internal::allocator_propagates<Allocator>::value)
	{
		if (!DoSwapElements(x, integral_constant<bool, eastl::internal::allocator_propagates<Allocator>::value>()))
			DoSwap(x);
	}

protected:
	// Exchanges the storage and the allocators.
	void DoSwap(this_type& x) EA_NOEXCEPT
	{
		swallow((eastl::swap(TupleVecLeaf<Indices, Ts>::mpData, x.TupleVecLeaf<Indices, Ts>::mpData), 0)...);
		eastl::swap(mpData, x.mpData);
		eastl::swap(mNumElements, x.mNumElements);
		eastl::swap(mNumCapacity, x.mNumCapacity);
		eastl::swap(get_allocator(), x.get_allocator());
		eastl::swap(internalDataSize(), x.internalDataSize());
	}

	bool DoSwapElements(this_type&, true_type) EA_NOEXCEPT
	{
		return false; // The allocators propagate: swap exchanges them along with the storage.
	}

	bool DoSwapElements(this_type& x, false_type)
	{
		if (get_allocator() == x.get_allocator())
			return false;

		// A fixed_tuple_vector's memory is part of it, so the elements are exchanged instead: the ones in both vectors by
		// swapping, the longer vector's others by moving them to the other one.
		const size_type n = eastl::min_alt(mNumElements, x.mNumElements);
		swallow((eastl::swap_ranges(TupleVecLeaf<Indices, Ts>::mpData, TupleVecLeaf<Indices, Ts>::mpData + n, x.TupleVecLeaf<Indices, Ts>::mpData), 0)...);
		this_type& longer  = (mNumElements > n) ? *this : x;
		this_type& shorter = (mNumElements > n) ? x : *this;
		for (size_type i = n; i < longer.mNumElements; ++i)
			shorter.emplace_back(eastl::move(longer.TupleVecLeaf<Indices, Ts>::mpData[i])...);
		longer.erase(longer.begin() + n, longer.end());
		return true;
	}

public:

	void assign(size_type n, const_reference_tuple tup) { assign(n, eastl::get<Indices>(tup)...); }
	void assign(std::initializer_list<value_tuple> iList) { assign(iList.begin(), iList.end()); }

	void push_back(Ts&&... args) { emplace_back(eastl::forward<Ts>(args)...); }
	void push_back(const_reference_tuple tup) { push_back(eastl::get<Indices>(tup)...); }
	void push_back(rvalue_tuple tup) { emplace_back(eastl::forward<Ts>(eastl::get<Indices>(tup))...); }

	void emplace_back(rvalue_tuple tup) { emplace_back(eastl::forward<Ts>(eastl::get<Indices>(tup))...); }
	void emplace(const_iterator pos, rvalue_tuple tup) { emplace(pos, eastl::forward<Ts>(eastl::get<Indices>(tup))...); }

	iterator insert(const_iterator pos, const Ts&... args) { return insert(pos, 1, args...); }
	iterator insert(const_iterator pos, Ts&&... args) { return emplace(pos, eastl::forward<Ts>(args)...); }
	iterator insert(const_iterator pos, rvalue_tuple tup) { return emplace(pos, eastl::forward<Ts>(eastl::get<Indices>(tup))...); }
	iterator insert(const_iterator pos, const_reference_tuple tup) { return insert(pos, eastl::get<Indices>(tup)...); }
	iterator insert(const_iterator pos, size_type n, const_reference_tuple tup) { return insert(pos, n, eastl::get<Indices>(tup)...); }
	iterator insert(const_iterator pos, std::initializer_list<value_tuple> iList) { return insert(pos, iList.begin(), iList.end()); }

	iterator erase(const_iterator pos) EA_NOEXCEPT_IF(eastl::conjunction<eastl::is_nothrow_move_assignable<Ts>...>::value) { return erase(pos, pos + 1); }
	reverse_iterator erase(const_reverse_iterator pos) EA_NOEXCEPT_IF(eastl::conjunction<eastl::is_nothrow_move_assignable<Ts>...>::value) { return reverse_iterator(erase((pos + 1).base(), (pos).base())); }
	reverse_iterator erase(const_reverse_iterator first, const_reverse_iterator last) EA_NOEXCEPT_IF(eastl::conjunction<eastl::is_nothrow_move_assignable<Ts>...>::value) { return reverse_iterator(erase((last).base(), (first).base())); }
	reverse_iterator erase_unsorted(const_reverse_iterator pos) EA_NOEXCEPT_IF(eastl::conjunction<eastl::is_nothrow_move_assignable<Ts>...>::value) { return reverse_iterator(erase_unsorted((pos + 1).base())); }

	void resize(size_type n, const_reference_tuple tup) { resize(n, eastl::get<Indices>(tup)...); }

	bool empty() const EA_NOEXCEPT { return mNumElements == 0; }
	size_type size() const EA_NOEXCEPT { return mNumElements; }
	size_type capacity() const EA_NOEXCEPT { return mNumCapacity; }

	iterator begin() EA_NOEXCEPT { return iterator(this, 0); }
	const_iterator begin() const EA_NOEXCEPT { return const_iterator((const_this_type*)(this), 0); }
	const_iterator cbegin() const EA_NOEXCEPT { return const_iterator((const_this_type*)(this), 0); }

	iterator end() EA_NOEXCEPT { return iterator(this, size()); }
	const_iterator end() const EA_NOEXCEPT { return const_iterator((const_this_type*)(this), size()); }
	const_iterator cend() const EA_NOEXCEPT { return const_iterator((const_this_type*)(this), size()); }

	reverse_iterator rbegin() EA_NOEXCEPT { return reverse_iterator(end()); }
	const_reverse_iterator rbegin() const  EA_NOEXCEPT { return const_reverse_iterator(end()); }
	const_reverse_iterator crbegin() const EA_NOEXCEPT { return const_reverse_iterator(end()); }
	
	reverse_iterator rend() EA_NOEXCEPT { return reverse_iterator(begin()); }
	const_reverse_iterator rend() const EA_NOEXCEPT { return const_reverse_iterator(begin()); }
	const_reverse_iterator crend() const EA_NOEXCEPT { return const_reverse_iterator(begin()); }

	ptr_tuple data() EA_NOEXCEPT { return ptr_tuple(TupleVecLeaf<Indices, Ts>::mpData...); }
	const_ptr_tuple data() const EA_NOEXCEPT { return const_ptr_tuple(TupleVecLeaf<Indices, Ts>::mpData...); }

	reference_tuple at(size_type n) 
	{ 
#if EASTL_EXCEPTIONS_ENABLED
		if (EASTL_UNLIKELY(n >= mNumElements))
			throw std::out_of_range("tuple_vector::at -- out of range");
#elif EASTL_ASSERT_ENABLED
		if (EASTL_UNLIKELY(n >= mNumElements))
			EASTL_FAIL_MSG("tuple_vector::at -- out of range");
#endif
		return reference_tuple(*(TupleVecLeaf<Indices, Ts>::mpData + n)...); 
	}

	const_reference_tuple at(size_type n) const
	{
#if EASTL_EXCEPTIONS_ENABLED
		if (EASTL_UNLIKELY(n >= mNumElements))
			throw std::out_of_range("tuple_vector::at -- out of range");
#elif EASTL_ASSERT_ENABLED
		if (EASTL_UNLIKELY(n >= mNumElements))
			EASTL_FAIL_MSG("tuple_vector::at -- out of range");
#endif
		return const_reference_tuple(*(TupleVecLeaf<Indices, Ts>::mpData + n)...); 
	}
	
	// Like vector's, operator[] only asserts the index; at() is the one that throws out_of_range.
	reference_tuple operator[](size_type n) EA_NOEXCEPT
	{
#if EASTL_ASSERT_ENABLED
		if (EASTL_UNLIKELY(n >= mNumElements))
			EASTL_FAIL_MSG("tuple_vector::operator[] -- out of range");
#endif
		return reference_tuple(*(TupleVecLeaf<Indices, Ts>::mpData + n)...);
	}

	const_reference_tuple operator[](size_type n) const EA_NOEXCEPT
	{
#if EASTL_ASSERT_ENABLED
		if (EASTL_UNLIKELY(n >= mNumElements))
			EASTL_FAIL_MSG("tuple_vector::operator[] -- out of range");
#endif
		return const_reference_tuple(*(TupleVecLeaf<Indices, Ts>::mpData + n)...);
	}
	
	reference_tuple front() EA_NOEXCEPT 
	{
		#if EASTL_ASSERT_ENABLED && EASTL_EMPTY_REFERENCE_ASSERT_ENABLED
			if (EASTL_UNLIKELY(mNumElements == 0)) // We don't allow the user to reference an empty container.
				EASTL_FAIL_MSG("tuple_vector::front -- empty vector");
		#else
			// We allow the user to reference an empty container.
		#endif

		return at(0); 
	}

	const_reference_tuple front() const EA_NOEXCEPT
	{
		#if EASTL_ASSERT_ENABLED && EASTL_EMPTY_REFERENCE_ASSERT_ENABLED
			if (EASTL_UNLIKELY(mNumElements == 0)) // We don't allow the user to reference an empty container.
				EASTL_FAIL_MSG("tuple_vector::front -- empty vector");
		#else
			// We allow the user to reference an empty container.
		#endif

		return at(0); 
	}
	
	reference_tuple back() EA_NOEXCEPT 
	{
		#if EASTL_ASSERT_ENABLED
			if (EASTL_UNLIKELY(mNumElements == 0)) // We don't allow the user to reference an empty container.
				EASTL_FAIL_MSG("tuple_vector::back -- empty vector");
		#endif

		return at(size() - 1); 
	}

	const_reference_tuple back() const EA_NOEXCEPT 
	{
		#if EASTL_ASSERT_ENABLED
			if (EASTL_UNLIKELY(mNumElements == 0)) // We don't allow the user to reference an empty container.
				EASTL_FAIL_MSG("tuple_vector::back -- empty vector");
		#endif

		return at(size() - 1); 
	}

	template <size_type I>
	tuplevec_element_t<I, Ts...>* get() EA_NOEXCEPT 
	{
		typedef tuplevec_element_t<I, Ts...> Element;
		return TupleVecLeaf<I, Element>::mpData;
	}
	template <size_type I>
	const tuplevec_element_t<I, Ts...>* get() const EA_NOEXCEPT
	{
		typedef tuplevec_element_t<I, Ts...> Element;
		return TupleVecLeaf<I, Element>::mpData;
	}

	template <typename T>
	T* get() EA_NOEXCEPT 
	{ 
		typedef tuplevec_index<T, TupleTypes<Ts...>> Index;
		return TupleVecLeaf<Index::index, T>::mpData;
	}
	template <typename T>
	const T* get() const EA_NOEXCEPT
	{
		typedef tuplevec_index<T, TupleTypes<Ts...>> Index;
		return TupleVecLeaf<Index::index, T>::mpData;
	}

	this_type& operator=(const this_type& other)
	{
		if (this != &other)
		{
			clear();
			assign(other.begin(), other.end());
		}
		return *this;
	}

	this_type& operator=(this_type&& other) EA_NOEXCEPT_IF(eastl::internal::allocator_propagates<Allocator>::value)
	{
		if (this != &other)
		{
			swap(other);
		}
		return *this;
	}

	this_type& operator=(std::initializer_list<value_tuple> iList) 
	{
		assign(iList.begin(), iList.end());
		return *this; 
	}

	bool validate() const EA_NOEXCEPT
	{
		if (mNumElements > mNumCapacity)
			return false;
		if (!(variadicAnd(mpData <= TupleVecLeaf<Indices, Ts>::mpData...)))
			return false;
		void* pDataEnd = (void*)((uintptr_t)mpData + internalDataSize());
		if (!(variadicAnd(pDataEnd >= TupleVecLeaf<Indices, Ts>::mpData...)))
			return false;
		return true;
	}

	int validate_iterator(const_iterator iter) const EA_NOEXCEPT
	{
		if (!(variadicAnd(iter.mpData[Indices] == TupleVecLeaf<Indices, Ts>::mpData...)))
			return isf_none;
		if (iter.mIndex < mNumElements)
			return (isf_valid | isf_current | isf_can_dereference);
		if (iter.mIndex <= mNumElements)
			return (isf_valid | isf_current);
		return isf_none;
	}

	static bool validate_iterator_pair(const_iterator first, const_iterator last) EA_NOEXCEPT
	{
		return (first.mIndex <= last.mIndex) && variadicAnd(first.mpData[Indices] == last.mpData[Indices]...);
	}

	EASTL_INTERNAL_DISABLE_DEPRECATED() // 'unwrap_iterator': was declared deprecated
	
	template <typename Iterator, typename = typename enable_if<is_iterator_wrapper<Iterator>::value, bool>::type>
	EASTL_REMOVE_AT_2024_SEPT int validate_iterator(Iterator iter) const EA_NOEXCEPT { return validate_iterator(unwrap_iterator(iter)); }

	template <typename Iterator, typename = typename enable_if<is_iterator_wrapper<Iterator>::value, bool>::type>
	EASTL_REMOVE_AT_2024_SEPT static bool validate_iterator_pair(Iterator first, Iterator last) EA_NOEXCEPT { return validate_iterator_pair(unwrap_iterator(first), unwrap_iterator(last)); }

	EASTL_INTERNAL_RESTORE_DEPRECATED()

	allocator_type& get_allocator() EA_NOEXCEPT { return mDataSizeAndAllocator.second(); }
	const allocator_type& get_allocator() const EA_NOEXCEPT { return mDataSizeAndAllocator.second(); }

	void set_allocator(const allocator_type& alloc)
	{
		if(mNumCapacity > 0 && mDataSizeAndAllocator.second() != alloc)
			EASTL_THROW_MSG_OR_ASSERT(std::logic_error, "tuple_vector::set_allocator -- cannot change allocator after allocations have been made.");
		mDataSizeAndAllocator.second() = alloc;
	}

protected:

	void* mpData = nullptr;
	size_type mNumElements = 0;
	size_type mNumCapacity = 0;

	compressed_pair<size_type, allocator_type> mDataSizeAndAllocator;

	size_type& internalDataSize() EA_NOEXCEPT { return mDataSizeAndAllocator.first(); }
	size_type const& internalDataSize() const EA_NOEXCEPT { return mDataSizeAndAllocator.first(); }

	friend struct TupleRecurser<>;
	template<typename... Us>
	friend struct TupleRecurser;

	// The DoInit functions construct the elements of an empty container (in a constructor, or after clear()). If that
	// throws, the elements constructed are destroyed and the container stays empty.
	template <typename MoveIterBase>
	void DoInitFromIterator(move_iterator<MoveIterBase> begin, move_iterator<MoveIterBase> end)
	{
#if EASTL_ASSERT_ENABLED
		if (EASTL_UNLIKELY(!validate_iterator_pair(begin.base(), end.base())))
			EASTL_FAIL_MSG("tuple_vector::erase -- invalid iterator pair");
#endif
		size_type newNumElements = (size_type)(end - begin);
		const void* ppOtherData[sizeof...(Ts)] = { begin.base().mpData[Indices]... };
		size_type beginIdx = begin.base().mIndex;
		DoAppend(newNumElements, newNumElements, [&](auto* pLeaf, auto index)
		{
			auto* pSource = (decltype(pLeaf))ppOtherData[decltype(index)::value] + beginIdx;
			eastl::uninitialized_move(pSource, pSource + newNumElements, pLeaf);
		});
	}

	void DoInitFromIterator(const_iterator begin, const_iterator end)
	{
#if EASTL_ASSERT_ENABLED
		if (EASTL_UNLIKELY(!validate_iterator_pair(begin, end)))
			EASTL_FAIL_MSG("tuple_vector::erase -- invalid iterator pair");
#endif
		size_type newNumElements = (size_type)(end - begin);
		const void* ppOtherData[sizeof...(Ts)] = { begin.mpData[Indices]... };
		size_type beginIdx = begin.mIndex;
		DoAppend(newNumElements, newNumElements, [&](auto* pLeaf, auto index)
		{
			const auto* pSource = static_cast<const eastl::remove_pointer_t<decltype(pLeaf)>*>(ppOtherData[decltype(index)::value]) + beginIdx;
			eastl::uninitialized_copy(pSource, pSource + newNumElements, pLeaf);
		});
	}

	void DoInitFillTuple(size_type n, const_reference_tuple tup) { DoInitFillArgs(n, eastl::get<Indices>(tup)...); }

	void DoInitFillArgs(size_type n, const Ts&... args)
	{
		const auto argTuple = eastl::forward_as_tuple(args...);
		DoAppend(n, n, [&](auto* pLeaf, auto index) { eastl::uninitialized_fill(pLeaf, pLeaf + n, eastl::get<decltype(index)::value>(argTuple)); });
	}

	void DoInitDefaultFill(size_type n)
	{
		DoAppend(n, n, [&](auto* pLeaf, auto) { eastl::uninitialized_value_construct_n(pLeaf, n); });
	}

	void DoInitFromTupleArray(const value_tuple* first, const value_tuple* last)
	{
#if EASTL_ASSERT_ENABLED
		if (EASTL_UNLIKELY(first > last || first == nullptr || last == nullptr))
			EASTL_FAIL_MSG("tuple_vector::ctor from tuple array -- invalid ptrs");
#endif
		size_type newNumElements = static_cast<size_type>(last - first);
		DoAppend(newNumElements, newNumElements, [&](auto* pLeaf, auto index)
			{ this->template DoUninitializedCopyFromTupleArray<decltype(index)::value>(pLeaf, first, last); });
	}

	void DoCopyFromTupleArray(iterator destPos, iterator destEnd, const value_tuple* srcTuple)
	{
		// assign to constructed region
		while (destPos < destEnd)
		{
			*destPos = *srcTuple;
			++destPos;
			++srcTuple;
		}
	}

	// Constructs [pDest, pDest + (last - first)) of leaf I from element I of each tuple, all or nothing.
	template <size_type I, typename T>
	void DoUninitializedCopyFromTupleArray(T* pDest, const value_tuple* first, const value_tuple* last)
	{
		T* p = pDest;
#if EASTL_EXCEPTIONS_ENABLED
		try
		{
#endif
			for (; first != last; ++first, ++p)
				detail::allocator_construct(get_allocator(), p, eastl::get<I>(*first));
#if EASTL_EXCEPTIONS_ENABLED
		}
		catch (...)
		{
			eastl::destruct(pDest, p);
			throw;
		}
#endif
	}

	// Calls construct(pLeaf, index) for each leaf in order (a braced list's elements are evaluated in order), pLeaf being
	// the leaf's pointer from ppLeaf and index an integral_constant of the leaf's index. Each call constructs all its
	// elements or none, as the uninitialized_ functions do. If one throws, destroy(pLeaf) destroys the elements of the
	// leaves already done, and the exception goes on.
	template <typename Construct, typename Destroy>
	void DoConstructLeaves(void* const* ppLeaf, Construct construct, Destroy destroy)
	{
		size_type nDone = 0;
#if EASTL_EXCEPTIONS_ENABLED
		try
		{
#endif
			const int order[] = { 0, (construct((Ts*)ppLeaf[Indices], integral_constant<size_type, Indices>()), ++nDone, 0)... };
			EA_UNUSED(order);
#if EASTL_EXCEPTIONS_ENABLED
		}
		catch (...)
		{
			swallow(((Indices < nDone) ? (destroy((Ts*)ppLeaf[Indices]), 0) : 0)...);
			throw;
		}
#else
		EA_UNUSED(nDone);
		EA_UNUSED(destroy);
#endif
	}

	// Constructs n elements at the end, construct(pLeaf, index) constructing [pLeaf, pLeaf + n) in each leaf, all or nothing
	// (DoConstructLeaves): in place when they fit, else in a new block of newCapacity (DoReallocateWithGap).
	template <typename Construct>
	void DoAppend(size_type n, size_type newCapacity, Construct construct)
	{
		const size_type oldNumElements = mNumElements;
		if (oldNumElements + n > mNumCapacity)
		{
			DoReallocateWithGap(newCapacity, oldNumElements, n, construct);
		}
		else
		{
			void* ppDataEnd[sizeof...(Ts)] = { (void*)(TupleVecLeaf<Indices, Ts>::mpData + oldNumElements)... };
			DoConstructLeaves(ppDataEnd, construct, [n](auto* pLeaf) { eastl::destruct(pLeaf, pLeaf + n); });
			mNumElements = oldNumElements + n;
		}
	}

	// Moves the elements into a new block of newCapacity, leaving n elements at pos in each leaf for
	// constructGap(pLeaf + pos, index) to construct (all or nothing, as in DoConstructLeaves). If anything throws, the new
	// block is destroyed and freed and the container is unchanged (the moves copy where moving may throw, as vector's
	// reallocation does). The old elements are destroyed only once everything is constructed, so the arguments may refer
	// to them.
	template <typename ConstructGap>
	void DoReallocateWithGap(size_type newCapacity, size_type pos, size_type n, ConstructGap constructGap)
	{
		const size_type oldNumElements = mNumElements;
		void* ppNewLeaf[sizeof...(Ts)];
		pair<void*, size_type> allocation = TupleRecurser<Ts...>::template DoAllocate<allocator_type, 0, index_sequence_type, Ts...>(
			*this, ppNewLeaf, newCapacity, 0);
		void* ppNewGap[sizeof...(Ts)] = { (void*)((Ts*)ppNewLeaf[Indices] + pos)... };

#if EASTL_EXCEPTIONS_ENABLED
		try
		{
#endif
			DoConstructLeaves(ppNewLeaf, [&](auto* pNewLeaf, auto index)
				{ static_cast<TupleVecLeaf<decltype(index)::value, eastl::remove_pointer_t<decltype(pNewLeaf)>>&>(*this).DoUninitializedMoveWithGap(pos, oldNumElements, n, pNewLeaf); },
				[&](auto* pNewLeaf) { eastl::destruct(pNewLeaf, pNewLeaf + pos); eastl::destruct(pNewLeaf + pos + n, pNewLeaf + oldNumElements + n); });
#if EASTL_EXCEPTIONS_ENABLED
			try
			{
#endif
				DoConstructLeaves(ppNewGap, constructGap, [n](auto* pGap) { eastl::destruct(pGap, pGap + n); });
#if EASTL_EXCEPTIONS_ENABLED
			}
			catch (...)
			{
				swallow((eastl::destruct((Ts*)ppNewLeaf[Indices], (Ts*)ppNewLeaf[Indices] + pos),
				         eastl::destruct((Ts*)ppNewLeaf[Indices] + pos + n, (Ts*)ppNewLeaf[Indices] + oldNumElements + n), 0)...);
				throw;
			}
		}
		catch (...)
		{
			EASTLFree(get_allocator(), allocation.first, allocation.second);
			throw;
		}
#endif

		swallow((eastl::destruct(TupleVecLeaf<Indices, Ts>::mpData, TupleVecLeaf<Indices, Ts>::mpData + oldNumElements), 0)...);
		swallow(TupleVecLeaf<Indices, Ts>::mpData = (Ts*)ppNewLeaf[Indices]...);

		if (mpData) // Before the first allocation there is nothing to free (allocators needn't accept null).
			EASTLFree(get_allocator(), mpData, internalDataSize());
		mpData = allocation.first;
		mNumElements = oldNumElements + n;
		mNumCapacity = newCapacity;
		internalDataSize() = allocation.second;
	}

	// After an exception in an in-place insertion, destroys what each leaf had constructed past the end (pnConstructed[i]
	// elements for leaf i), so that every leaf has mNumElements elements again (with unspecified values, as vector's
	// insertion leaves them).
	void DoDestroyPastEnd(const size_type* pnConstructed) EA_NOEXCEPT
	{
		swallow((eastl::destruct(TupleVecLeaf<Indices, Ts>::mpData + mNumElements,
				           TupleVecLeaf<Indices, Ts>::mpData + mNumElements + pnConstructed[Indices]), 0)...);
	}

	// Try to grow the size of the container "naturally" given the number of elements being used
	void DoGrow(size_type requiredCapacity)
	{
		if (requiredCapacity > mNumCapacity)
			DoReallocate(GetNewCapacity(requiredCapacity));
	}

	// Reallocate to the newCapacity (IFF it's actually larger, though)
	void DoConditionalReallocate(size_type requiredCapacity)
	{
		if (requiredCapacity > mNumCapacity)
			DoReallocate(requiredCapacity);
	}

	void DoReallocate(size_type requiredCapacity)
	{
		DoReallocateWithGap(requiredCapacity, mNumElements, 0, [](auto*, auto) {});
	}

	size_type GetNewCapacity(size_type oldNumCapacity)
	{
		return (oldNumCapacity > 0) ? (2 * oldNumCapacity) : 1;
	}
};

}  // namespace TupleVecInternal

// Move_iterator specialization for TupleVecIter.
// An rvalue reference of a move_iterator would normaly be "tuple<Ts...> &&" whereas
// what we actually want is "tuple<Ts&&...>". This specialization gives us that.
template <eastl_size_t... Indices, typename... Ts>
class move_iterator<TupleVecInternal::TupleVecIter<index_sequence<Indices...>, Ts...>>
{
public:
	typedef TupleVecInternal::TupleVecIter<index_sequence<Indices...>, Ts...> iterator_type;
	typedef iterator_traits<iterator_type> traits_type;
	typedef typename traits_type::iterator_category iterator_category;
	typedef typename traits_type::value_type value_type;
	typedef typename traits_type::difference_type difference_type;
	typedef typename traits_type::pointer pointer;
	typedef tuple<Ts&&...> reference;
	typedef move_iterator<iterator_type> this_type;

protected:
	iterator_type mIterator;

public:
	move_iterator() EA_NOEXCEPT : mIterator() {}
	explicit move_iterator(iterator_type mi) EA_NOEXCEPT : mIterator(mi) {}

	template <typename U>
	move_iterator(const move_iterator<U>& mi) EA_NOEXCEPT : mIterator(mi.base()) {}

	iterator_type base() const EA_NOEXCEPT { return mIterator; }
	reference operator*() const EA_NOEXCEPT { return eastl::move(MakeReference()); }
	pointer operator->() const EA_NOEXCEPT { return mIterator; }

	this_type& operator++() EA_NOEXCEPT { ++mIterator; return *this; }
	this_type operator++(int) EA_NOEXCEPT {
		this_type tempMoveIterator = *this;
		++mIterator;
		return tempMoveIterator;
	}

	this_type& operator--() EA_NOEXCEPT { --mIterator; return *this; }
	this_type operator--(int) EA_NOEXCEPT
	{
		this_type tempMoveIterator = *this;
		--mIterator;
		return tempMoveIterator;
	}

	this_type operator+(difference_type n) const EA_NOEXCEPT { return move_iterator(mIterator + n); }
	this_type& operator+=(difference_type n) EA_NOEXCEPT
	{
		mIterator += n;
		return *this;
	}

	this_type operator-(difference_type n) const EA_NOEXCEPT { return move_iterator(mIterator - n); }
	this_type& operator-=(difference_type n) EA_NOEXCEPT
	{
		mIterator -= n;
		return *this;
	}

	difference_type operator-(const this_type& rhs) const EA_NOEXCEPT { return mIterator - rhs.mIterator; }
	bool operator<(const this_type& rhs) const EA_NOEXCEPT { return mIterator < rhs.mIterator; }
	bool operator>(const this_type& rhs) const EA_NOEXCEPT { return mIterator > rhs.mIterator; }
	bool operator>=(const this_type& rhs) const EA_NOEXCEPT { return mIterator >= rhs.mIterator; }
	bool operator<=(const this_type& rhs) const EA_NOEXCEPT { return mIterator <= rhs.mIterator; }

	reference operator[](difference_type n) const EA_NOEXCEPT { return *(*this + n); }

private:
	reference MakeReference() const EA_NOEXCEPT
	{
		return reference(eastl::move(((Ts*)mIterator.mpData[Indices])[mIterator.mIndex])...);
	}

	EASTL_INTERNAL_DISABLE_DEPRECATED() // 'is_iterator_wrapper': was declared deprecated
	// Unwrapping interface, not part of the public API.
	EASTL_REMOVE_AT_2024_SEPT iterator_type unwrap() const EA_NOEXCEPT { return mIterator; }

	// The unwrapper helpers need access to unwrap().
	friend is_iterator_wrapper_helper<this_type, true>;
	friend is_iterator_wrapper<this_type>;
	EASTL_INTERNAL_RESTORE_DEPRECATED()
};

template <typename AllocatorA, typename AllocatorB, typename Indices, typename... Ts>
inline bool operator==(const TupleVecInternal::TupleVecImpl<AllocatorA, Indices, Ts...>& a,
					   const TupleVecInternal::TupleVecImpl<AllocatorB, Indices, Ts...>& b)
{
	return ((a.size() == b.size()) && eastl::equal(a.begin(), a.end(), b.begin()));
}

template <typename AllocatorA, typename AllocatorB, typename Indices, typename... Ts>
inline bool operator!=(const TupleVecInternal::TupleVecImpl<AllocatorA, Indices, Ts...>& a,
					   const TupleVecInternal::TupleVecImpl<AllocatorB, Indices, Ts...>& b)
{
	return ((a.size() != b.size()) || !eastl::equal(a.begin(), a.end(), b.begin()));
}

template <typename AllocatorA, typename AllocatorB, typename Indices, typename... Ts>
inline bool operator<(const TupleVecInternal::TupleVecImpl<AllocatorA, Indices, Ts...>& a,
					  const TupleVecInternal::TupleVecImpl<AllocatorB, Indices, Ts...>& b)
{
	return eastl::lexicographical_compare(a.begin(), a.end(), b.begin(), b.end());
}

template <typename AllocatorA, typename AllocatorB, typename Indices, typename... Ts>
inline bool operator>(const TupleVecInternal::TupleVecImpl<AllocatorA, Indices, Ts...>& a,
					  const TupleVecInternal::TupleVecImpl<AllocatorB, Indices, Ts...>& b)
{
	return b < a;
}

template <typename AllocatorA, typename AllocatorB, typename Indices, typename... Ts>
inline bool operator<=(const TupleVecInternal::TupleVecImpl<AllocatorA, Indices, Ts...>& a,
					   const TupleVecInternal::TupleVecImpl<AllocatorB, Indices, Ts...>& b)
{
	return !(b < a);
}

template <typename AllocatorA, typename AllocatorB, typename Indices, typename... Ts>
inline bool operator>=(const TupleVecInternal::TupleVecImpl<AllocatorA, Indices, Ts...>& a,
					   const TupleVecInternal::TupleVecImpl<AllocatorB, Indices, Ts...>& b)
{
	return !(a < b);
}

template <typename AllocatorA, typename AllocatorB, typename Indices, typename... Ts>
inline void swap(TupleVecInternal::TupleVecImpl<AllocatorA, Indices, Ts...>& a,
				TupleVecInternal::TupleVecImpl<AllocatorB, Indices, Ts...>& b) EA_NOEXCEPT_IF(EA_NOEXCEPT_EXPR(a.swap(b)))
{
	a.swap(b);
}

// A customization of swap is made for r-values of tuples-of-references - 
// normally, swapping rvalues doesn't make sense, but in this case, we do want to 
// swap the contents of what the tuple-of-references are referring to
//
// This is required due to TupleVecIter returning a value-type for its dereferencing,
// as opposed to an actual real reference of some sort
template<typename... Ts>
inline
typename enable_if<conjunction<is_swappable<Ts>...>::value>::type
swap(tuple<Ts&...>&& a, tuple<Ts&...>&& b)
{
	a.swap(b);
}

template<typename... Ts>
inline
typename enable_if<!conjunction<is_swappable<Ts>...>::value>::type
swap(tuple<Ts&...>&& a, tuple<Ts&...>&& b) = delete;


// External interface of tuple_vector
template <typename... Ts>
class tuple_vector : public TupleVecInternal::TupleVecImpl<EASTLAllocatorType, make_index_sequence<sizeof...(Ts)>, Ts...>
{
	typedef tuple_vector<Ts...> this_type;
	typedef TupleVecInternal::TupleVecImpl<EASTLAllocatorType, make_index_sequence<sizeof...(Ts)>, Ts...> base_type;
	using base_type::base_type;

public:
	this_type& operator=(std::initializer_list<typename base_type::value_tuple> iList) 
	{
		base_type::operator=(iList);
		return *this;
	}
};

// Variant of tuple_vector that allows a user-defined allocator type (can't mix default template params with variadics)
template <typename AllocatorType, typename... Ts>
class tuple_vector_alloc
	: public TupleVecInternal::TupleVecImpl<AllocatorType, make_index_sequence<sizeof...(Ts)>, Ts...>
{
	typedef tuple_vector_alloc<AllocatorType, Ts...> this_type;
	typedef TupleVecInternal::TupleVecImpl<AllocatorType, make_index_sequence<sizeof...(Ts)>, Ts...> base_type;
	using base_type::base_type;

public:

	this_type& operator=(std::initializer_list<typename base_type::value_tuple> iList)
	{
		base_type::operator=(iList);
		return *this;
	}
};

}  // namespace eastl

EA_RESTORE_VC_WARNING()
EA_RESTORE_VC_WARNING()
EA_RESTORE_VC_WARNING()
EA_RESTORE_VC_WARNING()

#endif  // EASTL_TUPLEVECTOR_H
