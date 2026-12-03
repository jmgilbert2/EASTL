/////////////////////////////////////////////////////////////////////////////
// Copyright (c) Electronic Arts Inc. All rights reserved.
/////////////////////////////////////////////////////////////////////////////


#include "EASTLTest.h"
#include "EASTLTestIterators.h"
#include <EABase/eabase.h>
#include <EASTL/deque.h>
#include <EASTL/list.h>
#include <EASTL/vector.h>
#include <EASTL/string.h>
#include <EASTL/algorithm.h>
#include <EASTL/unique_ptr.h>
#include <EASTL/vector.h>
#include "ConceptImpls.h"

#if defined(EA_COMPILER_CPP20_ENABLED) && !defined(EA_COMPILER_NO_STANDARD_CPP_LIBRARY)
	#include <algorithm>
	#include <ranges>
#endif


using namespace eastl;



// Template instantations.
// These tell the compiler to compile all the functions for the given class.
template class eastl::deque<int>;
template class eastl::deque<TestObject>;


///////////////////////////////////////////////////////////////////////////////
// Exception specifications: deque (and DequeIterator) are at least as noexcept as MSVC STL's.
// EASTL has no allocator_traits and behaves as if propagate_on_container_move_assignment
// and propagate_on_container_swap were true, so move assignment and swap are unconditionally noexcept.
namespace
{
	struct DequeNoexceptThrowing // Copy and move operations may throw.
	{
		DequeNoexceptThrowing() {}
		DequeNoexceptThrowing(const DequeNoexceptThrowing&) {}
		DequeNoexceptThrowing(DequeNoexceptThrowing&&) EA_NOEXCEPT_IF(false) {}
		DequeNoexceptThrowing& operator=(const DequeNoexceptThrowing&) { return *this; }
		DequeNoexceptThrowing& operator=(DequeNoexceptThrowing&&) EA_NOEXCEPT_IF(false) { return *this; }
	};

	template <typename T, bool kNothrowMoveAssign>
	struct DequeNoexceptChecks
	{
		typedef eastl::deque<T>                     D;
		typedef typename D::iterator                I;
		typedef typename D::const_iterator          CI;
		typedef typename D::reverse_iterator        RI;

		static_assert(noexcept(eastl::declval<D&>() = eastl::declval<D&&>()), "deque::operator=(deque&&) must be noexcept");
		static_assert(noexcept(eastl::declval<D&>().swap(eastl::declval<D&>())), "deque::swap must be noexcept");
		static_assert(noexcept(eastl::swap(eastl::declval<D&>(), eastl::declval<D&>())), "swap(deque&, deque&) must be noexcept");

		static_assert(noexcept(eastl::declval<D&>()[0]), "deque::operator[] must be noexcept");
		static_assert(noexcept(eastl::declval<const D&>()[0]), "deque::operator[] const must be noexcept");
		static_assert(noexcept(eastl::declval<D&>().front()), "deque::front must be noexcept");
		static_assert(noexcept(eastl::declval<const D&>().front()), "deque::front const must be noexcept");
		static_assert(noexcept(eastl::declval<D&>().back()), "deque::back must be noexcept");
		static_assert(noexcept(eastl::declval<const D&>().back()), "deque::back const must be noexcept");
		static_assert(noexcept(eastl::declval<D&>().pop_front()), "deque::pop_front must be noexcept");
		static_assert(noexcept(eastl::declval<D&>().pop_back()), "deque::pop_back must be noexcept");
		static_assert(noexcept(eastl::declval<D&>().clear()), "deque::clear must be noexcept");
		static_assert(noexcept(eastl::declval<const D&>().validate()), "deque::validate must be noexcept");
		static_assert(noexcept(eastl::declval<const D&>().validate_iterator(eastl::declval<CI>())), "deque::validate_iterator must be noexcept");

		// erase is conditional on is_nothrow_move_assignable_v<value_type>, as in the standard library.
		static_assert(noexcept(eastl::declval<D&>().erase(eastl::declval<CI>())) == kNothrowMoveAssign, "deque::erase(const_iterator)");
		static_assert(noexcept(eastl::declval<D&>().erase(eastl::declval<CI>(), eastl::declval<CI>())) == kNothrowMoveAssign, "deque::erase(const_iterator, const_iterator)");
		static_assert(noexcept(eastl::declval<D&>().erase(eastl::declval<RI>())) == kNothrowMoveAssign, "deque::erase(reverse_iterator)");
		static_assert(noexcept(eastl::declval<D&>().erase(eastl::declval<RI>(), eastl::declval<RI>())) == kNothrowMoveAssign, "deque::erase(reverse_iterator, reverse_iterator)");

		// DequeIterator
		static_assert(noexcept(I()), "DequeIterator() must be noexcept");
		static_assert(noexcept(CI()), "DequeIterator() must be noexcept");
		static_assert(noexcept(I(eastl::declval<const I&>())), "DequeIterator(const iterator&) must be noexcept");
		static_assert(noexcept(CI(eastl::declval<const I&>())), "const_iterator(const iterator&) must be noexcept");
		static_assert(noexcept(eastl::declval<I&>() = eastl::declval<const I&>()), "DequeIterator::operator=(const iterator&) must be noexcept");
		static_assert(noexcept(eastl::declval<CI&>() = eastl::declval<const I&>()), "const_iterator::operator=(const iterator&) must be noexcept");
		static_assert(noexcept(*eastl::declval<const I&>()), "DequeIterator::operator* must be noexcept");
		static_assert(noexcept(eastl::declval<const I&>().operator->()), "DequeIterator::operator-> must be noexcept");
		static_assert(noexcept(++eastl::declval<I&>()), "DequeIterator::operator++() must be noexcept");
		static_assert(noexcept(eastl::declval<I&>()++), "DequeIterator::operator++(int) must be noexcept");
		static_assert(noexcept(--eastl::declval<I&>()), "DequeIterator::operator--() must be noexcept");
		static_assert(noexcept(eastl::declval<I&>()--), "DequeIterator::operator--(int) must be noexcept");
		static_assert(noexcept(eastl::declval<I&>() += 1), "DequeIterator::operator+= must be noexcept");
		static_assert(noexcept(eastl::declval<I&>() -= 1), "DequeIterator::operator-= must be noexcept");
		static_assert(noexcept(eastl::declval<const I&>() + 1), "DequeIterator::operator+ must be noexcept");
		static_assert(noexcept(eastl::declval<const I&>() - 1), "DequeIterator::operator- must be noexcept");
		static_assert(noexcept(eastl::declval<const I&>()[1]), "DequeIterator::operator[] must be noexcept");
		static_assert(noexcept(1 + eastl::declval<const I&>()), "operator+(n, DequeIterator) must be noexcept");
		static_assert(noexcept(eastl::declval<const I&>() - eastl::declval<const I&>()), "operator-(DequeIterator, DequeIterator) must be noexcept");
		static_assert(noexcept(eastl::declval<const I&>() - eastl::declval<const CI&>()), "operator-(iterator, const_iterator) must be noexcept");
		static_assert(noexcept(eastl::declval<const I&>() == eastl::declval<const I&>()), "DequeIterator operator== must be noexcept");
		static_assert(noexcept(eastl::declval<const I&>() != eastl::declval<const I&>()), "DequeIterator operator!= must be noexcept");
		static_assert(noexcept(eastl::declval<const I&>() == eastl::declval<const CI&>()), "iterator == const_iterator must be noexcept");
		static_assert(noexcept(eastl::declval<const CI&>() != eastl::declval<const I&>()), "const_iterator != iterator must be noexcept");
		static_assert(noexcept(eastl::declval<const I&>() < eastl::declval<const I&>()), "DequeIterator operator< must be noexcept");
		static_assert(noexcept(eastl::declval<const I&>() > eastl::declval<const I&>()), "DequeIterator operator> must be noexcept");
		static_assert(noexcept(eastl::declval<const I&>() <= eastl::declval<const I&>()), "DequeIterator operator<= must be noexcept");
		static_assert(noexcept(eastl::declval<const I&>() >= eastl::declval<const CI&>()), "DequeIterator operator>= must be noexcept");
	};

	template struct DequeNoexceptChecks<int, true>;
	template struct DequeNoexceptChecks<DequeNoexceptThrowing, false>;
}



// Test compiler issue that appeared in VS2012 relating to deque::kAlignment.
struct StructWithContainerOfStructs
{
	eastl::deque<StructWithContainerOfStructs, EASTLAllocatorType, 16> children;
};

// The following will not compile because the default value of kDequeSubarraySize
// relies on sizeof(T). Thus, a non-default value must be provided, or the full type
// will be required at the time of instantiation, but it is not available.
// struct StructWithContainerOfStructsDefault
// {
//     eastl::deque<StructWithContainerOfStructsDefault> children;
// };


///////////////////////////////////////////////////////////////////////////////
typedef eastl::deque<int>                            IntDeque;
typedef eastl::deque<int, EASTLAllocatorType, 1>     IntDeque1;
typedef eastl::deque<int, EASTLAllocatorType, 32768> IntDeque32768;


typedef eastl::deque<TestObject>                            TestObjectDeque;
typedef eastl::deque<TestObject, EASTLAllocatorType, 1>     TestObjectDeque1;
typedef eastl::deque<TestObject, EASTLAllocatorType, 32768> TestObjectDeque32768;

///////////////////////////////////////////////////////////////////////////////
// TestDequeConstruction
//
template <typename Deque>
int TestDequeConstruction()
{
	typedef typename Deque::value_type value_type;
	typedef typename Deque::size_type size_type;

	int nErrorCount = 0;

	{
		// constructors
		Deque dA;
		EATEST_VERIFY(dA.size() == 0);

		Deque dB((size_type)0);
		EATEST_VERIFY(dB.size() == 0);

		Deque dC(1000);
		EATEST_VERIFY(dC.size() == 1000);
		for (const auto& elem : dC)
			EATEST_VERIFY(elem == value_type());

		Deque dD(2000, value_type(1));
		EATEST_VERIFY(dD.size() == 2000);
		for (const auto& elem : dD)
			EATEST_VERIFY(elem == value_type(1));

		Deque dE(dC);
		EATEST_VERIFY(dE.size() == 1000);
		for (const auto& elem : dE)
			EATEST_VERIFY(elem == value_type());

		Deque dF(dC.begin(), dC.end());
		EATEST_VERIFY(dF.size() == 1000);
		for (const auto& elem : dF)
			EATEST_VERIFY(elem == value_type());

		// operator=
		dE = dD;
		EATEST_VERIFY(dE.size() == 2000);
		for (const auto& elem : dE)
			EATEST_VERIFY(elem == value_type(1));

		// swap
		dE.swap(dC);
		EATEST_VERIFY(dE.size() == 1000);
		for (const auto& elem : dE)
			EATEST_VERIFY(elem == value_type());
		EATEST_VERIFY(dC.size() == 2000);
		for (const auto& elem : dC)
			EATEST_VERIFY(elem == value_type(1));

		// clear
		dA.clear();
		EATEST_VERIFY(dA.size() == 0);
		EATEST_VERIFY(dA.empty());

		dB.clear();
		EATEST_VERIFY(dB.size() == 0);
		EATEST_VERIFY(dB.empty());

		// max_size
		EATEST_VERIFY(dB.max_size() == std::numeric_limits<eastl_size_t>::max() - 1u);
	}

	EATEST_VERIFY(TestObject::sTOCount == 0);
	EATEST_VERIFY(TestObject::sMagicErrorCount == 0);

	return nErrorCount;
}



///////////////////////////////////////////////////////////////////////////////
// TestDequeSimpleMutation
//
template <typename Deque>
int TestDequeSimpleMutation()
{
	typedef typename Deque::value_type value_type;
	typedef typename Deque::size_type size_type;

	int nErrorCount = 0;

	{
		Deque d;

		// push_back(value_type&)
		// front
		// back
		for (int i = 0; i < 1000; i++)
		{
			d.push_back(value_type(i));
			EATEST_VERIFY(d.back() == value_type(i));
		}
		EATEST_VERIFY(d.front() == value_type(0));

		// operator[]
		// at()
		for (unsigned int i = 0; i < d.size(); ++i)
		{
			EATEST_VERIFY(d[i] == value_type(i));
			EATEST_VERIFY(d.at(i) == value_type(i));
		}
	}

	{
		Deque d;

		// push_back()
		// this overloads is an EASTL extension.
		for (int i = 0; i < 1000; i++)
		{
			value_type& ref = d.push_back();
			EATEST_VERIFY(&ref == &d.back());
			EATEST_VERIFY(d.back() == value_type());
		}
		EATEST_VERIFY(d.front() == value_type());

		// operator[]
		// at()
		for (size_type i = 0, iEnd = d.size(); i < iEnd; i++)
		{
			EATEST_VERIFY(d[i] == value_type());
			EATEST_VERIFY(d.at(i) == value_type());
		}
	}

	{
		Deque d;

		// push_front(value_type&)
		for (int i = 0; i < 1000; i++)
		{
			d.push_front(value_type(i));
			EATEST_VERIFY(d.front() == value_type(i));
		}

		// operator[]
		// at()
		EATEST_VERIFY(d.size() == 1000);
		for (int i = 0; i < 1000; i++)
		{
			EATEST_VERIFY(d[1000 - 1 - i] == value_type(i));
			EATEST_VERIFY(d.at(1000 - 1 - i) == value_type(i));
		}
	}

	{
		Deque d;

		// push_front()
		// this overloads is an EASTL extension.
		for (int i = 0; i < 1000; i++)
		{
			value_type& ref = d.push_front();
			EATEST_VERIFY(&ref == &d.front());
			EATEST_VERIFY(d.front() == value_type());
		}
		EATEST_VERIFY(d.back() == value_type());

		// operator[]
		// at()
		for (size_type i = 0, iEnd = d.size(); i < iEnd; i++)
		{
			EATEST_VERIFY(d[i] == value_type());
			EATEST_VERIFY(d.at(i) == value_type());
		}

		// pop_back()
		for (int i = 0; i < 500; i++)
		{
			d.pop_back();
		}
		EATEST_VERIFY(d.size() == 500);
		for (const auto& elem : d)
			EATEST_VERIFY(elem == value_type());

		// pop_front()
		for (int i = 0; i < 500; i++)
		{
			d.pop_front();
		}
		EATEST_VERIFY(d.size() == 0);
	}

	{
		Deque d;

		// resize(value_type&)
		for(int i = 0; i < 500; i++)
		{
			d.resize(d.size() + 3, value_type(i));
			EATEST_VERIFY(d.size() == size_type((i + 1) * 3));
		}
		
		EATEST_VERIFY(d.size() == 1500);

		for (int i = 0; i < 500; ++i)
		{
			EATEST_VERIFY(d[i * 3 + 0] == value_type(i));
			EATEST_VERIFY(d[i * 3 + 1] == value_type(i));
			EATEST_VERIFY(d[i * 3 + 2] == value_type(i));
		}

		// resize()
		for(int i = 0; i < 500; i++)
		{
			d.resize(d.size() - 2);
			EATEST_VERIFY(d.size() == size_type(1500 - ((i + 1) * 2)));
		}
		EATEST_VERIFY(d.size() == 500);
	}

	EATEST_VERIFY(TestObject::sTOCount == 0);
	EATEST_VERIFY(TestObject::sMagicErrorCount == 0);

	return nErrorCount;
}


///////////////////////////////////////////////////////////////////////////////
// TestDequeComplexMutation
//
template <typename Deque>
int TestDequeComplexMutation()
{
	typedef typename Deque::value_type value_type;
	typedef typename Deque::size_type size_type;
	typedef typename Deque::iterator iterator;
	typedef typename Deque::reverse_iterator reverse_iterator;

	int nErrorCount = 0;

	{
		Deque d;


		//////////////////////////////////////////////////////////////////
		// void assign(size_type n, const value_type& value);
		//////////////////////////////////////////////////////////////////

		d.assign(100, 1);
		EATEST_VERIFY(d.size() == 100);
		for (const auto& elem : d)
			EATEST_VERIFY(elem == value_type(1));

		d.assign(50, 2);
		EATEST_VERIFY(d.size() == 50);
		for (const auto& elem : d)
			EATEST_VERIFY(elem == value_type(2));

		d.assign(150, 3);
		EATEST_VERIFY(d.size() == 150);
		for (const auto& elem : d)
			EATEST_VERIFY(elem == value_type(3));



		//////////////////////////////////////////////////////////////////
		// template <typename InputIterator>
		// void assign(InputIterator first, InputIterator last);
		//////////////////////////////////////////////////////////////////

		list<value_type> valueList;
		for(int i = 0; i < 100; i++)
			valueList.push_back(value_type(i));

		d.assign(valueList.begin(), valueList.end());
		EATEST_VERIFY(d.size() == 100);
		for (int i = 0; i < 100; i++)
			EATEST_VERIFY(d[i] == value_type(i));


		//////////////////////////////////////////////////////////////////
		// iterator insert(iterator position, const value_type& value);
		//////////////////////////////////////////////////////////////////

		iterator itFirstInserted = d.insert(d.begin(), d[1]);
		EATEST_VERIFY(itFirstInserted == d.begin());
		EATEST_VERIFY(d[0] == value_type(1));

		value_type value = d[d.size() - 2];
		itFirstInserted = d.insert(d.end(), value);
		EATEST_VERIFY(itFirstInserted == d.end() - 1);
		EATEST_VERIFY(*(d.end() - 1) == value);

		iterator itNearBegin = d.begin();
		advance(itNearBegin, 1);

		value = d[3];
		itFirstInserted = d.insert(itNearBegin, value);
		EATEST_VERIFY(itFirstInserted == d.begin() + 1);
		EATEST_VERIFY(d[1] == value);

		iterator itNearEnd = d.begin();
		advance(itNearEnd, d.size() - 1);

		value = d[d.size() - 2];
		itFirstInserted = d.insert(itNearEnd, value);
		EATEST_VERIFY(itFirstInserted == d.end() - 2);
		EATEST_VERIFY(d[d.size() - 2] == value);


		//////////////////////////////////////////////////////////////////
		// iterator insert(iterator position, size_type n, const value_type& value);
		//////////////////////////////////////////////////////////////////

		itFirstInserted = d.insert(d.begin(), d.size() * 2, value_type(3)); // Insert a large number of items at the front.
		EATEST_VERIFY(itFirstInserted == d.begin());
		for (size_type i = 0; i < d.size() / 2; i++)
			EATEST_VERIFY(d[i] == value_type(3));

		itFirstInserted = d.insert(d.end(), d.size() * 2, value_type(3)); // Insert a large number of items at the end.
		EATEST_VERIFY(itFirstInserted == d.begin() + (d.size() / 3));
		for (size_type i = 0; i < d.size() / 2; i++)
			EATEST_VERIFY(d[d.size() - 1 - i] == value_type(3));

		itNearBegin = d.begin();
		advance(itNearBegin, 3);

		itFirstInserted = d.insert(itNearBegin, 3, value_type(4));
		EATEST_VERIFY(itFirstInserted == d.begin() + 3);
		EATEST_VERIFY(VerifySequence(d.begin() + 3, d.begin() + 6, { value_type(4), value_type(4), value_type(4) }, "insert()"));

		itNearEnd = d.begin();
		advance(itNearEnd, d.size() - 1);

		itFirstInserted = d.insert(d.end(), 5, value_type(6));
		EATEST_VERIFY(itFirstInserted == d.end() - 5);
		EATEST_VERIFY(VerifySequence(d.end() - 5, d.end(), { value_type(6), value_type(6), value_type(6), value_type(6), value_type(6) }, "insert()"));


		EATEST_VERIFY(d.begin() == d.insert(d.begin(), 0, value_type(9)));


		//////////////////////////////////////////////////////////////////
		// template <typename InputIterator>
		// iterator insert(iterator position, InputIterator first, InputIterator last);
		//////////////////////////////////////////////////////////////////

		itNearBegin = d.begin();
		advance(itNearBegin, 3);

		itFirstInserted = d.insert(itNearBegin, valueList.begin(), valueList.end());
		for (int i = 0; i < 100; ++i, ++itFirstInserted)
			EATEST_VERIFY(*itFirstInserted == value_type(i));

		value_type x(0);
		itFirstInserted = d.insert(d.begin(), InputIterator<value_type>(&x), InputIterator<value_type>(EndSentinel(), value_type(5)));
		EATEST_VERIFY(itFirstInserted == d.begin());
		EATEST_VERIFY(VerifySequence(d.begin(), d.begin() + 5, { value_type(0), value_type(1), value_type(2), value_type(3), value_type(4) }, "deque::insert() with input iterators"));

		auto inputEnd = InputIterator<value_type>(EndSentinel(), value_type(5));
		EATEST_VERIFY(d.begin() == d.insert(d.begin(), inputEnd, inputEnd));

		value_type* itContiguous = nullptr;
		EATEST_VERIFY(d.begin() == d.insert(d.begin(), itContiguous, itContiguous));

		//////////////////////////////////////////////////////////////////
		// iterator erase(iterator position);
		//////////////////////////////////////////////////////////////////

		itNearBegin = d.begin();

		size_type sizeBeforeErase = d.size();
		while(itNearBegin != d.end()) // Run a loop whereby we erase every fourth element.
		{
			for(int i = 0; (i < 3) && (itNearBegin != d.end()); ++i)
			{
				++itNearBegin;
			}

			if(itNearBegin != d.end())
			{
				itNearBegin = d.erase(itNearBegin);
			}
		}
		EATEST_VERIFY(sizeBeforeErase - (sizeBeforeErase / 4) == d.size());


		//////////////////////////////////////////////////////////////////
		// iterator erase(iterator first, iterator last);
		//////////////////////////////////////////////////////////////////

		itNearBegin = d.begin();

		while(itNearBegin != d.end()) // Run a loop whereby we erase spans of elements.
		{
			iterator itSaved = itNearBegin;

			size_type numElementsToErase = 0;
			for(; (numElementsToErase < 22) && (itNearBegin != d.end()); ++numElementsToErase)
			{
				++itNearBegin;
			}

			if(itNearBegin != d.end())
			{
				size_type numElementsPrior = d.size();
				itNearBegin = d.erase(itSaved, itNearBegin);
				EATEST_VERIFY(d.size() == numElementsPrior - numElementsToErase);
			}

			for(int i = 0; (i < 17) && (itNearBegin != d.end()); ++i)
			{
				++itNearBegin;
			}
		}
	}


	{
		//////////////////////////////////////////////////////////////////
		// reverse_iterator erase(reverse_iterator position);
		// reverse_iterator erase(reverse_iterator first, reverse_iterator last);
		//////////////////////////////////////////////////////////////////

		Deque dErase;

		for(int i = 0; i < 20; i++)
		{
			value_type val(i);
			dErase.push_back(val);
		}
		EATEST_VERIFY((dErase.size() == 20) && (dErase[0] == value_type(0)) && (dErase[19] == value_type(19)));


		reverse_iterator rA = dErase.rbegin();
		reverse_iterator rB = rA + 3;
		dErase.erase(rA, rB);
		EATEST_VERIFY((dErase.size() == 17));
		EATEST_VERIFY((dErase[0] == value_type(0)));
		EATEST_VERIFY((dErase[16] == value_type(16)));


		rB = dErase.rend();
		rA = rB - 3;
		dErase.erase(rA, rB);
		EATEST_VERIFY((dErase.size() == 14));
		EATEST_VERIFY((dErase[0] == value_type(3)));
		EATEST_VERIFY((dErase[13] == value_type(16)));


		rB = dErase.rend() - 1;
		dErase.erase(rB);
		EATEST_VERIFY((dErase.size() == 13));
		EATEST_VERIFY((dErase[0] == value_type(4)));
		EATEST_VERIFY((dErase[12] == value_type(16)));


		rB = dErase.rbegin();
		dErase.erase(rB);
		EATEST_VERIFY((dErase.size() == 12));
		EATEST_VERIFY((dErase[0] == value_type(4)));
		EATEST_VERIFY((dErase[11] == value_type(15)));


		rA = dErase.rbegin();
		rB = dErase.rend();
		dErase.erase(rA, rB);
		EATEST_VERIFY(dErase.size() == 0);
	}


	EATEST_VERIFY(TestObject::sTOCount == 0);
	EATEST_VERIFY(TestObject::sMagicErrorCount == 0);

	return nErrorCount;
}


struct DequeMoveSensitiveValue
{
	explicit DequeMoveSensitiveValue(int value) : mVal(value) {}
	DequeMoveSensitiveValue(const DequeMoveSensitiveValue&) = default;
	DequeMoveSensitiveValue& operator=(const DequeMoveSensitiveValue&) = default;

	DequeMoveSensitiveValue(DequeMoveSensitiveValue&& other) EA_NOEXCEPT : mVal(other.mVal)
	{
		other.mVal = 0;
	}

	DequeMoveSensitiveValue& operator=(DequeMoveSensitiveValue&& other) EA_NOEXCEPT
	{
		mVal = other.mVal;
		other.mVal = 0;
		return *this;
	}

	int mVal;
};


// Inserting an empty range or zero copies must leave the deque untouched: a self-move would zero an element.
int TestDequeEmptyInsert()
{
	typedef eastl::deque<DequeMoveSensitiveValue, EASTLAllocatorType, 4> Deque;
	int nErrorCount = 0;

	for(int nSize : { 0, 6 })
	{
		// Front, front half, back half and end take different insertion paths.
		for(int nPosition : { 0, 1, nSize - 1, nSize })
		{
			if(nPosition < 0 || nPosition > nSize)
				continue;

			Deque d;
			for(int i = 0; i < nSize; ++i)
				d.emplace_back(i + 1);
			DequeMoveSensitiveValue source(999);

			auto verifyUnchanged = [&](Deque::iterator result)
			{
				EATEST_VERIFY(result == d.begin() + nPosition);
				EATEST_VERIFY(d.size() == (eastl_size_t)nSize);
				for(int i = 0; i < nSize; ++i)
					EATEST_VERIFY(d[(eastl_size_t)i].mVal == i + 1);
			};

			auto moveFirst = eastl::make_move_iterator(&source);
			verifyUnchanged(d.insert(d.begin() + nPosition, moveFirst, moveFirst));
			auto forwardFirst = eastl::make_move_iterator(to_forward_iterator(&source));
			verifyUnchanged(d.insert(d.begin() + nPosition, forwardFirst, forwardFirst));
			auto inputFirst = eastl::make_move_iterator(to_input_iterator(&source));
			verifyUnchanged(d.insert(d.begin() + nPosition, inputFirst, inputFirst));
			verifyUnchanged(d.insert(d.begin() + nPosition, &source, &source));
			verifyUnchanged(d.insert(d.begin() + nPosition, Deque::size_type(0), source));
		}
	}

	return nErrorCount;
}


///////////////////////////////////////////////////////////////////////////////
// deque(deque&&, const allocator_type&) constructs with the given allocator. With equal allocators it takes x's
// storage; with unequal allocators it moves x's elements one by one into storage from the given allocator and
// leaves x empty and valid.
// deque::operator=(deque&&) is allocation free: it clears and then swaps (and so propagates the allocator).
namespace
{
	struct DequeMoveCounted
	{
		DequeMoveCounted(int i = 0) : mI(i) {}
		DequeMoveCounted(const DequeMoveCounted& x) : mI(x.mI) { ++sCopies; }
		DequeMoveCounted(DequeMoveCounted&& x) EA_NOEXCEPT : mI(x.mI) {}
		DequeMoveCounted& operator=(const DequeMoveCounted& x) { mI = x.mI; ++sCopies; return *this; }
		DequeMoveCounted& operator=(DequeMoveCounted&& x) EA_NOEXCEPT { mI = x.mI; return *this; }

		int        mI;
		static int sCopies;
	};
	int DequeMoveCounted::sCopies = 0;

	int TestDequeAllocatorExtendedMoveConstructor()
	{
		int nErrorCount = 0;
		typedef eastl::deque<DequeMoveCounted, InstanceAllocator> D;

		{   // Unequal allocators: the elements are moved (not copied) into storage allocated by the given allocator.
			D x({ 1, 2, 3 }, InstanceAllocator(1));
			DequeMoveCounted::sCopies = 0;

			D y(eastl::move(x), InstanceAllocator(2));
			EATEST_VERIFY(y.size() == 3 && y[0].mI == 1 && y[1].mI == 2 && y[2].mI == 3);
			EATEST_VERIFY(y.get_allocator().mInstanceId == 2);
			EATEST_VERIFY(x.empty() && x.validate() && y.validate());
			EATEST_VERIFY(x.get_allocator().mInstanceId == 1);
			EATEST_VERIFY(DequeMoveCounted::sCopies == 0);
		}

		{   // Equal allocators: x's storage is taken, no element is moved or copied.
			D x({ 1, 2, 3 }, InstanceAllocator(1));
			const DequeMoveCounted* const p = &x.front();
			DequeMoveCounted::sCopies = 0;

			D y(eastl::move(x), InstanceAllocator(1));
			EATEST_VERIFY(y.size() == 3 && y[0].mI == 1 && y[2].mI == 3);
			EATEST_VERIFY(&y.front() == p);
			EATEST_VERIFY(y.get_allocator().mInstanceId == 1);
			EATEST_VERIFY(x.empty() && x.validate() && y.validate());
			EATEST_VERIFY(DequeMoveCounted::sCopies == 0);
		}

		{   // Move assignment with unequal allocators: nothing is copied and the allocator is propagated.
			D a({ 1, 2, 3 }, InstanceAllocator(1));
			D b({ 4, 5 }, InstanceAllocator(2));
			DequeMoveCounted::sCopies = 0;

			a = eastl::move(b);
			EATEST_VERIFY(a.size() == 2 && a[0].mI == 4 && a[1].mI == 5);
			EATEST_VERIFY(a.get_allocator().mInstanceId == 2);
			EATEST_VERIFY(a.validate() && b.validate() && b.empty());
			EATEST_VERIFY(DequeMoveCounted::sCopies == 0);
		}

		#if EASTL_EXCEPTIONS_ENABLED
		{   // A throwing element construction leaves no element behind: the constructor destroys the elements it moved
			// (its destructor doesn't run), and emplace_back and emplace_front moved the end and begin before constructing.
			TestObject::Reset();
			{
				eastl::deque<TestObject, InstanceAllocator> x(InstanceAllocator(1));
				x.emplace_back(1);
				x.emplace_back(2, true); // Throws when moved or copied.
				x.emplace_back(3);
				bool bThrew = false;
				try
				{
					eastl::deque<TestObject, InstanceAllocator> y(eastl::move(x), InstanceAllocator(2));
				}
				catch(...)
				{
					bThrew = true;
				}
				EATEST_VERIFY(bThrew && (TestObject::sTOCount == 3));

				const TestObject throwing(4, true);
				bThrew = false;
				try { x.push_back(throwing); } catch(...) { bThrew = true; }
				EATEST_VERIFY(bThrew && (x.size() == 3) && (TestObject::sTOCount == 4) && x.validate());
				x.emplace_front(0); // Makes room in the first subarray.
				bThrew = false;
				try { x.push_front(throwing); } catch(...) { bThrew = true; }
				EATEST_VERIFY(bThrew && (x.size() == 4) && (TestObject::sTOCount == 5) && x.validate());
			}
			EATEST_VERIFY(TestObject::IsClear());
			TestObject::Reset();
		}
		#endif

		EATEST_VERIFY_MSG(InstanceAllocator::reset_all(), "deque storage should be deallocated by the allocator that allocated it.");

		return nErrorCount;
	}
}


int TestDeque()
{
	int nErrorCount = 0;
	nErrorCount += TestDequeAllocatorExtendedMoveConstructor();
	nErrorCount += TestDequeEmptyInsert();

	{   // Test construction
		nErrorCount += TestDequeConstruction<IntDeque>();
		nErrorCount += TestDequeConstruction<IntDeque1>();
		nErrorCount += TestDequeConstruction<IntDeque32768>();

		nErrorCount += TestDequeConstruction<TestObjectDeque>();
		nErrorCount += TestDequeConstruction<TestObjectDeque1>();
		nErrorCount += TestDequeConstruction<TestObjectDeque32768>();
	}

	{   // Test simple mutating functionality.
		nErrorCount += TestDequeSimpleMutation<IntDeque>();
		nErrorCount += TestDequeSimpleMutation<IntDeque1>();
		nErrorCount += TestDequeSimpleMutation<IntDeque32768>();

		nErrorCount += TestDequeSimpleMutation<TestObjectDeque>();
		nErrorCount += TestDequeSimpleMutation<TestObjectDeque1>();
		nErrorCount += TestDequeSimpleMutation<TestObjectDeque32768>();
	}

	{   // Test complex mutating functionality.
		nErrorCount += TestDequeComplexMutation<IntDeque>();
		nErrorCount += TestDequeComplexMutation<IntDeque1>();
		nErrorCount += TestDequeComplexMutation<IntDeque32768>();

		nErrorCount += TestDequeComplexMutation<TestObjectDeque>();
		nErrorCount += TestDequeComplexMutation<TestObjectDeque1>();
		nErrorCount += TestDequeComplexMutation<TestObjectDeque32768>();
	}

	// test deque support of move-only types
	{
		{
			eastl::deque<MoveAssignable> d;
			EATEST_VERIFY(d.emplace_back(MoveAssignable::Create()).value == 42);
			EATEST_VERIFY(d.emplace_front(MoveAssignable::Create()).value == 42);

			auto cd = eastl::move(d);
			EATEST_VERIFY( d.size() == 0);
			EATEST_VERIFY(cd.size() == 2);
		}

		{
			eastl::deque<MoveAssignable> from;
			from.emplace_back(MoveAssignable::Create());
			
			eastl::deque<MoveAssignable> to;
			to = eastl::move(from);

			EATEST_VERIFY(from.empty());
			EATEST_VERIFY(!to.empty());
		}

		{
			// User regression but passing end() to deque::erase is not valid.  
			// Iterator passed to deque::erase but must valid and dereferencable.
			//
			// eastl::deque<MoveAssignable> d;  // empty deque
			// d.erase(d.begin());
			// EATEST_VERIFY(d.size() == 0);
		}

		// simply test the basic api of deque with a move-only type
		{
			eastl::deque<MoveAssignable> d;

			// emplace_back
			EATEST_VERIFY(d.emplace_back(MoveAssignable::Create()).value == 42);
			EATEST_VERIFY(d.emplace_back(MoveAssignable::Create()).value == 42);
			EATEST_VERIFY(d.emplace_back(MoveAssignable::Create()).value == 42);

			// erase
			d.erase(d.begin());
			EATEST_VERIFY(d.size() == 2);

			// at / front / back / operator[]
			EATEST_VERIFY(d[0].value == 42);
			EATEST_VERIFY(d.at(0).value == 42);
			EATEST_VERIFY(d.front().value == 42);
			EATEST_VERIFY(d.back().value == 42);

			// clear
			d.clear();
			EATEST_VERIFY(d.size() == 0);

			// emplace
			d.emplace(d.begin(), MoveAssignable::Create());
			d.emplace(d.begin(), MoveAssignable::Create());
			EATEST_VERIFY(d.size() == 2);

			// pop_back
			d.pop_back();
			EATEST_VERIFY(d.size() == 1);

			// push_back / push_front / resize requires T be 'CopyConstructible' 

			{
				eastl::deque<MoveAssignable> swapped_d;

				// emplace_front
				EATEST_VERIFY(swapped_d.emplace_front(MoveAssignable::Create()).value == 42);
				EATEST_VERIFY(swapped_d.emplace_front(MoveAssignable::Create()).value == 42);
				EATEST_VERIFY(swapped_d.emplace_front(MoveAssignable::Create()).value == 42);

				// swap
				swapped_d.swap(d);
				EATEST_VERIFY(swapped_d.size() == 1);
				EATEST_VERIFY(d.size() == 3);
			}

			// pop_front
			d.pop_front();
			EATEST_VERIFY(d.size() == 2);

			// insert
			d.insert(d.end(), MoveAssignable::Create());
			EATEST_VERIFY(d.size() == 3);
		}
	}

	{
		// deque(std::initializer_list<value_type> ilist, const allocator_type& allocator = EASTL_DEQUE_DEFAULT_ALLOCATOR);
		// this_type& operator=(std::initializer_list<value_type> ilist);
		// void assign(std::initializer_list<value_type> ilist);
		// iterator insert(iterator position, std::initializer_list<value_type> ilist);
		#if !defined(EA_COMPILER_NO_INITIALIZER_LISTS)
			eastl::deque<int> intDeque = { 0, 1, 2 };
			EATEST_VERIFY(VerifySequence(intDeque, { 0, 1, 2 }, "deque std::initializer_list"));

			intDeque = { 13, 14, 15 };
			EATEST_VERIFY(VerifySequence(intDeque, { 13, 14, 15 }, "deque std::initializer_list"));

			intDeque.assign({ 16, 17, 18 });
			EATEST_VERIFY(VerifySequence(intDeque, { 16, 17, 18 }, "deque std::initializer_list"));

			eastl::deque<int>::iterator it = intDeque.insert(intDeque.begin(), { 14, 15 });
			EATEST_VERIFY(VerifySequence(intDeque, { 14, 15, 16, 17, 18 }, "deque std::initializer_list"));
			EATEST_VERIFY(*it == 14);
		#endif
	}


	{   // C++11 functionality
		// deque(this_type&& x);
		// deque(this_type&& x, const allocator_type& allocator);
		// this_type& operator=(this_type&& x);
		// void push_front(value_type&& value);
		// void push_back(value_type&& value);
		// iterator insert(const_iterator position, value_type&& value);

		using namespace eastl;

		deque<TestObject> deque3TO33(3, TestObject(33));
		deque<TestObject> toDequeA(eastl::move(deque3TO33));
		EATEST_VERIFY((toDequeA.size() == 3) && (toDequeA.front().mX == 33) && (deque3TO33.size() == 0));

		// The following is not as strong a test of this ctor as it could be. A stronger test would be to use IntanceAllocator with different instances.
		deque<TestObject, MallocAllocator> deque4TO44(4, TestObject(44));
		deque<TestObject, MallocAllocator> toDequeB(eastl::move(deque4TO44), MallocAllocator());
		EATEST_VERIFY((toDequeB.size() == 4) && (toDequeB.front().mX == 44) && (deque4TO44.size() == 0));

		deque<TestObject, MallocAllocator> deque5TO55(5, TestObject(55));
		toDequeB = eastl::move(deque5TO55);
		EATEST_VERIFY((toDequeB.size() == 5) && (toDequeB.front().mX == 55) && (deque5TO55.size() == 0));
	}


	{   // C++11 functionality
		// template<class... Args>
		// iterator emplace(const_iterator position, Args&&... args);

		// template<class... Args>
		// void emplace_front(Args&&... args);

		// template<class... Args>
		// void emplace_back(Args&&... args);
		TestObject::Reset();

		deque<TestObject, eastl::allocator, 16> toDequeA;

		EATEST_VERIFY(toDequeA.emplace_back(2, 3, 4).mX == (2 + 3 + 4));
		EATEST_VERIFY_F((toDequeA.size() == 1) && (toDequeA.back().mX == (2+3+4)) && (TestObject::sTOCtorCount == 1), "size: %u, mX: %u, count: %d", (unsigned)toDequeA.size(), (unsigned)toDequeA.back().mX, (int)TestObject::sTOCtorCount);

		toDequeA.emplace(toDequeA.begin(), 3, 4, 5);                                                              // This is 3 because of how subarray allocation works.
		EATEST_VERIFY_F((toDequeA.size() == 2) && (toDequeA.front().mX == (3+4+5)) && (TestObject::sTOCtorCount == 3), "size: %u, mX: %u, count: %d", (unsigned)toDequeA.size(), (unsigned)toDequeA.front().mX, (int)TestObject::sTOCtorCount);

		EATEST_VERIFY(toDequeA.emplace_front(6, 7, 8).mX == (6 + 7 + 8));
		EATEST_VERIFY_F((toDequeA.size() == 3) && (toDequeA.front().mX == (6+7+8)) && (TestObject::sTOCtorCount == 4), "size: %u, mX: %u, count: %d", (unsigned)toDequeA.size(), (unsigned)toDequeA.front().mX, (int)TestObject::sTOCtorCount);


		// This test is similar to the emplace pathway above. 
		TestObject::Reset();

		//void push_front(T&& x);
		//void push_back(T&& x);
		//iterator insert(const_iterator position, T&& x);

		deque<TestObject, eastl::allocator, 16> toDequeC; // Specify a non-small kSubarrayCount of 16 because the move count tests below assume there is no reallocation.

		toDequeC.push_back(TestObject(2, 3, 4));
		EATEST_VERIFY((toDequeC.size() == 1) && (toDequeC.back().mX == (2+3+4)) && (TestObject::sTOMoveCtorCount == 1));

		toDequeC.insert(toDequeC.begin(), TestObject(3, 4, 5));
		EATEST_VERIFY((toDequeC.size() == 2) && (toDequeC.front().mX == (3+4+5)) && (TestObject::sTOMoveCtorCount == 3));

		toDequeC.push_front(TestObject(6, 7, 8));
		EATEST_VERIFY((toDequeC.size() == 3) && (toDequeC.front().mX == (6+7+8)) && (TestObject::sTOMoveCtorCount == 4));
	}


	{
		// Regression of deque::operator= for the case of EASTL_ALLOCATOR_COPY_ENABLED=1
		// For this test we need to use InstanceAllocator to create two containers of the same
		// type but with different and unequal allocator instances. The bug was that when 
		// EASTL_ALLOCATOR_COPY_ENABLED was enabled operator=(this_type& x) assigned x.mAllocator
		// to this and then proceeded to assign member elements from x to this. That's invalid 
		// because the existing elements of this were allocated by a different allocator and 
		// will be freed in the future with the allocator copied from x. 
		// The test below should work for the case of EASTL_ALLOCATOR_COPY_ENABLED == 0 or 1.
		{
			InstanceAllocator ia0((uint8_t)0);
			InstanceAllocator ia1((uint8_t)1);

			eastl::deque<int, InstanceAllocator> v0((eastl_size_t)1, (int)0, ia0);
			eastl::deque<int, InstanceAllocator> v1((eastl_size_t)1, (int)1, ia1);

			EATEST_VERIFY((v0.front() == 0) && (v1.front() == 1));
			EATEST_VERIFY(v0.get_allocator() != v1.get_allocator());
			v0 = v1;
			EATEST_VERIFY((v0.front() == 1) && (v1.front() == 1));
			EATEST_VERIFY(v0.validate());
			EATEST_VERIFY(v1.validate());
			bool allocatorsEqual = v0.get_allocator() == v1.get_allocator();
			EATEST_VERIFY(allocatorsEqual == (bool)EASTL_ALLOCATOR_COPY_ENABLED);

			// destroying containers to invoke InstanceAllocator::deallocate() checks
		}

		EATEST_VERIFY_MSG(InstanceAllocator::reset_all(),
		                  "Container elements should be deallocated by the allocator that allocated it.");
	}


	{   // Regression of kDequeSubarraySize calculations
		EATEST_VERIFY(IntDeque::kSubarraySize      >= 4);
		EATEST_VERIFY(IntDeque1::kSubarraySize     == 1);
		EATEST_VERIFY(IntDeque32768::kSubarraySize == 32768);

		EATEST_VERIFY(TestObjectDeque::kSubarraySize       >= 2);
		EATEST_VERIFY(TestObjectDeque1::kSubarraySize      == 1);
		EATEST_VERIFY(TestObjectDeque32768::kSubarraySize  == 32768);
	}


	{   // Regression of user-reported bug

		// The following was reported by Nicolas Mercier on April 9, 2008 as causing a crash:
		//     This code breaks on our machines because it overwrites the 
		//     first 4 bytes before the beginning of the memory that was 
		//     allocated for mpPtrArray. So when temp goes out of scope, 
		//     it will free this pointer and the debug allocator will detect 
		//     that these bytes have been changed.

		eastl::deque<eastl::string> testArray;
		eastl::string s("a");

		for(int j = 0; j < 65; j++)
			testArray.push_back(s);

		eastl::deque<eastl::string> temp;
		temp = testArray;                     // This is where the corruption occurred.
	}


	{   // Regression of user-reported bug

		// The problem is that the pointer arrays on the deques are growing without bound. 
		// This is causing our game to crash on a soak test due to its frame event queues 
		// consuming inordinate amounts of memory. It looks like the current version of 
		// eastl::deque is missing logic to recenter the pointer array, so it keeps growing 
		// slowly as blocks are allocated on the tail and removed from the head. 
		// Note: This bug was introduced by the (mistaken) fix for April 9 bug above.

		eastl::deque<int, MallocAllocator> x;
		eastl::deque<int, MallocAllocator> y;

		const MallocAllocator& maX = x.get_allocator();
		const MallocAllocator& maY = y.get_allocator();

		size_t allocVolumeX1 = 0;
		size_t allocVolumeY1 = 0;
		size_t allocVolumeX2 = 0;
		size_t allocVolumeY2 = 0;

		for(int i = 0; i < 1001; ++i)  // With the bug, each time through this loop the containers mistakenly allocate more memory.
		{
			if(i == 100) // Save the allocated volume after 50 iterations.
			{
				allocVolumeX1 = maX.mAllocVolume;
				allocVolumeY1 = maY.mAllocVolume;
			}

			for(int j = 0; j < 5; ++j)
				x.push_back(0);

			x.swap(y);

			while(!x.empty())
				x.pop_front();
		}

		allocVolumeX2 = maX.mAllocVolume; // Save the allocated volume after 1001 iterations.
		allocVolumeY2 = maY.mAllocVolume;

		EATEST_VERIFY((allocVolumeX1 == allocVolumeX2) && (allocVolumeX2 < 350));  // Test that the volume has not changed and is below some nominal value.
		EATEST_VERIFY((allocVolumeY1 == allocVolumeY2) && (allocVolumeY2 < 350));  // This value is somewhat arbitrary and slightly hardware dependent (e.g. 32 vs. 64 bit). I bumped it up from 300 to 350 when Linux64 showed it to be 320, which was ~still OK.
	}


	{ // Regression to verify that const deque works.
		const eastl::deque<int> constIntDeque1;
		EATEST_VERIFY(constIntDeque1.empty());

		int intArray[3] = { 37, 38, 39 };
		const eastl::deque<int> constIntDeque2(intArray, intArray + 3);
		EATEST_VERIFY(constIntDeque2.size() == 3);

		const eastl::deque<int> constIntDeque3(4, 37);
		EATEST_VERIFY(constIntDeque3.size() == 4);

		const eastl::deque<int> constIntDeque4;
		const eastl::deque<int> constIntDeque5 = constIntDeque4;
	}

	{
		// test shrink_to_fit 
		eastl::deque<int, CountingAllocator> d(4096);
		d.erase(d.begin(), d.end());

		auto prev = d.get_allocator().getActiveAllocationSize();
		d.shrink_to_fit();
		EATEST_VERIFY(d.get_allocator().getActiveAllocationSize() < prev);
	}

	{
	#ifndef EASTL_OPENSOURCE
		auto prevAllocCount = gEASTLTest_AllocationCount.load(eastl::memory_order_relaxed);
	#endif
		{
			EA_DISABLE_VC_WARNING(4625 4626)
			struct a
			{
				a(int* p)
					: ptr(p) { }

				eastl::unique_ptr<int> ptr;
			};
			EA_RESTORE_VC_WARNING()

			static_assert(eastl::is_trivial<a>::value == false, "failure");
			static_assert(eastl::is_trivially_constructible<a>::value == false, "failure");
			static_assert(eastl::is_trivially_copyable<a>::value == false, "failure");

			eastl::deque<a> d;

			EATEST_VERIFY(*d.emplace_back(new int(1)).ptr == 1);
			EATEST_VERIFY(*d.emplace_back(new int(2)).ptr == 2);
			EATEST_VERIFY(*d.emplace_back(new int(3)).ptr == 3);

			d.erase(d.begin() + 1);
		}
	#ifndef EASTL_OPENSOURCE
		EATEST_VERIFY(gEASTLTest_AllocationCount.load(eastl::memory_order_relaxed) == prevAllocCount);
	#endif
	}


	{ // Test erase / erase_if
		{
			eastl::deque<int> d = {1, 2, 3, 4, 5, 6, 7, 8, 9};

			auto numErased = eastl::erase(d, 2);
			EATEST_VERIFY((d == eastl::deque<int>{1, 3, 4, 5, 6, 7, 8, 9}));
		    EATEST_VERIFY(numErased == 1);

			numErased = eastl::erase(d, 7);
			EATEST_VERIFY((d == eastl::deque<int>{1, 3, 4, 5, 6, 8, 9}));
		    EATEST_VERIFY(numErased == 1);

			numErased = eastl::erase(d, 9);
			EATEST_VERIFY((d == eastl::deque<int>{1, 3, 4, 5, 6, 8}));
		    EATEST_VERIFY(numErased == 1);

			numErased = eastl::erase(d, 5);
			EATEST_VERIFY((d == eastl::deque<int>{1, 3, 4, 6, 8}));
		    EATEST_VERIFY(numErased == 1);

			numErased = eastl::erase(d, 3);
			EATEST_VERIFY((d == eastl::deque<int>{1, 4, 6, 8}));
		    EATEST_VERIFY(numErased == 1);
		}

		{
			eastl::deque<int> d = {1, 2, 3, 4, 5, 6, 7, 8, 9};
			auto numErased = eastl::erase_if(d, [](auto i) { return i % 2 == 0; });
			EATEST_VERIFY((d == eastl::deque<int>{1, 3, 5, 7, 9}));
		    EATEST_VERIFY(numErased == 4);
		}
	}

	// Tests for erase_unordered
	{
		{
			eastl::deque<int> vec = {0, 1, 2, 3};
			auto numErased = eastl::erase_unsorted(vec, 1);
			EATEST_VERIFY(numErased == 1);
			EATEST_VERIFY(VerifySequence(vec, {0, 3, 2}, "erase_unordered") );
		}
		{
			eastl::deque<int> vec = {};
			auto numErased = eastl::erase_unsorted(vec, 42);
			EATEST_VERIFY(numErased == 0);
			EATEST_VERIFY(vec.size() == 0);
		}
		// The following test checks that the correct implementation is called for deque by checking the order
		// of the remaining values. It is not a strict requirement that they have this order but it
		// is expected to be the result based on that it minimizes the amount of work.
		{
			eastl::deque<int> vec = {0, 1, 2, 3, 1, 5, 6, 1, 8, 9};
			auto numErased = eastl::erase_unsorted(vec, 1);
			EATEST_VERIFY(numErased == 3);
			EATEST_VERIFY(VerifySequence(vec, {0, 9, 2, 3, 8, 5, 6}, "erase_unordered") );
		}
	}

	// Tests for erase_unordered_if
	{
		{
			eastl::deque<int> vec = {0, 1, 2, 3};
			auto numErased = eastl::erase_unsorted_if(vec, [](const int& v) { return v % 2 == 1; });
			EATEST_VERIFY(numErased == 2);
			EATEST_VERIFY(VerifySequence(vec, {0, 2}, "erase_unordered_if") );
		}
		{
			eastl::deque<int> vec = {};
			auto numErased = eastl::erase_unsorted_if(vec, [](const int& v) { return v % 2 == 1; });
			EATEST_VERIFY(numErased == 0);
			EATEST_VERIFY(vec.size() == 0);
		}
		// The following test checks that the correct implementation is called for deque by checking the order
		// of the remaining values. It is not a strict requirement that they have this order but it
		// is expected to be the result based on that it minimizes the amount of work.
		{
			eastl::deque<int> vec = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9};
			auto numErased = eastl::erase_unsorted_if(vec, [](const int& v) { return v % 2 == 1; });
			EATEST_VERIFY(numErased == 5);
			EATEST_VERIFY(VerifySequence(vec, {0, 8, 2, 6, 4}, "erase_unordered_if") );
		}
	}

	{
		eastl::deque<TriviallyCopyableWithCopy> d1;
		eastl::deque<TriviallyCopyableWithCopy> d2{d1};
	}

	{
		eastl::deque<TriviallyCopyableWithMove> d1;
		eastl::deque<TriviallyCopyableWithMove> d2{ eastl::move(d1) };
	}

	{
		// unusual type - not well supported: eastl containers implicitly assume that ctor and operator= are both defined.
		eastl::deque<TriviallyCopyableWithCopyCtor> d1;
		eastl::deque<TriviallyCopyableWithCopyCtor> d2{ d1 };
	}

	{
		// unusual type - not well supported: eastl containers implicitly assume that ctor and operator= are both defined.
		eastl::deque<TriviallyCopyableWithMoveCtor> d1;
		eastl::deque<TriviallyCopyableWithMoveCtor> d2{ eastl::move(d1) };
	}

	{
		// our deque implementation always has allocations. this set_allocator() is unlike other container's set_allocator() member function in that it
		// actually frees allocations when assigning the allocator. this lack of consistency is unfortunate.
		eastl::deque<TestObject, InstanceAllocator, 16> d(0, TestObject(), InstanceAllocator(1));
		d.set_allocator(InstanceAllocator(2));
	}

	{
		// Random access iterator operations across subarrays, including between iterator and const_iterator.
		typedef eastl::deque<int, EASTLAllocatorType, 4> IntDeque4;

		IntDeque4 d;
		for(int i = 0; i < 20; ++i)
			d.push_front(i);

		IntDeque4::iterator       it  = d.begin() + 2;  // 17
		IntDeque4::const_iterator cit = d.cbegin() + 9; // 10

		EATEST_VERIFY((it[0] == 17) && (it[7] == 10) && (it[-2] == 19) && (cit[3] == 7) && (cit[-9] == 19));
		it[1] = 100;
		EATEST_VERIFY(d[3] == 100);
		EATEST_VERIFY((it < cit) && (cit > it) && (it <= cit) && (cit >= it) && !(cit < it) && !(it > cit) && (it <= it) && (it >= it) && !(it < it));
		EATEST_VERIFY(((cit - it) == 7) && ((it - cit) == -7) && ((3 + it) == (it + 3)) && ((7 + it) == cit) && ((cit - 7) == it));

		#if defined(EA_COMPILER_CPP20_ENABLED) && defined(__cpp_lib_ranges) && EASTL_STD_ITERATOR_CATEGORY_ENABLED
			static_assert(std::random_access_iterator<eastl::deque<int>::iterator>, "");
			static_assert(std::random_access_iterator<eastl::deque<int>::const_iterator>, "");
			static_assert(std::totally_ordered_with<eastl::deque<int>::iterator, eastl::deque<int>::const_iterator>, "");
			static_assert(std::ranges::random_access_range<const eastl::deque<int>>, "");

			std::ranges::sort(d);
			EATEST_VERIFY(std::ranges::is_sorted(d) && (d.back() == 100));
		#endif
	}

	{
		// const_iterator gives const access, like std::deque's.
		typedef TestObjectDeque::iterator       Iterator;
		typedef TestObjectDeque::const_iterator ConstIterator;

		static_assert(eastl::is_same<ConstIterator::reference, const TestObject&>::value, "deque const_iterator::reference");
		static_assert(eastl::is_same<ConstIterator::pointer, const TestObject*>::value, "deque const_iterator::pointer");
		static_assert(eastl::is_same<eastl::iterator_traits<ConstIterator>::reference, const TestObject&>::value, "deque const_iterator traits");
		static_assert(eastl::is_same<decltype(*eastl::declval<ConstIterator&>()), const TestObject&>::value, "deque const_iterator::operator*");
		static_assert(eastl::is_same<decltype(eastl::declval<ConstIterator&>()[0]), const TestObject&>::value, "deque const_iterator::operator[]");
		static_assert(eastl::is_same<decltype(eastl::declval<ConstIterator&>().operator->()), const TestObject*>::value, "deque const_iterator::operator->");
		static_assert(!eastl::is_assignable<decltype(*eastl::declval<ConstIterator&>()), TestObject>::value, "deque const_iterator writes");

		static_assert(eastl::is_same<Iterator::reference, TestObject&>::value, "deque iterator::reference");
		static_assert(eastl::is_same<Iterator::pointer, TestObject*>::value, "deque iterator::pointer");
		static_assert(eastl::is_assignable<decltype(*eastl::declval<Iterator&>()), TestObject>::value, "deque iterator writes");

		#if defined(EA_COMPILER_CPP20_ENABLED) && defined(__cpp_lib_ranges)
			static_assert(eastl::is_same<std::iter_reference_t<ConstIterator>, const TestObject&>::value, "iter_reference_t");
			static_assert(eastl::is_same<std::iter_reference_t<Iterator>, TestObject&>::value, "iter_reference_t");
		#endif

		TestObjectDeque d(3);
		d[1].mX = 7;
		const TestObjectDeque& cd = d;
		EATEST_VERIFY((cd.begin()[1].mX == 7) && ((cd.begin() + 1)->mX == 7) && ((*(cd.end() - 2)).mX == 7));
	}

#if defined(EA_COMPILER_HAS_THREE_WAY_COMPARISON)

	{ // Test <=>
	    eastl::deque<int> d1 = {1, 2, 3, 4, 5, 6, 7, 8, 9};
	    eastl::deque<int> d2 = {9, 8, 7, 6, 5, 4, 3, 2, 1};
	    eastl::deque<int> d3 = {1, 2, 3, 4, 5};
	    eastl::deque<int> d4 = {10};

		EATEST_VERIFY(d1 != d2);
		EATEST_VERIFY(d1 < d2);
		EATEST_VERIFY(d1 != d3);
		EATEST_VERIFY(d1 > d3);
		EATEST_VERIFY(d4 > d1);
		EATEST_VERIFY(d4 > d2);
		EATEST_VERIFY(d4 > d3);

		EATEST_VERIFY((d1 <=> d2) != 0);
		EATEST_VERIFY((d1 <=> d2) < 0);
		EATEST_VERIFY((d1 <=> d3) != 0);
		EATEST_VERIFY((d1 <=> d3) > 0);
		EATEST_VERIFY((d4 <=> d1) > 0);
		EATEST_VERIFY((d4 <=> d2) > 0);
		EATEST_VERIFY((d4 <=> d3) > 0);
	}
#endif

	// Member functions that must work with move-only element types, as they do in std::deque.
	{
		typedef eastl::deque<eastl::unique_ptr<int>, EASTLAllocatorType, 8> MoveOnlyDeque; // A small subarray size, so that operations cross subarrays.

		MoveOnlyDeque d1(20); // deque(size_type n)
		EATEST_VERIFY(d1.size() == 20);
		EATEST_VERIFY(eastl::all_of(d1.begin(), d1.end(), [](const eastl::unique_ptr<int>& p) { return p == nullptr; }));

		d1.resize(45); // resize(size_type n)
		EATEST_VERIFY(d1.size() == 45);
		EATEST_VERIFY(eastl::all_of(d1.begin(), d1.end(), [](const eastl::unique_ptr<int>& p) { return p == nullptr; }));
		d1.resize(3);
		EATEST_VERIFY(d1.size() == 3);

		eastl::unique_ptr<int> src[10];
		for(int i = 0; i < 10; i++)
			src[i].reset(new int(i));

		d1.assign(eastl::make_move_iterator(src), eastl::make_move_iterator(src + 10)); // assign(first, last)
		EATEST_VERIFY(d1.size() == 10);
		for(int i = 0; i < 10; i++)
			EATEST_VERIFY((src[i] == nullptr) && (*d1[(eastl_size_t)i] == i));

		d1.assign(eastl::make_move_iterator(src), eastl::make_move_iterator(src + 4)); // Assign fewer elements, from moved-from elements.
		EATEST_VERIFY(d1.size() == 4);
		EATEST_VERIFY(eastl::all_of(d1.begin(), d1.end(), [](const eastl::unique_ptr<int>& p) { return p == nullptr; }));
	}

	// insert(position, first, last) shifts the existing elements and must keep values and order, for every position and count.
	{
		typedef eastl::deque<eastl::unique_ptr<int>, EASTLAllocatorType, 8> MoveOnlyDeque;

		for(int nExisting = 0; nExisting <= 20; nExisting += 5)
		{
			for(int nPosition = 0; nPosition <= nExisting; nPosition++)
			{
				for(int nInserted = 0; nInserted <= 20; nInserted += 3)
				{
					MoveOnlyDeque d;
					eastl::vector<int> expected;
					eastl::vector<eastl::unique_ptr<int> > src;

					for(int i = 0; i < nExisting; i++)
					{
						d.push_back(eastl::make_unique<int>(i));
						expected.push_back(i);
					}
					for(int i = 0; i < nInserted; i++)
						src.push_back(eastl::make_unique<int>(100 + i));
					expected.insert(expected.begin() + nPosition, 0, 0);
					for(int i = 0; i < nInserted; i++)
						expected.insert(expected.begin() + nPosition + i, 100 + i);

					MoveOnlyDeque::iterator it = d.insert(d.begin() + nPosition, eastl::make_move_iterator(src.begin()), eastl::make_move_iterator(src.end()));
					EATEST_VERIFY((it - d.begin()) == nPosition);
					EATEST_VERIFY(d.size() == expected.size());
					EATEST_VERIFY(d.validate());
					for(eastl_size_t i = 0; (i < d.size()) && (i < expected.size()); i++)
						EATEST_VERIFY(*d[i] == expected[i]);
				}
			}
		}

		// Copyable elements.
		eastl::deque<int, EASTLAllocatorType, 8> dInt;
		const int intSrc[7] = { 100, 101, 102, 103, 104, 105, 106 };
		for(int i = 0; i < 25; i++)
			dInt.push_back(i);
		dInt.insert(dInt.begin() + 11, intSrc, intSrc + 7);
		dInt.insert(dInt.begin() + 2, intSrc, intSrc + 7);
		dInt.insert(dInt.end() - 3, intSrc, intSrc + 7);
		eastl::vector<int> expectedInt;
		for(int i = 0; i < 25; i++)
			expectedInt.push_back(i);
		expectedInt.insert(expectedInt.begin() + 11, intSrc, intSrc + 7);
		expectedInt.insert(expectedInt.begin() + 2, intSrc, intSrc + 7);
		expectedInt.insert(expectedInt.end() - 3, intSrc, intSrc + 7);
		EATEST_VERIFY(dInt.size() == expectedInt.size());
		EATEST_VERIFY(eastl::equal(dInt.begin(), dInt.end(), expectedInt.begin()));
	}

	return nErrorCount;
}
























