/////////////////////////////////////////////////////////////////////////////
// Copyright (c) Electronic Arts Inc. All rights reserved.
/////////////////////////////////////////////////////////////////////////////


#include "EASTLTest.h"
#include <EASTL/fixed_slist.h>
#include <EASTL/unique_ptr.h>
#include <EABase/eabase.h>

#ifdef _MSC_VER
	#pragma warning(push, 0)
#endif

#include <stdio.h>

#if defined(_MSC_VER)
	#pragma warning(pop)
#endif


using namespace eastl;


// Template instantations.
// These tell the compiler to compile all the functions for the given class.
template class eastl::fixed_slist<int, 1, true,  EASTLAllocatorType>;
template class eastl::fixed_slist<int, 1, false, EASTLAllocatorType>;


/*
// This does not compile, since the fixed_slist allocator is templated on sizeof(T), 
// not just T. Thus, the full type is required at the time of instantiation, but it
// is not available.
// See EATech Core JIRA issue ETCR-1608 for more information.
struct StructWithContainerOfStructs
{
	eastl::fixed_slist<StructWithContainerOfStructs,4> children;
};
*/


/////////////////////////////////////////////////////////////////////////////
// Exception specifications (EASTL extensions). Without overflow, a fixed_slist never allocates from the heap, so
// constructing it empty and its observers can't throw.
namespace
{
	typedef fixed_slist<int, 8, false> FixedSListNoexcept;
	static_assert(noexcept(FixedSListNoexcept()), "fixed_slist() without overflow must be noexcept");
	static_assert(noexcept(FixedSListNoexcept(eastl::declval<const FixedSListNoexcept::overflow_allocator_type&>())), "fixed_slist(const overflow_allocator_type&) without overflow must be noexcept");
	static_assert(noexcept(eastl::declval<FixedSListNoexcept&>().reset_lose_memory()), "fixed_slist::reset_lose_memory must be noexcept");
	static_assert(noexcept(eastl::declval<const FixedSListNoexcept&>().max_size()), "fixed_slist::max_size must be noexcept");
	static_assert(noexcept(FixedSListNoexcept::can_overflow()), "fixed_slist::can_overflow must be noexcept");
	static_assert(noexcept(eastl::declval<FixedSListNoexcept&>().set_overflow_allocator(eastl::declval<const FixedSListNoexcept::overflow_allocator_type&>())), "fixed_slist::set_overflow_allocator without overflow must be noexcept");
	static_assert(noexcept(eastl::declval<const FixedSListNoexcept&>().full()), "fixed_slist::full must be noexcept");
	static_assert(noexcept(eastl::declval<const FixedSListNoexcept&>().has_overflowed()), "fixed_slist::has_overflowed must be noexcept");

	// Between two fixed_slists, the splices move the elements: without overflow, noexcept when the moves are.
	struct FixedSListThrowingMove
	{
		FixedSListThrowingMove() noexcept {}
		FixedSListThrowingMove(const FixedSListThrowingMove&) noexcept(false) {}
		FixedSListThrowingMove(FixedSListThrowingMove&&) noexcept(false) {}
		FixedSListThrowingMove& operator=(const FixedSListThrowingMove&) noexcept(false) { return *this; }
		FixedSListThrowingMove& operator=(FixedSListThrowingMove&&) noexcept(false) { return *this; }
		bool operator<(const FixedSListThrowingMove&) const noexcept { return false; }
	};
	typedef fixed_slist<FixedSListThrowingMove, 8, false> FixedSListNoexceptT;
	typedef fixed_slist<int, 8, true> FixedSListNoexceptO;
	static_assert(noexcept(eastl::declval<FixedSListNoexcept&>().splice(eastl::declval<FixedSListNoexcept::const_iterator>(), eastl::declval<FixedSListNoexcept&>())), "fixed_slist::splice without overflow must be noexcept");
	static_assert(noexcept(eastl::declval<FixedSListNoexcept&>().splice(eastl::declval<FixedSListNoexcept::const_iterator>(), eastl::declval<FixedSListNoexcept&&>(), eastl::declval<FixedSListNoexcept::const_iterator>())), "fixed_slist::splice without overflow must be noexcept");
	static_assert(noexcept(eastl::declval<FixedSListNoexcept&>().splice(eastl::declval<FixedSListNoexcept::const_iterator>(), eastl::declval<FixedSListNoexcept&>(), eastl::declval<FixedSListNoexcept::const_iterator>(), eastl::declval<FixedSListNoexcept::const_iterator>())), "fixed_slist::splice without overflow must be noexcept");
	static_assert(!noexcept(eastl::declval<FixedSListNoexceptT&>().splice(eastl::declval<FixedSListNoexceptT::const_iterator>(), eastl::declval<FixedSListNoexceptT&>())), "moving these elements may throw");
	static_assert(!noexcept(eastl::declval<FixedSListNoexceptO&>().splice(eastl::declval<FixedSListNoexceptO::const_iterator>(), eastl::declval<FixedSListNoexceptO&>())), "with overflow, splice may allocate");
	static_assert(noexcept(eastl::declval<FixedSListNoexcept&>().splice_after(eastl::declval<FixedSListNoexcept::const_iterator>(), eastl::declval<FixedSListNoexcept&>())), "fixed_slist::splice_after without overflow must be noexcept");
	static_assert(noexcept(eastl::declval<FixedSListNoexcept&>().splice_after(eastl::declval<FixedSListNoexcept::const_iterator>(), eastl::declval<FixedSListNoexcept&&>(), eastl::declval<FixedSListNoexcept::const_iterator>())), "fixed_slist::splice_after without overflow must be noexcept");
	static_assert(noexcept(eastl::declval<FixedSListNoexcept&>().splice_after(eastl::declval<FixedSListNoexcept::const_iterator>(), eastl::declval<FixedSListNoexcept&>(), eastl::declval<FixedSListNoexcept::const_iterator>(), eastl::declval<FixedSListNoexcept::const_iterator>())), "fixed_slist::splice_after without overflow must be noexcept");
	static_assert(!noexcept(eastl::declval<FixedSListNoexceptT&>().splice_after(eastl::declval<FixedSListNoexceptT::const_iterator>(), eastl::declval<FixedSListNoexceptT&>())), "moving these elements may throw");
	static_assert(!noexcept(eastl::declval<FixedSListNoexceptO&>().splice_after(eastl::declval<FixedSListNoexceptO::const_iterator>(), eastl::declval<FixedSListNoexceptO&>())), "with overflow, splice_after may allocate");
}

namespace
{
	struct FixedSListNoMoveAssign // Copyable and move constructible, but not move assignable.
	{
		FixedSListNoMoveAssign(int value = 0) : mValue(value) {}
		FixedSListNoMoveAssign(const FixedSListNoMoveAssign&) = default;
		FixedSListNoMoveAssign(FixedSListNoMoveAssign&&) = default;
		FixedSListNoMoveAssign& operator=(const FixedSListNoMoveAssign&) = default;
		FixedSListNoMoveAssign& operator=(FixedSListNoMoveAssign&&) = delete;
		int mValue;
	};
}


int TestFixedSList()
{
	int nErrorCount = 0;

	{
		// The moves only construct the elements, so they needn't be move assignable (they also assigned them).
		fixed_slist<FixedSListNoMoveAssign, 4> a;
		a.push_front(FixedSListNoMoveAssign(2));
		a.push_front(FixedSListNoMoveAssign(1));
		fixed_slist<FixedSListNoMoveAssign, 4> b(eastl::move(a));
		VERIFY(a.empty() && (b.size() == 2) && (b.front().mValue == 1) && (eastl::next(b.begin())->mValue == 2) && b.validate());
		a = eastl::move(b);
		VERIFY(b.empty() && (a.size() == 2) && (a.front().mValue == 1) && (eastl::next(a.begin())->mValue == 2) && a.validate());
	}

	{
		// slist's swap and move assignment keep each fixed_slist's nodes: they exchange or move the elements (they
		// exchanged the allocators, and so the nodes).
		typedef fixed_slist<int, 8, false> BaseOpsFixedSList;
		BaseOpsFixedSList a, b;
		a.push_front(2); a.push_front(1);
		b.push_front(5); b.push_front(4); b.push_front(3);
		BaseOpsFixedSList::base_type& baseA = a;
		baseA.swap(b);
		VERIFY(VerifySequence(a, {3, 4, 5}, "slist::swap") && VerifySequence(b, {1, 2}, "slist::swap") && ElementsInObject(a) && ElementsInObject(b) && a.validate() && b.validate());
		baseA.swap(b);
		VERIFY(VerifySequence(a, {1, 2}, "slist::swap") && VerifySequence(b, {3, 4, 5}, "slist::swap") && ElementsInObject(a) && ElementsInObject(b) && a.validate() && b.validate());
		baseA = eastl::move(static_cast<BaseOpsFixedSList::base_type&>(b));
		VERIFY(VerifySequence(a, {3, 4, 5}, "slist::operator=(slist&&)") && b.empty() && ElementsInObject(a) && a.validate() && b.validate());
		static_assert(!noexcept(baseA.swap(b)), "exchanging the elements may throw");
	}

	{
		// The moves move each element (so move-only elements work) and leave the source empty.
		typedef eastl::fixed_slist<eastl::unique_ptr<int>, 4, false> MoveOnlyFixedSList;
		MoveOnlyFixedSList a;
		a.push_front(eastl::make_unique<int>(1));
		a.push_front(eastl::make_unique<int>(2));
		MoveOnlyFixedSList b(eastl::move(a));
		VERIFY(a.empty() && (b.size() == 2) && (*b.front() == 2));
		MoveOnlyFixedSList c;
		c = eastl::move(b);
		VERIFY(b.empty() && (c.size() == 2) && (*c.front() == 2));
		c.swap(a);
		VERIFY(c.empty() && (a.size() == 2) && (*a.front() == 2));
		static_assert(noexcept(MoveOnlyFixedSList(eastl::declval<MoveOnlyFixedSList&&>())), "fixed_slist(fixed_slist&&) without overflow must be noexcept");
		static_assert(noexcept(eastl::declval<MoveOnlyFixedSList&>() = eastl::declval<MoveOnlyFixedSList&&>()), "fixed_slist::operator=(fixed_slist&&) without overflow must be noexcept");
		static_assert(noexcept(eastl::declval<MoveOnlyFixedSList&>().swap(eastl::declval<MoveOnlyFixedSList&>())), "fixed_slist::swap without overflow must be noexcept");
		static_assert(!noexcept(eastl::fixed_slist<int, 4, true>(eastl::declval<eastl::fixed_slist<int, 4, true>&&>())), "with overflow, moving may allocate");
	}

	{
		fixed_slist<int, 64> list0101;
		VERIFY(list0101.empty());
		VERIFY(list0101.size() == 0);
		VERIFY(list0101.max_size() == 64);

		list0101.push_front(1);
		VERIFY(!list0101.empty());
		VERIFY(list0101.size() == 1);

		list0101.resize(3, 2);
		VERIFY(!list0101.empty());
		VERIFY(list0101.size() == 3);

		fixed_slist<int, 64>::iterator i = list0101.begin();
		VERIFY(*i == 1); ++i;
		VERIFY(*i == 2); ++i;
		VERIFY(*i == 2); ++i;
		VERIFY(i == list0101.end());

		list0101.resize(0);
		VERIFY(list0101.empty());
		VERIFY(list0101.size() == 0);
	}

	{
		fixed_slist<int, 64, true, MallocAllocator> list0101;
		VERIFY(list0101.empty());
		VERIFY(list0101.size() == 0);
		VERIFY(list0101.max_size() == 64);

		list0101.push_front(1);
		VERIFY(!list0101.empty());
		VERIFY(list0101.size() == 1);

		list0101.resize(3, 2);
		VERIFY(!list0101.empty());
		VERIFY(list0101.size() == 3);

		fixed_slist<int, 64>::iterator i = list0101.begin();
		VERIFY(*i == 1); ++i;
		VERIFY(*i == 2); ++i;
		VERIFY(*i == 2); ++i;
		VERIFY(i == list0101.end());

		while(list0101.size() < 64 + 16)
			list0101.push_front(0);

		list0101.resize(0);
		VERIFY(list0101.empty());
		VERIFY(list0101.size() == 0);
	}

	{
		// Test fixed slist with overflow and alignment requirements.
		typedef fixed_slist<Align64, 1, true, CustomAllocator> FixedSListWithAlignment;

		FixedSListWithAlignment fsl;

		Align64 a;

		fsl.push_front(a);
		fsl.push_front(a);
		fsl.push_front(a);
		fsl.push_front(a);
		fsl.push_front(a);
		for (FixedSListWithAlignment::const_iterator it = fsl.begin(); it != fsl.end(); ++it)
		{
			const Align64* ptr = &(*it);
			EATEST_VERIFY((uint64_t)ptr % EASTL_ALIGN_OF(Align64) == 0);
		}
	}

	{
		// bool empty() const
		// bool has_overflowed() const
		// size_type size() const;
		// size_type max_size() const

		// Test a list that has overflow disabled.
		fixed_slist<int, 5, false> listInt5;

		VERIFY(listInt5.max_size() == 5);
		VERIFY(listInt5.size() == 0);
		VERIFY(listInt5.empty());
		VERIFY(!listInt5.has_overflowed());

		listInt5.push_front(37);
		listInt5.push_front(37);
		listInt5.push_front(37);

		VERIFY(listInt5.size() == 3);
		VERIFY(!listInt5.empty());
		VERIFY(!listInt5.has_overflowed());

		listInt5.push_front(37);
		listInt5.push_front(37);

		VERIFY(listInt5.size() == 5);
		VERIFY(!listInt5.empty());
		VERIFY(!listInt5.has_overflowed());

		listInt5.pop_front();

		VERIFY(listInt5.size() == 4);
		VERIFY(!listInt5.empty());
		VERIFY(!listInt5.has_overflowed());
	}


	{
		// bool empty() const
		// bool has_overflowed() const
		// size_type size() const;
		// size_type max_size() const

		// Test a list that has overflow enabled.
		fixed_slist<int, 5, true> listInt5;

		VERIFY(listInt5.max_size() == 5);
		VERIFY(listInt5.size() == 0);
		VERIFY(listInt5.empty());
		VERIFY(!listInt5.has_overflowed());

		listInt5.push_front(37);
		listInt5.push_front(37);
		listInt5.push_front(37);

		VERIFY(listInt5.size() == 3);
		VERIFY(!listInt5.empty());
		VERIFY(!listInt5.has_overflowed());

		listInt5.push_front(37);
		listInt5.push_front(37);

		VERIFY(listInt5.size() == 5);
		VERIFY(!listInt5.empty());
		VERIFY(!listInt5.has_overflowed());

		listInt5.push_front(37);

		VERIFY(listInt5.size() == 6);
		VERIFY(!listInt5.empty());
		VERIFY(listInt5.has_overflowed());

		listInt5.pop_front();

		VERIFY(listInt5.size() == 5);
		VERIFY(!listInt5.empty());
	  //VERIFY(listInt5.has_overflowed());  Disabled because currently has_overflowed can't detect this situation in non-debug builds.
	}


	{
		// fixed_slist(this_type&& x);
		// fixed_slist(this_type&&, const allocator_type&);
		// this_type& operator=(this_type&& x);

		fixed_slist<TestObject, 16> slist3TO33(3, TestObject(33));
		fixed_slist<TestObject, 16> toListA(eastl::move(slist3TO33));
		VERIFY((toListA.size() == 3) && (toListA.front().mX == 33) && (slist3TO33.size() == 0));

		// The following is not as strong a test of this ctor as it could be. A stronger test would be to use IntanceAllocator with different instances.
		fixed_slist<TestObject, 16, true, MallocAllocator> slist4TO44(4, TestObject(44));
		fixed_slist<TestObject, 16, true, MallocAllocator> toListB(eastl::move(slist4TO44), MallocAllocator());
		VERIFY((toListB.size() == 4) && (toListB.front().mX == 44) && (slist4TO44.size() == 0));

		fixed_slist<TestObject, 16, true, MallocAllocator> slist5TO55(5, TestObject(55));
		toListB = eastl::move(slist5TO55);
		VERIFY((toListB.size() == 5) && (toListB.front().mX == 55) && (slist5TO55.size() == 0));
	}


	{
		// template <class... Args>
		// void emplace_front(Args&&... args);

		// template <class... Args>
		// iterator emplace_after(const_iterator position, Args&&... args);

		TestObject::Reset();

		fixed_slist<TestObject, 16> toListA;

		toListA.emplace_front(1, 2, 3); // This uses the TestObject(int x0, int x1, int x2, bool bThrowOnCopy) constructor.
		EATEST_VERIFY((toListA.size() == 1) && (toListA.front().mX == (1+2+3)) && (TestObject::sTOCtorCount == 1));

		toListA.emplace_after(toListA.before_begin(), 3, 4, 5);
		EATEST_VERIFY((toListA.size() == 2) && (toListA.front().mX == (3+4+5)) && (TestObject::sTOCtorCount == 2));


		// This test is similar to the emplace pathway above. 
		TestObject::Reset();

		// void push_front(T&& x);
		// iterator insert(const_iterator position, T&& x);

		fixed_slist<TestObject, 16> toListC;

		toListC.push_front(TestObject(1, 2, 3));
		EATEST_VERIFY((toListC.size() == 1) && (toListC.front().mX == (1+2+3)) && (TestObject::sTOMoveCtorCount == 1));

		toListC.insert_after(toListC.before_begin(), TestObject(3, 4, 5));
		EATEST_VERIFY((toListC.size() == 2) && (toListC.front().mX == (3+4+5)) && (TestObject::sTOMoveCtorCount == 2));
	}


	{
		// slist(std::initializer_list<value_type> ilist, const allocator_type& allocator = EASTL_SLIST_DEFAULT_ALLOCATOR);
		// this_type& operator=(std::initializer_list<value_type>);
		// void assign(std::initializer_list<value_type> ilist);
		// iterator insert_after(iterator position, std::initializer_list<value_type> ilist);
		#if !defined(EA_COMPILER_NO_INITIALIZER_LISTS)
			fixed_slist<int, 8> intList = { 0, 1, 2 };
			EATEST_VERIFY(VerifySequence(intList.begin(), intList.end(), int(), "fixed_slist std::initializer_list", 0, 1, 2, -1));

			intList = { 13, 14, 15 };
			EATEST_VERIFY(VerifySequence(intList.begin(), intList.end(), int(), "fixed_slist std::initializer_list", 13, 14, 15, -1));

			intList.assign({ 16, 17, 18 });
			EATEST_VERIFY(VerifySequence(intList.begin(), intList.end(), int(), "fixed_slist std::initializer_list", 16, 17, 18, -1));

			fixed_slist<int, 8>::iterator it = intList.insert_after(intList.before_begin(), { 14, 15 });
			EATEST_VERIFY(VerifySequence(intList.begin(), intList.end(), int(), "fixed_slist std::initializer_list", 14, 15, 16, 17, 18, -1));
			EATEST_VERIFY(*it == 15); // Note that slist::insert_after returns the last inserted element, not the first as with list::insert.
		#endif
	}


	{
		// Test construction of a container with an overflow allocator constructor argument.
		//
		// GCC 4.4 has a hard time compiling this code correctly in optimized builds as it 
		// omits the increment of the mAllocCount field when calling overflowAllocator.allocate.
		#if defined(EA_COMPILER_GNUC) && (EA_COMPILER_VERSION == 4004)
			MallocAllocator overflowAllocator;
			fixed_slist<int, 64, true, MallocAllocator> c(overflowAllocator);
			c.resize(65);
			VERIFY(c.get_overflow_allocator().mAllocCount == 1); // 1 for overflowing from 64 to 65.
		#else
			MallocAllocator overflowAllocator;
			void* p = overflowAllocator.allocate(1);
			fixed_slist<int, 64, true, MallocAllocator> c(overflowAllocator);
			c.resize(65);
			VERIFY(c.get_overflow_allocator().mAllocCount == 2); // 1 for above, and 1 for overflowing from 64 to 65.
			overflowAllocator.deallocate(p, 1);
		#endif
	}


	{
		// Another fixed_slist's nodes live in its own buffer, so splice and splice_after between two fixed_slists move
		// the elements (slist's require equal allocators). The results must be slist's, which relinks the nodes.
		typedef fixed_slist<int, 8, false> FS; // Without overflow, every node comes from the list's own buffer.
		typedef slist<int> S;

		auto check = [&](auto op)
		{
			FS fa = {0, 1, 2, 3}, fb = {4, 5, 6, 7};
			S  sa = {0, 1, 2, 3}, sb = {4, 5, 6, 7};
			op(fa, fb);
			op(sa, sb);
			VERIFY((fa.size() == sa.size()) && eastl::equal(fa.begin(), fa.end(), sa.begin()));
			VERIFY((fb.size() == sb.size()) && eastl::equal(fb.begin(), fb.end(), sb.begin()));
			VERIFY(fa.validate() && fb.validate());
		};

		check([](auto& a, auto& b) { a.splice(eastl::next(a.begin()), b); });
		check([](auto& a, auto& b) { a.splice(eastl::next(a.begin()), b, eastl::next(b.begin())); });
		check([](auto& a, auto& b) { a.splice(eastl::next(a.begin()), b, eastl::next(b.begin()), eastl::next(b.begin(), 3)); });
		check([](auto& a, auto& b) { a.splice(a.end(), eastl::move(b), b.begin(), b.end()); });
		check([](auto& a, auto& b) { a.splice_after(a.begin(), b); });
		check([](auto& a, auto& b) { a.splice_after(a.begin(), b, eastl::next(b.begin())); });
		check([](auto& a, auto& b) { a.splice_after(a.begin(), b, b.begin(), eastl::next(b.begin(), 2)); });
		check([](auto& a, auto& b) { a.splice_after(eastl::next(a.begin(), 3), eastl::move(b), b.begin()); });
		check([](auto& a, auto&) { a.splice(a.begin(), a, eastl::next(a.begin(), 2)); }); // Within one list.

		typedef fixed_slist<TestObject, 8, false> FT;
		FT a = {TestObject(0), TestObject(1)};
		FT b = {TestObject(10), TestObject(11), TestObject(12)};
		const int64_t copyCount = TestObject::sTOCopyCtorCount;
		const int64_t moveCount = TestObject::sTOMoveCtorCount;
		a.splice_after(a.begin(), b);
		VERIFY((TestObject::sTOMoveCtorCount == moveCount + 3) && (TestObject::sTOCopyCtorCount == copyCount));
		VERIFY((a == FT{TestObject(0), TestObject(10), TestObject(11), TestObject(12), TestObject(1)}) && b.empty());
	}


	// We can't do this, due to how Reset is used above:
	//   EATEST_VERIFY(TestObject::IsClear());
	EATEST_VERIFY(TestObject::sMagicErrorCount == 0);
	TestObject::Reset();


	return nErrorCount;
}










