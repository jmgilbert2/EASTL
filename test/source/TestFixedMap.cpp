/////////////////////////////////////////////////////////////////////////////
// Copyright (c) Electronic Arts Inc. All rights reserved.
/////////////////////////////////////////////////////////////////////////////


#include "EASTLTest.h"
#include "TestMap.h"
#include <EASTL/fixed_map.h>
#include <EASTL/unique_ptr.h>
#include "TestAssociativeContainers.h"

EA_DISABLE_ALL_VC_WARNINGS()
#ifndef EA_COMPILER_NO_STANDARD_CPP_LIBRARY
	#include <map>
#endif
EA_RESTORE_ALL_VC_WARNINGS()

using namespace eastl;


// Template instantations.
// These tell the compiler to compile all the functions for the given class.
template class eastl::fixed_map     <int,        float,      1>;
template class eastl::fixed_multimap<float,      int,        1>;
template class eastl::fixed_map     <int,        TestObject, 1>;
template class eastl::fixed_multimap<TestObject, int,        1>;

template class eastl::fixed_map     <int,        float,      1, true, eastl::less<int>,        MallocAllocator>;
template class eastl::fixed_multimap<float,      int,        1, true, eastl::less<float>,      MallocAllocator>;
template class eastl::fixed_map     <int,        TestObject, 1, true, eastl::less<int>,        MallocAllocator>;
template class eastl::fixed_multimap<TestObject, int,        1, true, eastl::less<TestObject>, MallocAllocator>;


///////////////////////////////////////////////////////////////////////////////
// typedefs
//
	const eastl_size_t kContainerSize = 1000;

typedef eastl::fixed_map<int, int, kContainerSize> VM1;
typedef eastl::fixed_map<TestObject, TestObject, kContainerSize> VM4;
typedef eastl::fixed_multimap<int, int, kContainerSize> VMM1;
typedef eastl::fixed_multimap<TestObject, TestObject, kContainerSize> VMM4;

#ifndef EA_COMPILER_NO_STANDARD_CPP_LIBRARY
	typedef std::map<int, int> VM3;
	typedef std::map<TestObject, TestObject> VM6;
	typedef std::multimap<int, int> VMM3;
	typedef std::multimap<TestObject, TestObject> VMM6;
#endif

///////////////////////////////////////////////////////////////////////////////


///////////////////////////////////////////////////////////////////////////////
// Exception specifications (EASTL extensions). Without overflow, a fixed_map never allocates from the heap, so
// constructing it empty and its observers can't throw.
namespace
{
	typedef fixed_map<int, int, 8, false> FixedMapNoexcept;
	static_assert(noexcept(FixedMapNoexcept()), "fixed_map() without overflow must be noexcept");
	static_assert(noexcept(FixedMapNoexcept(eastl::declval<const FixedMapNoexcept::overflow_allocator_type&>())), "fixed_map(const overflow_allocator_type&) without overflow must be noexcept");
	static_assert(noexcept(eastl::declval<FixedMapNoexcept&>().reset_lose_memory()), "fixed_map::reset_lose_memory must be noexcept");
	static_assert(noexcept(eastl::declval<const FixedMapNoexcept&>().max_size()), "fixed_map::max_size must be noexcept");
	static_assert(noexcept(FixedMapNoexcept::can_overflow()), "fixed_map::can_overflow must be noexcept");
	static_assert(noexcept(eastl::declval<FixedMapNoexcept&>().set_overflow_allocator(eastl::declval<const FixedMapNoexcept::overflow_allocator_type&>())), "fixed_map::set_overflow_allocator without overflow must be noexcept");
	static_assert(noexcept(FixedMapNoexcept(eastl::declval<const FixedMapNoexcept::key_compare&>())), "fixed_map(const Compare&) without overflow must be noexcept");
}


EA_DISABLE_VC_WARNING(6262)
int TestFixedMap()
{
	int nErrorCount = 0;

	{
		// The moves move each element into a node of the same tree shape (nothing is compared) and leave the source empty.
		typedef eastl::fixed_map<int, eastl::unique_ptr<int>, 4, false> MoveOnlyFixedMap;
		MoveOnlyFixedMap a;
		for (int i = 0; i < 3; ++i)
			a.emplace(i, eastl::make_unique<int>(i * 10));
		MoveOnlyFixedMap b(eastl::move(a));
		VERIFY(a.empty() && (b.size() == 3) && (*b[2] == 20) && b.validate());
		MoveOnlyFixedMap c;
		c = eastl::move(b);
		VERIFY(b.empty() && (c.size() == 3) && (*c[1] == 10) && c.validate());
		static_assert(noexcept(MoveOnlyFixedMap(eastl::declval<MoveOnlyFixedMap&&>())), "fixed_map(fixed_map&&) without overflow must be noexcept");
		static_assert(noexcept(eastl::declval<MoveOnlyFixedMap&>() = eastl::declval<MoveOnlyFixedMap&&>()), "fixed_map::operator=(fixed_map&&) without overflow must be noexcept");
		static_assert(noexcept(eastl::declval<MoveOnlyFixedMap&>().swap(eastl::declval<MoveOnlyFixedMap&>())), "fixed_map::swap without overflow must be noexcept");
	}

	{
		// map's swap and move assignment keep each fixed_map's nodes: they exchange or move the elements (they exchanged
		// the allocators, and so the nodes).
		typedef eastl::fixed_map<int, int, 8, false> BaseOpsFixedMap;
		BaseOpsFixedMap a, b;
		a[1] = 10; a[2] = 20;
		b[3] = 30; b[4] = 40; b[5] = 50;
		BaseOpsFixedMap::base_type& baseA = a;
		baseA.swap(b);
		VERIFY((a.size() == 3) && (a[5] == 50) && (b.size() == 2) && (b[1] == 10) && ElementsInObject(a) && ElementsInObject(b) && a.validate() && b.validate());
		baseA.swap(b);
		VERIFY((a.size() == 2) && (a[2] == 20) && (b.size() == 3) && (b[3] == 30) && ElementsInObject(a) && ElementsInObject(b) && a.validate() && b.validate());
		baseA = eastl::move(static_cast<BaseOpsFixedMap::base_type&>(b));
		VERIFY((a.size() == 3) && (a[4] == 40) && b.empty() && ElementsInObject(a) && a.validate() && b.validate());
		static_assert(!noexcept(baseA.swap(b)), "exchanging the elements may throw");
	}

	#ifndef EA_COMPILER_NO_STANDARD_CPP_LIBRARY
		{   // Test construction
			nErrorCount += TestMapConstruction<VM1, VM3, false>();
			nErrorCount += TestMapConstruction<VM4, VM6, false>();
			nErrorCount += TestMapConstruction<eastl::fixed_map<int, int, kContainerSize, true, eastl::less<void>>, std::map<int, int, std::less<void>>, false>();

			nErrorCount += TestMapConstruction<VMM1, VMM3, true>();
			nErrorCount += TestMapConstruction<VMM4, VMM6, true>();
			nErrorCount += TestMapConstruction<eastl::fixed_multimap<int, int, kContainerSize, true, eastl::less<void>>, std::multimap<int, int, std::less<void>>, true>();
		}


		{   // Test mutating functionality.
			nErrorCount += TestMapMutation<VM1, VM3, false>();
			nErrorCount += TestMapMutation<VM4, VM6, false>();
			nErrorCount += TestMapMutation<eastl::fixed_map<int, int, kContainerSize, true, eastl::less<void>>, std::map<int, int, std::less<void>>, false>();

			nErrorCount += TestMapMutation<VMM1, VMM3, true>();
			nErrorCount += TestMapMutation<VMM4, VMM6, true>();
			nErrorCount += TestMapMutation<eastl::fixed_multimap<int, int, kContainerSize, true, eastl::less<void>>, std::multimap<int, int, std::less<void>>, true>();
		}
	#endif // EA_COMPILER_NO_STANDARD_CPP_LIBRARY


	{   // Test searching functionality.
		nErrorCount += TestMapSearch<VM1, false>();
		nErrorCount += TestMapSearch<VM4, false>();
		nErrorCount += TestMapSearch<eastl::fixed_map<int, int, kContainerSize, true, eastl::less<void>>, false>();

		nErrorCount += TestMapSearch<VMM1, true>();
		nErrorCount += TestMapSearch<VMM4, true>();
		nErrorCount += TestMapSearch<eastl::fixed_multimap<int, int, kContainerSize, true, eastl::less<void>>, true>();
	}


	{
		// C++11 emplace and related functionality
		nErrorCount += TestMapCpp11<eastl::fixed_map<int, TestObject, 32> >();
		nErrorCount += TestMapCpp11<eastl::fixed_map<int, TestObject, 32, true, eastl::less<void>>>();

		nErrorCount += TestMultimapCpp11<eastl::fixed_multimap<int, TestObject, 32> >();
		nErrorCount += TestMultimapCpp11<eastl::fixed_multimap<int, TestObject, 32, true, eastl::less<void>>>();

		nErrorCount += TestMapCpp11NonCopyable<eastl::fixed_map<int, NonCopyable, 32>>();
		nErrorCount += TestMapCpp11NonCopyable<eastl::fixed_map<int, NonCopyable, 32, true, eastl::less<void>>>();
	}

	{
		// C++17 try_emplace and related functionality
		nErrorCount += TestMapCpp17<eastl::fixed_map<int, TestObject, 32>>();
		nErrorCount += TestMapCpp17<eastl::fixed_map<int, TestObject, 32, true, eastl::less<void>>>();
	}


	{ // Test functionality specific to fixed size containers.

		VM1  vm1;
		VMM1 vmm1;

		VERIFY(vm1.max_size() == kContainerSize);
		VERIFY(vmm1.max_size() == kContainerSize);
	}


	{   // Regression of bug report by Eric Turmel, May 20, 2008
		typedef eastl::fixed_map<int, TestObject, 37, false> FixedMap;
		VERIFY(FixedMap::kMaxSize == 37);

		FixedMap fixedMap;
		FixedMap::fixed_allocator_type& a = fixedMap.get_allocator();

		for(int i = 0; i < FixedMap::kMaxSize; i++)
		{
			VERIFY(a.can_allocate());

			fixedMap.insert(FixedMap::value_type(i, TestObject(i)));

			#if EASTL_FIXED_SIZE_TRACKING_ENABLED
				// Disabled because mPool is (mistakenly) inaccessible.
				// VERIFY((a.mPool.mnCurrentSize == a.mPool.mnPeakSize) && (a.mPool.mnCurrentSize == i));
			#endif
		}

		VERIFY(!a.can_allocate());
	}

	{
		// Test fixed set with overflow and alignment requirements.
		typedef fixed_map<Align64, int, 1, true> FixedMapWithAlignment;
		typedef fixed_multimap<Align64, int, 1, true> FixedMultiMapWithAlignment;

		FixedMapWithAlignment fm;
		FixedMultiMapWithAlignment fmm;

		Align64 a; a.mX = 1;
		Align64 b; b.mX = 2;
		Align64 c; c.mX = 3;
		Align64 d; d.mX = 4;
		Align64 e; e.mX = 5;

		fm.insert(a);
		fm.insert(b);
		fm.insert(c);
		fm.insert(d);
		fm.insert(e);
		for (FixedMapWithAlignment::const_iterator it = fm.begin(); it != fm.end(); ++it)
		{
			const Align64* ptr = &((*it).first);
			EATEST_VERIFY((uint64_t)ptr % EASTL_ALIGN_OF(Align64) == 0);
		}

		fmm.insert(a);
		fmm.insert(b);
		fmm.insert(c);
		fmm.insert(d);
		fmm.insert(e);
		for (FixedMultiMapWithAlignment::const_iterator it = fmm.begin(); it != fmm.end(); ++it)
		{
			const Align64* ptr = &((*it).first);
			EATEST_VERIFY((uint64_t)ptr % EASTL_ALIGN_OF(Align64) == 0);
		}
	}

	{ // heterogenous functions - fixed_map
		fixed_map<ExplicitString, int, 1, true, eastl::less<void>> m{ { ExplicitString::Create("found"), 1 } };
		nErrorCount += TestAssociativeContainerHeterogeneousLookup(m);
		nErrorCount += TestOrderedAssociativeContainerHeterogeneousLookup(m);
		nErrorCount += TestMapHeterogeneousInsertion<decltype(m)>();
		nErrorCount += TestAssociativeContainerHeterogeneousErasure(m);
	}

	{ // heterogenous functions - fixed_multimap
		fixed_multimap<ExplicitString, int, 1, true, eastl::less<void>> m{ { ExplicitString::Create("found"), 1 } };
		nErrorCount += TestAssociativeContainerHeterogeneousLookup(m);
		nErrorCount += TestOrderedAssociativeContainerHeterogeneousLookup(m);

		VERIFY(m.equal_range_small("not found") == eastl::make_pair(m.lower_bound("not found"), m.upper_bound("not found")));
		VERIFY(m.equal_range_small("found") == eastl::make_pair(m.lower_bound("found"), m.upper_bound("found")));

		nErrorCount += TestAssociativeContainerHeterogeneousErasure(m);
	}


	return nErrorCount;
}
EA_RESTORE_VC_WARNING()












