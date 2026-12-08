#include "AppSystemPch.h"
#include "IndexGenerator.h"

#define INDEX_TEMPLATE template<bool UseAllocateMutex, bool UseDeallocateMutex>
#define INDEX_HANDLE IndexHandle<UseAllocateMutex, UseDeallocateMutex>
#define INDEX_GENERATOR IndexGenerator<UseAllocateMutex, UseDeallocateMutex>

namespace keyh
{
	INDEX_TEMPLATE
	INDEX_HANDLE::IndexHandle(
		uint32 index
		, INDEX_GENERATOR* parent
	)
		: _index(index), _parent(parent)
	{
	
	}

	INDEX_TEMPLATE
	INDEX_HANDLE::~IndexHandle()
	{
		if (_index != kInvalidUint32 && _parent == nullptr)
		{
			KEYH_ASSERT(false, "Parent is nullptr");
		}

		if (_parent != nullptr)
		{
			_parent->deallocateIndex(*this);
		}
	}


	INDEX_TEMPLATE
	INDEX_GENERATOR::IndexGenerator(uint32 count)
		: _count(count)
	{
		_indexQueue.reserve(_count);
		for (uint32 i = 0; i < _count; ++i)
		{
			_indexQueue.push(i);
		}
	}

	INDEX_TEMPLATE
	INDEX_GENERATOR::~IndexGenerator()
	{
		if (_indexQueue.size() != _count)
		{
			KEYH_ASSERT(false, "IndexGenerator is not fully deallocated.");
		}
	}

	INDEX_TEMPLATE
	INDEX_HANDLE INDEX_GENERATOR::allocateIndex()
	{
		if constexpr(UseAllocateMutex)
		{
			this->_mutex.lock();
		}
		uint32 index = _indexQueue.front();
		_indexQueue.pop();

		if constexpr (UseAllocateMutex)
		{
			this->_mutex.unlock();
		}

		return INDEX_HANDLE(index, this);
	}

	INDEX_TEMPLATE
	void INDEX_GENERATOR::deallocateIndex(INDEX_HANDLE& indexHandle)
	{
		if constexpr (UseDeallocateMutex)
		{
			this->_mutex.lock();
		}

		uint32 index = indexHandle._index;
		if (index == kInvalidUint32)
		{
			KEYH_ASSERT_DEV(false, "IndexHandle is not allocated.");
			return;
		}

		_indexQueue.push(index);
		indexHandle._index = kInvalidUint32;
		indexHandle._parent = nullptr;

		if constexpr (UseDeallocateMutex)
		{
			this->_mutex.unlock();
		}
	}


	template class IndexHandle<true, true>;
	template class IndexHandle<true, false>;
	template class IndexHandle<false, true>;
	template class IndexHandle<false, false>;

	template class IndexGenerator<true, true>;
	template class IndexGenerator<true, false>;
	template class IndexGenerator<false, true>;
	template class IndexGenerator<false, false>;
}

#undef INDEX_TEMPLATE
#undef INDEX_HANDLE
#undef INDEX_GENERATOR