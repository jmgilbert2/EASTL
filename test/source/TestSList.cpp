/////////////////////////////////////////////////////////////////////////////
// Copyright (c) Electronic Arts Inc. All rights reserved.
/////////////////////////////////////////////////////////////////////////////

#include "EASTLTest.h"
#include <EASTL/slist.h>
#include <EASTL/algorithm.h>
#include <EASTL/unique_ptr.h>
#include <EABase/eabase.h>
#include <EASTL/fixed_allocator.h>

using namespace eastl;


///////////////////////////////////////////////////////////////////////////////
// Exception specifications: slist (and SListIterator) are at least as noexcept as MSVC STL's forward_list.
// EASTL has no allocator_traits and behaves as if propagate_on_container_move_assignment
// and propagate_on_container_swap were true (the allocator is moved/swapped with the nodes),
// so move assignment and swap are unconditionally noexcept.
namespace
{
	struct SListNoexceptThrowing // Copy and move operations may throw.
	{
		SListNoexceptThrowing() {}
		SListNoexceptThrowing(const SListNoexceptThrowing&) {}
		SListNoexceptThrowing(SListNoexceptThrowing&&) noexcept(false) {}
		SListNoexceptThrowing& operator=(const SListNoexceptThrowing&) { return *this; }
		SListNoexceptThrowing& operator=(SListNoexceptThrowing&&) noexcept(false) { return *this; }
	};

	// An allocator whose construction cannot throw, so that the default constructor of the container can be noexcept.
	class SListNothrowAllocator
	{
	public:
		explicit SListNothrowAllocator(const char* = "SListNothrowAllocator") noexcept {}
		SListNothrowAllocator(const SListNothrowAllocator&) noexcept {}
		SListNothrowAllocator(const SListNothrowAllocator&, const char*) noexcept {}
		SListNothrowAllocator& operator=(const SListNothrowAllocator&) noexcept { return *this; }
		void* allocate(size_t n, int = 0) { return ::operator new(n); }
		void* allocate(size_t n, size_t, size_t, int = 0) { return ::operator new(n); }
		void  deallocate(void* p, size_t) noexcept { ::operator delete(p); }
		const char* get_name() const noexcept { return "SListNothrowAllocator"; }
		void        set_name(const char*) noexcept {}

		bool operator==(const SListNothrowAllocator&) const noexcept { return true; }
		bool operator!=(const SListNothrowAllocator&) const noexcept { return false; }
	};

	template <typename T>
	struct SListNoexceptChecks
	{
		typedef eastl::slist<T>                                      S;
		typedef eastl::slist<T, SListNothrowAllocator>               SNA;
		typedef typename S::iterator                                 I;
		typedef typename S::const_iterator                           CI;

		static_assert(noexcept(S(eastl::declval<const typename S::allocator_type&>())), "slist(const allocator_type&) must be noexcept");
		static_assert(noexcept(SNA()), "slist() must be noexcept when the allocator can be default-named without throwing");
		static_assert(noexcept(SNA(eastl::declval<const SListNothrowAllocator&>())), "slist(const allocator_type&) must be noexcept");

		static_assert(noexcept(eastl::declval<S&>() = eastl::declval<S&&>()), "slist::operator=(slist&&) must be noexcept");
		static_assert(noexcept(eastl::declval<S&>().swap(eastl::declval<S&>())), "slist::swap must be noexcept");
		static_assert(noexcept(eastl::swap(eastl::declval<S&>(), eastl::declval<S&>())), "swap(slist&, slist&) must be noexcept");
		static_assert(noexcept(S(eastl::declval<S&&>())), "slist(slist&&) must be noexcept");

		static_assert(noexcept(eastl::declval<S&>().front()), "slist::front must be noexcept");
		static_assert(noexcept(eastl::declval<const S&>().front()), "slist::front const must be noexcept");
		static_assert(noexcept(eastl::declval<S&>().pop_front()), "slist::pop_front must be noexcept");
		static_assert(noexcept(eastl::declval<S&>().erase_after(eastl::declval<CI>())), "slist::erase_after(const_iterator) must be noexcept");
		static_assert(noexcept(eastl::declval<S&>().erase_after(eastl::declval<CI>(), eastl::declval<CI>())), "slist::erase_after(const_iterator, const_iterator) must be noexcept");
		static_assert(noexcept(eastl::declval<S&>().erase(eastl::declval<CI>())), "slist::erase(const_iterator) must be noexcept");
		static_assert(noexcept(eastl::declval<S&>().erase(eastl::declval<CI>(), eastl::declval<CI>())), "slist::erase(const_iterator, const_iterator) must be noexcept");
		static_assert(noexcept(eastl::declval<S&>().previous(eastl::declval<CI>())), "slist::previous must be noexcept");
		static_assert(noexcept(eastl::declval<const S&>().previous(eastl::declval<CI>())), "slist::previous const must be noexcept");
		static_assert(noexcept(eastl::declval<const S&>().validate()), "slist::validate must be noexcept");
		static_assert(noexcept(eastl::declval<const S&>().validate_iterator(eastl::declval<CI>())), "slist::validate_iterator must be noexcept");
		// splice and splice_after relink nodes and require equal allocators (splice_after = MSVC's forward_list).
		static_assert(noexcept(eastl::declval<S&>().splice(eastl::declval<CI>(), eastl::declval<S&>())), "slist::splice(const_iterator, slist&) must be noexcept");
		static_assert(noexcept(eastl::declval<S&>().splice(eastl::declval<CI>(), eastl::declval<S&>(), eastl::declval<CI>())), "slist::splice(const_iterator, slist&, const_iterator) must be noexcept");
		static_assert(noexcept(eastl::declval<S&>().splice(eastl::declval<CI>(), eastl::declval<S&>(), eastl::declval<CI>(), eastl::declval<CI>())), "slist::splice(const_iterator, slist&, const_iterator, const_iterator) must be noexcept");
		static_assert(noexcept(eastl::declval<S&>().splice(eastl::declval<CI>(), eastl::declval<S&&>())), "slist::splice(const_iterator, slist&&) must be noexcept");
		static_assert(noexcept(eastl::declval<S&>().splice(eastl::declval<CI>(), eastl::declval<S&&>(), eastl::declval<CI>())), "slist::splice(const_iterator, slist&&, const_iterator) must be noexcept");
		static_assert(noexcept(eastl::declval<S&>().splice(eastl::declval<CI>(), eastl::declval<S&&>(), eastl::declval<CI>(), eastl::declval<CI>())), "slist::splice(const_iterator, slist&&, const_iterator, const_iterator) must be noexcept");
		static_assert(noexcept(eastl::declval<S&>().splice_after(eastl::declval<CI>(), eastl::declval<S&>())), "slist::splice_after(const_iterator, slist&) must be noexcept");
		static_assert(noexcept(eastl::declval<S&>().splice_after(eastl::declval<CI>(), eastl::declval<S&>(), eastl::declval<CI>())), "slist::splice_after(const_iterator, slist&, const_iterator) must be noexcept");
		static_assert(noexcept(eastl::declval<S&>().splice_after(eastl::declval<CI>(), eastl::declval<S&>(), eastl::declval<CI>(), eastl::declval<CI>())), "slist::splice_after(const_iterator, slist&, const_iterator, const_iterator) must be noexcept");
		static_assert(noexcept(eastl::declval<S&>().splice_after(eastl::declval<CI>(), eastl::declval<S&&>())), "slist::splice_after(const_iterator, slist&&) must be noexcept");
		static_assert(noexcept(eastl::declval<S&>().splice_after(eastl::declval<CI>(), eastl::declval<S&&>(), eastl::declval<CI>())), "slist::splice_after(const_iterator, slist&&, const_iterator) must be noexcept");
		static_assert(noexcept(eastl::declval<S&>().splice_after(eastl::declval<CI>(), eastl::declval<S&&>(), eastl::declval<CI>(), eastl::declval<CI>())), "slist::splice_after(const_iterator, slist&&, const_iterator, const_iterator) must be noexcept");

		// SListIterator
		static_assert(noexcept(I()), "SListIterator() must be noexcept");
		static_assert(noexcept(CI()), "SListIterator() must be noexcept");
		static_assert(noexcept(CI(eastl::declval<const I&>())), "const_iterator(const iterator&) must be noexcept");
		static_assert(noexcept(*eastl::declval<const I&>()), "SListIterator::operator* must be noexcept");
		static_assert(noexcept(eastl::declval<const I&>().operator->()), "SListIterator::operator-> must be noexcept");
		static_assert(noexcept(++eastl::declval<I&>()), "SListIterator::operator++() must be noexcept");
		static_assert(noexcept(eastl::declval<I&>()++), "SListIterator::operator++(int) must be noexcept");
		static_assert(noexcept(eastl::declval<const I&>() == eastl::declval<const I&>()), "SListIterator operator== must be noexcept");
		static_assert(noexcept(eastl::declval<const I&>() != eastl::declval<const I&>()), "SListIterator operator!= must be noexcept");
		static_assert(noexcept(eastl::declval<const I&>() == eastl::declval<const CI&>()), "iterator == const_iterator must be noexcept");
		static_assert(noexcept(eastl::declval<const CI&>() != eastl::declval<const I&>()), "const_iterator != iterator must be noexcept");
	};

	template struct SListNoexceptChecks<int>;
	template struct SListNoexceptChecks<SListNoexceptThrowing>;
}



/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
struct TestObj
{
	TestObj() : mI(0), mMoveCtor(0), mCopyCtor(0) {} 
	explicit TestObj(int i) : mI(i), mMoveCtor(0), mCopyCtor(0) {}
	explicit TestObj(int a, int b, int c, int d) : mI(a+b+c+d), mMoveCtor(0), mCopyCtor(0) {}

	TestObj(TestObj&& other)
	{
		mI = other.mI;
		mMoveCtor = other.mMoveCtor;
		mCopyCtor = other.mCopyCtor;
		mMoveCtor++;
	}

	TestObj(const TestObj& other)
	{
		mI = other.mI;
		mMoveCtor = other.mMoveCtor;
		mCopyCtor = other.mCopyCtor;
		mCopyCtor++;
	}

	TestObj& operator=(const TestObj& other) 
	{
		mI = other.mI;
		mMoveCtor = other.mMoveCtor;
		mCopyCtor = other.mCopyCtor;
		return *this;
	}

	int mI;
	int mMoveCtor;
	int mCopyCtor;
};


/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// TestSList
///////////////////////////////////////////////////////////////////////////////
// swap and move assignment with unequal allocators: like vector, the allocators are exchanged along with
// the nodes, no element is copied, and every node is still freed by the allocator that allocated it.
namespace
{
	struct SListCopyCounted
	{
		SListCopyCounted(int i = 0) : mI(i) {}
		SListCopyCounted(const SListCopyCounted& x) : mI(x.mI) { ++sCopies; }
		SListCopyCounted(SListCopyCounted&& x) noexcept : mI(x.mI) {}
		SListCopyCounted& operator=(const SListCopyCounted& x) { mI = x.mI; ++sCopies; return *this; }
		SListCopyCounted& operator=(SListCopyCounted&& x) noexcept { mI = x.mI; return *this; }

		int        mI;
		static int sCopies;
	};
	int SListCopyCounted::sCopies = 0;

	typedef eastl::slist<SListCopyCounted, InstanceAllocator> UnequalAllocatorSList;

	bool SListHolds(const UnequalAllocatorSList& l, std::initializer_list<int> expected)
	{
		if(l.size() != expected.size())
			return false;
		UnequalAllocatorSList::const_iterator it = l.begin();
		for(int e : expected)
		{
			if((it++)->mI != e)
				return false;
		}
		return true;
	}

	int TestSListUnequalAllocators()
	{
		int nErrorCount = 0;

		{   // swap
			UnequalAllocatorSList a({ 1, 2, 3 }, InstanceAllocator(1));
			UnequalAllocatorSList b({ 4, 5 }, InstanceAllocator(2));
			SListCopyCounted::sCopies = 0;

			a.swap(b);
			EATEST_VERIFY(SListHolds(a, { 4, 5 }) && SListHolds(b, { 1, 2, 3 }));
			EATEST_VERIFY(a.get_allocator().mInstanceId == 2 && b.get_allocator().mInstanceId == 1);
			EATEST_VERIFY(a.validate() && b.validate());

			eastl::swap(a, b);
			EATEST_VERIFY(SListHolds(a, { 1, 2, 3 }) && SListHolds(b, { 4, 5 }));
			EATEST_VERIFY(a.get_allocator().mInstanceId == 1 && b.get_allocator().mInstanceId == 2);

			EATEST_VERIFY(SListCopyCounted::sCopies == 0); // No element was copied.
		}

		{   // move assignment
			UnequalAllocatorSList a({ 1, 2, 3 }, InstanceAllocator(1));
			UnequalAllocatorSList b({ 4, 5 }, InstanceAllocator(2));
			SListCopyCounted::sCopies = 0;

			a = eastl::move(b);
			EATEST_VERIFY(SListHolds(a, { 4, 5 }));
			EATEST_VERIFY(a.get_allocator().mInstanceId == 2);
			EATEST_VERIFY(a.validate() && b.validate());
			EATEST_VERIFY(SListCopyCounted::sCopies == 0); // No element was copied.
		}

		EATEST_VERIFY_MSG(InstanceAllocator::reset_all(), "slist nodes should be deallocated by the allocator that allocated them.");

		return nErrorCount;
	}
}


///////////////////////////////////////////////////////////////////////////////
// slist(slist&&, const allocator_type&) constructs with the given allocator. With equal allocators it takes x's
// nodes; with unequal allocators it moves x's elements one by one into nodes from the given allocator and
// leaves x empty and valid.
namespace
{
	int TestSListAllocatorExtendedMoveConstructor()
	{
		int nErrorCount = 0;

		{   // Unequal allocators: the elements are moved (not copied) into nodes allocated by the given allocator.
			UnequalAllocatorSList x({ 1, 2, 3 }, InstanceAllocator(1));
			SListCopyCounted::sCopies = 0;

			UnequalAllocatorSList y(eastl::move(x), InstanceAllocator(2));
			EATEST_VERIFY(SListHolds(y, { 1, 2, 3 }));
			EATEST_VERIFY(y.get_allocator().mInstanceId == 2);
			EATEST_VERIFY(x.empty() && x.validate() && y.validate());
			EATEST_VERIFY(x.get_allocator().mInstanceId == 1);
			EATEST_VERIFY(SListCopyCounted::sCopies == 0);
		}

		{   // Equal allocators: x's nodes are taken, no element is moved or copied.
			UnequalAllocatorSList x({ 1, 2, 3 }, InstanceAllocator(1));
			const SListCopyCounted* const p = &x.front();
			SListCopyCounted::sCopies = 0;

			UnequalAllocatorSList y(eastl::move(x), InstanceAllocator(1));
			EATEST_VERIFY(SListHolds(y, { 1, 2, 3 }));
			EATEST_VERIFY(&y.front() == p);
			EATEST_VERIFY(y.get_allocator().mInstanceId == 1);
			EATEST_VERIFY(x.empty() && x.validate() && y.validate());
			EATEST_VERIFY(SListCopyCounted::sCopies == 0);
		}

		EATEST_VERIFY_MSG(InstanceAllocator::reset_all(), "slist nodes should be deallocated by the allocator that allocated them.");

		return nErrorCount;
	}
}


int TestSList()
{
	int nErrorCount = 0;

	nErrorCount += TestSListUnequalAllocators();
	nErrorCount += TestSListAllocatorExtendedMoveConstructor();

	// slist();
	{
		slist<int> list;
		VERIFY(list.empty());
		VERIFY(list.size() == 0);
	}

	// slist(const allocator_type& allocator);
	{ 
		MallocAllocator::reset_all();

		VERIFY(MallocAllocator::mAllocCountAll == 0);
		slist<int, MallocAllocator> list;
		list.resize(100, 42);
		VERIFY(MallocAllocator::mAllocCountAll == 100);
	}

	// explicit slist(size_type n, const allocator_type& allocator = EASTL_SLIST_DEFAULT_ALLOCATOR);
	{
		slist<int> list(100);
		VERIFY(list.size() == 100);
		VERIFY(!list.empty());
	}

	// slist(size_type n, const value_type& value, const allocator_type& allocator = EASTL_SLIST_DEFAULT_ALLOCATOR);
	{
		slist<int> list(32, 42);
		VERIFY(list.size() == 32);
		VERIFY(list.front() == 42);
		VERIFY(!list.empty());
	}

	// slist(const this_type& x);
	{
		slist<int> list1;
		list1.resize(100, 42);

		VERIFY(!list1.empty());
		slist<int> list2(list1);
		VERIFY(!list2.empty());
		VERIFY(list1 == list2);
	}
	
	// slist(std::initializer_list<value_type> ilist, const allocator_type& allocator = EASTL_SLIST_DEFAULT_ALLOCATOR);
	{
	#if !defined(EA_COMPILER_NO_INITIALIZER_LISTS)
		slist<int> list1({1,2,3,4,5,6,7,8});
		VERIFY(!list1.empty());
		VERIFY(list1.size() == 8);
	#endif
	}

	// slist(this_type&& x);
	{
		slist<int> list1; 
		list1.resize(100,42);

		slist<int> list2(eastl::move(list1));

		VERIFY(list1.empty());
		VERIFY(!list2.empty());
		VERIFY(list1 != list2);
	}
	
	// slist(this_type&& x, const allocator_type& allocator);
	{ } 

	// slist(InputIterator first, InputIterator last); 
	{
		slist<int> list1; 
		list1.resize(100, 42);
		VERIFY(!list1.empty());

		slist<int> list2(list1.begin(), list1.end());
		VERIFY(!list2.empty());
		VERIFY(list1 == list2);
	}

	// this_type& operator=(const this_type& x);
	{
		slist<int> list1;
		list1.resize(100, 42);
		VERIFY(!list1.empty());

		slist<int> list2 = list1;
		VERIFY(!list2.empty());
		VERIFY(list1 == list2);
	}

	// this_type& operator=(std::initializer_list<value_type>);
	{
		slist<int> list1 = {1,2,3,4,5,6,7,8};
		VERIFY(!list1.empty());
	}

	// this_type& operator=(this_type&& x);
	{
		slist<int> list1;
		list1.resize(100, 42);
		slist<int> list2 = eastl::move(list1);

		VERIFY(list1.empty());
		VERIFY(!list2.empty());
		VERIFY(list1 != list2);
	}

	// void swap(this_type& x);
	{
		slist<int> list1;
		list1.resize(8, 37);

		slist<int> list2; 
		VERIFY(!list1.empty());
		VERIFY(list1.size() == 8);
		VERIFY(list2.empty());

		list2.swap(list1);

		VERIFY(list1.empty());
		VERIFY(!list2.empty());
	}

	// void assign(size_type n, const value_type& value);
	{
		slist<int> list1;
		list1.assign(100, 42);

		VERIFY(!list1.empty());
		VERIFY(list1.size() == 100);

		for(auto& e : list1)
			VERIFY(e == 42);
	}

	// void assign(std::initializer_list<value_type> ilist);
	{
	#if !defined(EA_COMPILER_NO_INITIALIZER_LISTS)
		slist<int> list1;
		list1.assign({1,2,3,4,5,6,7,8});

		VERIFY(!list1.empty());
		VERIFY(list1.size() == 8);

		auto i = eastl::begin(list1);
		VERIFY(*i == 1); i++;
		VERIFY(*i == 2); i++;
		VERIFY(*i == 3); i++;
		VERIFY(*i == 4); i++;
		VERIFY(*i == 5); i++;
		VERIFY(*i == 6); i++;
		VERIFY(*i == 7); i++;
		VERIFY(*i == 8); i++;
		VERIFY(i == eastl::end(list1));
	#endif
	}

	// void assign(InputIterator first, InputIterator last);
	{
		slist<int> list1;
		list1.resize(100, 42);
		VERIFY(!list1.empty());

		slist<int> list2;
		list2.assign(list1.begin(), list1.end());
		VERIFY(!list2.empty());
		VERIFY(list1 == list2);
	}

	// iterator       begin() EA_NOEXCEPT;
	// const_iterator begin() const EA_NOEXCEPT;
	// const_iterator cbegin() const EA_NOEXCEPT;
	{
		slist<int> list1;
		list1.resize(100, 1);
		VERIFY(!list1.empty());

		const auto ci = list1.begin();
		auto i        = list1.begin();
		auto ci2      = list1.cbegin();

		VERIFY(*i   == 1);
		VERIFY(*ci  == 1);
		VERIFY(*ci2 == 1);
	}

	// iterator       end() EA_NOEXCEPT;
	// const_iterator end() const EA_NOEXCEPT;
	// const_iterator cend() const EA_NOEXCEPT;
	{
		slist<int> list1;
		list1.resize(100, 42);
		VERIFY(!list1.empty());

		const auto ci = list1.end();
		auto i = list1.end();
		auto ci2 = list1.cend();

		VERIFY(i == eastl::end(list1));
		VERIFY(ci == eastl::end(list1));
		VERIFY(ci2 == eastl::end(list1));
	}

	// iterator       before_begin() EA_NOEXCEPT;
	// const_iterator before_begin() const EA_NOEXCEPT;
	// const_iterator cbefore_begin() const EA_NOEXCEPT;
	// iterator        previous(const_iterator position);
	// const_iterator  previous(const_iterator position) const;
	{
		slist<int> list1;

		auto b = list1.begin();
		auto prev = list1.previous(b);

		VERIFY(prev == list1.before_begin());
	}

	// reference       front();
	// const_reference front() const;
	{
		slist<int> list1;
		list1.resize(100, 1);

		VERIFY(list1.begin() == eastl::begin(list1));
		VERIFY(list1.front() == 1);

		const slist<int> clist1(list1); 
		VERIFY(clist1.front() == 1);
		VERIFY(list1.validate());
		VERIFY(clist1.validate());
	}


	//     void emplace_front(Args&&... args);
	{
		slist<TestObj> list1;
		VERIFY(list1.emplace_front(42).mI == 42);
		VERIFY(list1.front().mI == 42);
		VERIFY(list1.front().mCopyCtor == 0);
		VERIFY(list1.front().mMoveCtor == 0);
		VERIFY(list1.size() == 1);
		VERIFY(list1.validate());

		VERIFY(list1.emplace_front(1,2,3,4).mI == (1 + 2 + 3 + 4));
		VERIFY(list1.front().mCopyCtor == 0);
		VERIFY(list1.front().mMoveCtor == 0);
		VERIFY(list1.front().mI == (1+2+3+4));
		VERIFY(list1.size() == 2);
		VERIFY(list1.validate());
	}

	// void      push_front(const value_type& value);
	// reference push_front();
	// void      push_front(value_type&& value);
	{
		slist<TestObj> list1;
		list1.push_front(TestObj(42));
		VERIFY(list1.front().mI == 42);
		VERIFY(list1.front().mCopyCtor == 0);
		VERIFY(list1.front().mMoveCtor == 1);
		VERIFY(list1.size() == 1);

		list1.push_front();
		VERIFY(list1.front().mCopyCtor == 0);
		VERIFY(list1.front().mMoveCtor == 0);
		VERIFY(list1.front().mI == 0);
		VERIFY(list1.size() == 2);

		list1.push_front().mI = 1492;
		VERIFY(list1.front().mI == 1492);
		VERIFY(list1.validate());
	}

	// void pop_front();
	{
		slist<int> list1;
		list1.push_front(4);
		list1.push_front(3);
		list1.push_front(2);
		list1.push_front(1);

		list1.pop_front();
		VERIFY(list1.front() == 2);
		VERIFY(list1.size()  == 3);
		VERIFY(list1.validate());

		list1.pop_front();
		VERIFY(list1.front() == 3);
		VERIFY(list1.size()  == 2);
		VERIFY(list1.validate());

		list1.pop_front();
		VERIFY(list1.front() == 4);
		VERIFY(list1.size()  == 1);
		VERIFY(list1.validate());
	}

	// bool empty() const EA_NOEXCEPT;
	// size_type size() const EA_NOEXCEPT;
	{
		slist<int> list1;
		VERIFY(list1.empty());
		VERIFY(list1.size() == 0);
		VERIFY(list1.validate());

		list1.push_front(42);
		VERIFY(!list1.empty());
		VERIFY(list1.size() == 1);
		VERIFY(list1.validate());

		list1.pop_front();
		VERIFY(list1.empty());
		VERIFY(list1.size() == 0);
		VERIFY(list1.validate());
	}


	// void resize(size_type n, const value_type& value);
	// void resize(size_type n);
	{
		slist<int> list1;
		VERIFY(list1.empty());
		list1.resize(100, 42);
		VERIFY(list1.front() == 42);
		VERIFY(!list1.empty());
		VERIFY(list1.size() == 100);
		VERIFY(list1.validate());

		slist<int> list2;
		VERIFY(list2.empty());
		list2.resize(100);
		VERIFY(!list2.empty());
		VERIFY(list2.size() == 100);
		VERIFY(list2.validate());
	}

	// iterator insert(const_iterator position);
	// iterator insert(const_iterator position, const value_type& value);
	// void     insert(const_iterator position, size_type n, const value_type& value);
	{
		static const int MAGIC_VALUE = 4242;
		struct TestVal
		{
			TestVal() : mV(MAGIC_VALUE) {}
			TestVal(int v) : mV(v) {}
			operator int() { return mV; }
			int mV;
		};

		slist<TestVal> list1;
		VERIFY(list1.empty());

		auto insert_iter = eastl::begin(list1);
		list1.insert(insert_iter);
		VERIFY(list1.size() == 1);
		VERIFY(!list1.empty());
		VERIFY(list1.validate());

		list1.insert(insert_iter, 42);
		VERIFY(list1.size() == 2);
		VERIFY(!list1.empty());
		VERIFY(list1.front() == MAGIC_VALUE);
		VERIFY(list1.validate());


		list1.insert(insert_iter, 43);
		VERIFY(list1.size() == 3);
		VERIFY(!list1.empty());
		VERIFY(list1.front() == MAGIC_VALUE);
		VERIFY(list1.validate());
	}

	// template <typename InputIterator>
	// void insert(const_iterator position, InputIterator first, InputIterator last);
	{
		slist<int> list1;
		VERIFY(list1.empty());
		list1.resize(100, 42);
		VERIFY(list1.size() == 100);
		VERIFY(!list1.empty());
		VERIFY(list1.validate());

		slist<int> list2;
		list2.resize(400, 24);
		VERIFY(list2.size() == 400);
		VERIFY(!list2.empty());
		VERIFY(list1.validate());

		list1.insert(eastl::end(list1), eastl::begin(list2), eastl::end(list2)); // [42,42,42,...,42, | 24,24,24,24...]
		VERIFY(!list1.empty());
		VERIFY(list1.size() == 500);
		VERIFY(list1.front() == 42);
		VERIFY(list1.validate());

		auto boundary_iter = list1.begin();
		eastl::advance(boundary_iter, 100); // move to insertation point
		VERIFY(*boundary_iter == 24);
		VERIFY(list1.validate());
	}


	// Returns an iterator pointing to the last inserted element, or position if insertion count is zero.
	// iterator insert_after(const_iterator position);
	// iterator insert_after(const_iterator position, const value_type& value);
	// iterator insert_after(const_iterator position, size_type n, const value_type& value);
	// iterator insert_after(const_iterator position, std::initializer_list<value_type> ilist);
	{
		slist<int> list1;
		VERIFY(list1.empty());
		list1.push_front();

		list1.insert_after(list1.begin());
		VERIFY(!list1.empty());
		VERIFY(list1.size() == 2);
		VERIFY(list1.validate());

		list1.insert_after(list1.begin(), 43);
		VERIFY(list1.size() == 3);
		VERIFY(list1.validate());

		list1.insert_after(list1.begin(), 10, 42);
		VERIFY(list1.size() == 13);
		VERIFY(eastl::count_if(list1.begin(), list1.end(), [](int i) { return i == 42; }) == 10);
		VERIFY(list1.validate());

		list1.insert_after(list1.begin(), {1,2,3,4,5,6,7,8,9,0});
		VERIFY(list1.size() == 23);
		VERIFY(list1.validate());
	}

	// iterator insert_after(const_iterator position, value_type&& value);
	{
		slist<TestObj> list1;
		VERIFY(list1.empty());
		list1.push_front();

		auto inserted = list1.insert_after(list1.begin(), TestObj(42));
		VERIFY(!list1.empty());
		VERIFY((*inserted).mCopyCtor == 0);
		VERIFY((*inserted).mMoveCtor == 1);
	}

	// iterator insert_after(const_iterator position, InputIterator first, InputIterator last);
	{
		slist<int> list1 = {0,1,2,3,4};
		slist<int> list2 = {9,8,7,6,5};
		list1.insert_after(list1.begin(), list2.begin(), list2.end());
		VERIFY(list1 == slist<int>({0,9,8,7,6,5,1,2,3,4}));
	}

	// iterator emplace_after(const_iterator position, Args&&... args);
	// iterator emplace_after(const_iterator position, value_type&& value);
	// iterator emplace_after(const_iterator position, const value_type& value);
	{
		slist<TestObj> list1;
		list1.emplace_after(list1.before_begin(), 42);
		VERIFY(list1.front().mI == 42);
		VERIFY(list1.front().mCopyCtor == 0);
		VERIFY(list1.front().mMoveCtor == 0);
		VERIFY(list1.size() == 1);
		VERIFY(list1.validate());

		list1.emplace_after(list1.before_begin(),1,2,3,4);
		VERIFY(list1.front().mCopyCtor == 0);
		VERIFY(list1.front().mMoveCtor == 0);
		VERIFY(list1.front().mI == (1+2+3+4));
		VERIFY(list1.size() == 2);
		VERIFY(list1.validate());
	}

	// iterator erase(const_iterator position);
	// iterator erase(const_iterator first, const_iterator last);
	{
		slist<int> list1 = {0,1,2,3,4,5,6,7};

		auto p = list1.begin();
		p++; p++; p++;

		list1.erase(p);
		VERIFY(list1 == slist<int>({0,1,2,4,5,6,7}));

		list1.erase(list1.begin(), list1.end());
		VERIFY(list1 == slist<int>({}));
		VERIFY(list1.size() == 0);
		VERIFY(list1.empty());
	}

	// iterator erase_after(const_iterator position);
	// iterator erase_after(const_iterator before_first, const_iterator last);
	{
		slist<int> list1 = {0,1,2,3,4,5,6,7};
		auto p = list1.begin();

		list1.erase_after(p);
		VERIFY(list1 == slist<int>({0,2,3,4,5,6,7}));
		VERIFY(list1.validate());

		list1.erase_after(p);
		VERIFY(list1 == slist<int>({0,3,4,5,6,7}));
		VERIFY(list1.validate());

		list1.erase_after(p);
		VERIFY(list1 == slist<int>({0,4,5,6,7}));
		VERIFY(list1.validate());

		list1.erase_after(p, list1.end());
		VERIFY(list1 == slist<int>({0}));
		VERIFY(list1.validate());
	}

	// void clear();
	{
		slist<int> list1;
		list1.resize(100, 42);
		VERIFY(!list1.empty());
		VERIFY(list1.size() == 100);
		VERIFY(list1.validate());

		list1.clear();
		VERIFY(list1.empty());
		VERIFY(list1.size() == 0);
		VERIFY(list1.validate());
	}

	// void reset_lose_memory();    
	{
		typedef eastl::slist<int, fixed_allocator> SIntList;
		typedef SIntList::node_type                SIntListNode;
		const size_t  kBufferCount = 100;
		SIntListNode  buffer1[kBufferCount];
		SIntList      list1;
		const size_t  kAlignOfSIntListNode = EA_ALIGN_OF(SIntListNode);
		list1.get_allocator().init(buffer1, sizeof(buffer1), sizeof(SIntListNode), kAlignOfSIntListNode);

		VERIFY(list1.empty());
		VERIFY(list1.size() == 0);
		VERIFY(list1.validate());

		list1.resize(kBufferCount, 42);
		VERIFY(!list1.empty());
		VERIFY(list1.size() == kBufferCount);
		VERIFY(list1.validate());

		list1.reset_lose_memory();
		VERIFY(list1.empty());
		VERIFY(list1.size() == 0);
		VERIFY(list1.validate());
	}

	// void remove(const value_type& value);
	{
		slist<int> list1 = {0,1,2,3,4};
		slist<int> list2 = {0,1,3,4};

		list1.remove(2);

		VERIFY(list1 == list2);
		VERIFY(list1.validate());
		VERIFY(list2.validate());
	}

	// void remove_if(Predicate predicate);
	{
		slist<int> list1;
		list1.resize(100, 42);
		VERIFY(list1.size() == 100);
		VERIFY(list1.validate());

		list1.remove_if([](int i) { return i == 1234; }); // intentionally remove nothing.
		VERIFY(list1.size() == 100);
		VERIFY(list1.validate());

		list1.remove_if([](int i) { return i == 42; });
		VERIFY(list1.size() == 0);
		VERIFY(list1.validate());
	}

	// void reverse() EA_NOEXCEPT;
	{
		slist<int> list1 = {0,1,2,3,4};
		slist<int> list2 = {4,3,2,1,0};
		VERIFY(list1 != list2);

		list1.reverse();
		VERIFY(list1 == list2);
	}

	// void splice(const_iterator position, this_type& x);
	// void splice(const_iterator position, this_type& x, const_iterator i);
	// void splice(const_iterator position, this_type& x, const_iterator first, const_iterator last);
	{
		slist<int> valid = {0,1,2,3,4,5,6,7};	
		{
			slist<int> list1 = {0,1,2,3};
			slist<int> list2 = {4,5,6,7};
			list1.splice(list1.end(), list2);

			VERIFY(list1 == valid);
			VERIFY(list1.validate());
		}
		{
			slist<int> list1 = {0,1,2,3};
			slist<int> list2 = {4,5,6,7};

			list1.splice(list1.begin(), list2, list2.begin());
			VERIFY(list1 == slist<int>({4,0,1,2,3}));
			VERIFY(list2 == slist<int>({5,6,7}));

			list1.splice(list1.begin(), list2, list2.begin());
			VERIFY(list1 == slist<int>({5,4,0,1,2,3}));
			VERIFY(list2 == slist<int>({6,7}));

			list1.splice(list1.begin(), list2, list2.begin());
			VERIFY(list1 == slist<int>({6,5,4,0,1,2,3}));
			VERIFY(list2 == slist<int>({7}));

			list1.splice(list1.begin(), list2, list2.begin());
			VERIFY(list1 == slist<int>({7,6,5,4,0,1,2,3}));
			VERIFY(list2 == slist<int>({}));

			VERIFY(list1.validate());
			VERIFY(list2.validate());
		}
	}

	// void splice(const_iterator position, this_type&& x);
	// void splice(const_iterator position, this_type&& x, const_iterator i);
	// void splice(const_iterator position, this_type&& x, const_iterator first, const_iterator last);
	{
		{
			slist<int> list1 = {0,1,2,3};
			slist<int> list2 = {4,5,6,7};	

			list1.splice(list1.begin(), eastl::move(list2));
			VERIFY(list1 == slist<int>({4,5,6,7,0,1,2,3}));
		}
		{
			slist<int> list1 = {0,1,2,3};
			slist<int> list2 = {4,5,6,7};	

			list1.splice(list1.begin(), eastl::move(list2), list2.begin());
			VERIFY(list1 == slist<int>({4,0,1,2,3}));
		}
		{
			slist<int> list1 = {0,1,2,3};
			slist<int> list2 = {4,5,6,7};	

			auto b = list2.begin();
			auto e = list2.end();
			e = list2.previous(e);
			e = list2.previous(e);

			list1.splice(list1.begin(), eastl::move(list2), b, e);
			VERIFY(list1 == slist<int>({4,5,0,1,2,3}));
		}
	}

	// void splice_after(const_iterator position, this_type& x);
	// void splice_after(const_iterator position, this_type& x, const_iterator i);
	// void splice_after(const_iterator position, this_type& x, const_iterator first, const_iterator last);
	{
		slist<int> list1 = {0,1,2,3};	
		slist<int> list2 = {4,5,6,7};	

		list1.splice_after(list1.begin(), list2);
		VERIFY(list1 == slist<int>({0,4,5,6,7,1,2,3}));
		VERIFY(list1.validate());
		VERIFY(list2.validate());
	}

	// void splice_after(const_iterator position, this_type&& x);
	// void splice_after(const_iterator position, this_type&& x, const_iterator i);
	// void splice_after(const_iterator position, this_type&& x, const_iterator first, const_iterator last);
	{
		{
			slist<int> list1 = {0,1,2,3};
			slist<int> list2 = {4,5,6,7};	

			list1.splice_after(list1.begin(), eastl::move(list2));
			VERIFY(list1 == slist<int>({0,4,5,6,7,1,2,3}));
		}
		{
			slist<int> list1 = {0,1,2,3};
			slist<int> list2 = {4,5,6,7};	

			list1.splice_after(list1.begin(), eastl::move(list2), list2.begin()); // Moves the element after list2.begin(), like std::forward_list.
			VERIFY(list1 == slist<int>({0,5,1,2,3}));
			VERIFY(list2 == slist<int>({4,6,7}));
			VERIFY(list1.validate() && list2.validate());
		}
		{
			slist<int> list1 = {0,1,2,3};

			list1.splice_after(list1.begin(), list1, list1.begin());                 // position is i: no effect.
			list1.splice_after(eastl::next(list1.begin()), list1, list1.begin());    // position is the element after i: no effect.
			VERIFY(list1 == slist<int>({0,1,2,3}));
			list1.splice_after(eastl::next(list1.begin(), 2), list1, list1.begin()); // Moves 1 after 2.
			VERIFY(list1 == slist<int>({0,2,1,3}));
			VERIFY(list1.validate());
		}
		{
			slist<int> list1 = {0,1,2,3};
			slist<int> list2 = {4,5,6,7};	

			auto b = list2.begin();
			auto e = list2.end();
			e = list2.previous(e);
			e = list2.previous(e);

			list1.splice_after(list1.begin(), eastl::move(list2), b, e); // Moves the elements in (b, e), like std::forward_list.
			VERIFY(list1 == slist<int>({0,5,1,2,3}));
			VERIFY(list2 == slist<int>({4,6,7}));
			VERIFY(list1.validate() && list2.validate());
		}
		{
			slist<int> list1 = {0,1,2,3};
			slist<int> list2 = {4,5,6,7};

			list1.splice_after(list1.begin(), list2, list2.begin(), list2.end()); // Everything after the first element.
			VERIFY(list1 == slist<int>({0,5,6,7,1,2,3}));
			VERIFY(list2 == slist<int>({4}));
			list1.splice_after(list1.begin(), list2, list2.begin(), list2.end()); // (first, last) is empty.
			VERIFY(list2 == slist<int>({4}));
			VERIFY(list1.validate() && list2.validate());
		}
	}

	// size_type unique();
	{
		slist<int> ref = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9 };
		slist<int> a = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 2, 3, 3, 3,
							  4, 4, 4, 4, 4, 4, 4, 5, 5, 5, 5, 6, 7, 8, 9, 9, 9, 9, 9, 9, 9, 9 };
		VERIFY(a.unique() == 34);
		VERIFY(a == ref);
	}

	// size_type unique(BinaryPredicate);
	{
		static bool bBreakComparison;
		struct A
		{
			int mValue;
			bool operator==(const A& other) const { return bBreakComparison ? false : mValue == other.mValue; }
		};

		slist<A> ref = { {0}, {1}, {2}, {3}, {4}, {5}, {6}, {7}, {8}, {9} };
		slist<A> a = { {0}, {0}, {0}, {0}, {0}, {0}, {1}, {2}, {2}, {2}, {2}, {3}, {4}, {5},
							{5}, {5}, {5}, {5}, {6}, {7}, {7}, {7}, {7}, {8}, {9}, {9}, {9} };

		bBreakComparison = true;
		VERIFY(a.unique() == 0); // noop because broken comparison operator
		VERIFY(a != ref);

		VERIFY(a.unique([](const A& lhs, const A& rhs) { return lhs.mValue == rhs.mValue; }) == 17);

		bBreakComparison = false;
		VERIFY(a == ref);
	}

	// void sort();
	{
		slist<int> list1 = {0, 1, 2, 2, 2, 3, 4, 5, 6, 7, 8, 9, 9, 8, 7, 6, 5, 4, 3, 2, 2, 2, 1, 0};
		VERIFY(!eastl::is_sorted(eastl::begin(list1), eastl::end(list1)));
		VERIFY(list1.validate());

		list1.sort();

		VERIFY(eastl::is_sorted(eastl::begin(list1), eastl::end(list1)));
		VERIFY(list1.validate());
	}

	// template <class Compare>
	// void sort(Compare compare);
	{
		auto compare = [](int a, int b) { return a > b;};

		slist<int> list1 = {0, 1, 2, 2, 2, 3, 4, 5, 6, 7, 8, 9, 9, 8, 7, 6, 5, 4, 3, 2, 2, 2, 1, 0};
		VERIFY(!eastl::is_sorted(eastl::begin(list1), eastl::end(list1), compare));
		list1.sort(compare);
		VERIFY(eastl::is_sorted(eastl::begin(list1), eastl::end(list1), compare));
	}

	{ // Test empty base-class optimization
		struct UnemptyDummyAllocator : eastl::dummy_allocator
		{
			int foo;
		};

		typedef eastl::slist<int, eastl::dummy_allocator> list1;
		typedef eastl::slist<int, UnemptyDummyAllocator> list2;

		EATEST_VERIFY(sizeof(list1) < sizeof(list2));
	}

	{ // Test erase / erase_if
		{
			slist<int> l = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9};

			auto numErased = eastl::erase(l, 5);
			VERIFY((l == slist<int>{0, 1, 2, 3, 4, 6, 7, 8, 9}));
		    VERIFY(numErased == 1);

			numErased = eastl::erase(l, 7);
			VERIFY((l == slist<int>{0, 1, 2, 3, 4, 6, 8, 9}));
		    VERIFY(numErased == 1);

			numErased = eastl::erase(l, 2);
			VERIFY((l == slist<int>{0, 1, 3, 4, 6, 8, 9}));
		    VERIFY(numErased == 1);

			numErased = eastl::erase(l, 0);
			VERIFY((l == slist<int>{1, 3, 4, 6, 8, 9}));
		    VERIFY(numErased == 1);

			numErased = eastl::erase(l, 4);
			VERIFY((l == slist<int>{1, 3, 6, 8, 9}));
		    VERIFY(numErased == 1);
		}

		{
			slist<int> l = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9};

			auto numErased = eastl::erase_if(l, [](auto e) { return e % 2 == 0; });
			VERIFY((l == slist<int>{1, 3, 5, 7, 9}));
		    VERIFY(numErased == 5);

			numErased = eastl::erase_if(l, [](auto e) { return e == 5; });
			VERIFY((l == slist<int>{1, 3, 7, 9}));
		    VERIFY(numErased == 1);

			numErased = eastl::erase_if(l, [](auto e) { return e % 3 == 0; });
			VERIFY((l == slist<int>{1, 7}));
		    VERIFY(numErased == 2);
		}
	}

	{ // Test global operators
		{
			slist<int> list1 = {0, 1, 2, 3, 4, 5};
			slist<int> list2 = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9};
			slist<int> list3 = {5, 6, 7, 8};

			VERIFY(list1 == list1);
			VERIFY(!(list1 != list1));

			VERIFY(list1 != list2);
			VERIFY(list2 != list3);
			VERIFY(list1 != list3);

			VERIFY(list1 < list2);
			VERIFY(list1 <= list2);

			VERIFY(list2 > list1);
			VERIFY(list2 >= list1);

			VERIFY(list3 > list1);
			VERIFY(list3 > list2);
		}

#if defined(EA_COMPILER_HAS_THREE_WAY_COMPARISON)
		{
			slist<int> list1 = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9};
			slist<int> list2 = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9};
			slist<int> list3 = {-1, 0, 1, 2, 3, 4, 5};

			// Verify equality between list1 and list2
			VERIFY((list1 <=> list2) == 0);
			VERIFY(!((list1 <=> list2) != 0));
			VERIFY((list1 <=> list2) <= 0);
			VERIFY((list1 <=> list2) >= 0);
			VERIFY(!((list1 <=> list2) < 0));
			VERIFY(!((list1 <=> list2) > 0));

			list1.push_front(-2); // Make list1 less than list2.
			list2.push_front(-1);

			// Verify list1 < list2
			VERIFY(!((list1 <=> list2) == 0));
			VERIFY((list1 <=> list2) != 0);
			VERIFY((list1 <=> list2) <= 0);
			VERIFY(!((list1 <=> list2) >= 0));
			VERIFY(((list1 <=> list2) < 0));
			VERIFY(!((list1 <=> list2) > 0));


			// Verify list3.size() < list2.size() and list3 is a subset of list2
			VERIFY(!((list3 <=> list2) == 0));
			VERIFY((list3 <=> list2) != 0);
			VERIFY((list3 <=> list2) <= 0);
			VERIFY(!((list3 <=> list2) >= 0));
			VERIFY(((list3 <=> list2) < 0));
			VERIFY(!((list3 <=> list2) > 0));
		}

		{
			slist<int> list1 = {1, 2, 3, 4, 5, 6, 7};
			slist<int> list2 = {7, 6, 5, 4, 3, 2, 1};
			slist<int> list3 = {1, 2, 3, 4};

			struct weak_ordering_slist
			{
				eastl::slist<int> slist;
				inline std::weak_ordering operator<=>(const weak_ordering_slist& b) const { return slist <=> b.slist; }
			};

			VERIFY(synth_three_way{}(weak_ordering_slist{list1}, weak_ordering_slist{list2}) == std::weak_ordering::less);
			VERIFY(synth_three_way{}(weak_ordering_slist{list3}, weak_ordering_slist{list1}) == std::weak_ordering::less);
			VERIFY(synth_three_way{}(weak_ordering_slist{list2}, weak_ordering_slist{list1}) == std::weak_ordering::greater);
			VERIFY(synth_three_way{}(weak_ordering_slist{list2}, weak_ordering_slist{list3}) == std::weak_ordering::greater);
			VERIFY(synth_three_way{}(weak_ordering_slist{list1}, weak_ordering_slist{list1}) == std::weak_ordering::equivalent);

			struct strong_ordering_slist
			{
				eastl::slist<int> slist;
				inline std::strong_ordering operator<=>(const strong_ordering_slist& b) const { return slist <=> b.slist; }
			};

			VERIFY(synth_three_way{}(strong_ordering_slist{list1}, strong_ordering_slist{list2}) == std::strong_ordering::less);
			VERIFY(synth_three_way{}(strong_ordering_slist{list3}, strong_ordering_slist{list1}) == std::strong_ordering::less);
			VERIFY(synth_three_way{}(strong_ordering_slist{list2}, strong_ordering_slist{list1}) == std::strong_ordering::greater);
			VERIFY(synth_three_way{}(strong_ordering_slist{list2}, strong_ordering_slist{list3}) == std::strong_ordering::greater);
			VERIFY(synth_three_way{}(strong_ordering_slist{list1}, strong_ordering_slist{list1}) == std::strong_ordering::equal);
		}
#endif
	}

	// Member functions that must work with move-only element types, as they do in std::slist.
	{
		eastl::slist<eastl::unique_ptr<int> > c1(5); // slist(size_type n)
		EATEST_VERIFY(c1.size() == 5);
		EATEST_VERIFY(eastl::all_of(c1.begin(), c1.end(), [](const eastl::unique_ptr<int>& p) { return p == nullptr; }));

		c1.front().reset(new int(7));
		c1.resize(8); // resize(size_type n), growing
		EATEST_VERIFY(c1.size() == 8);
		EATEST_VERIFY(*c1.front() == 7);
		EATEST_VERIFY(eastl::all_of(++c1.begin(), c1.end(), [](const eastl::unique_ptr<int>& p) { return p == nullptr; }));

		c1.resize(2); // resize(size_type n), shrinking
		EATEST_VERIFY(c1.size() == 2);
		EATEST_VERIFY(*c1.front() == 7);
	}

	// Value-initialization of the default-inserted elements.
	{
		eastl::slist<int> c2(4);
		c2.resize(7);
		EATEST_VERIFY(c2.size() == 7);
		EATEST_VERIFY(eastl::all_of(c2.begin(), c2.end(), [](int i) { return i == 0; }));
	}

	return nErrorCount;
}

