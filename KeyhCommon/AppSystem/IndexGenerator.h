#pragma once

namespace keyh
{
	template<bool UseAllocateMutex, bool UseDeallocateMutex>
	class IndexGenerator;

	using SafeIndexGenerator = IndexGenerator<true, true>;
	using UnsafeIndexGenerator = IndexGenerator<false, false>;
	using AllocateSafeIndexGenerator = IndexGenerator<true, false>;
	using DeallocateSafeIndexGenerator = IndexGenerator<false, true>;

	template<bool UseAllocateMutex, bool UseDeallocateMutex>
	class IndexHandle
	{
		template<bool UseAllocateMutex, bool UseDeallocateMutex>
		friend class IndexGenerator;

	public:
		IndexHandle() = default;

	private:
		explicit IndexHandle(
			uint32 index
			, IndexGenerator<UseAllocateMutex, UseDeallocateMutex>* parent
		);

	public:
		~IndexHandle();

	public:
		REMOVE_COPY(IndexHandle);
		DEFAULT_MOVE(IndexHandle);

	private:
		uint32 _index = kInvalidUint32;
		IndexGenerator<UseAllocateMutex, UseDeallocateMutex>* _parent = nullptr;

	public:
		inline uint32 getIndex() const { return _index; }
	};

	using SafeIndexHandle = IndexHandle<true, true>;
	using UnsafeIndexHandle = IndexHandle<false, false>;
	using AllocateSafeIndexHandle = IndexHandle<true, false>;
	using DeallocateSafeIndexHandle = IndexHandle<false, true>;

	template<bool UseMutex>
	class MutexStorage
	{};

	template<>
	class MutexStorage<true>
	{
	protected:
		Mutex _mutex;
	};

	template<bool UseAllocateMutex, bool UseDeallocateMutex>
	class IndexGenerator : protected MutexStorage<UseAllocateMutex || UseDeallocateMutex>
	{
	public:
		IndexGenerator(uint32 count);
		~IndexGenerator();

	private:
		const uint32	_count;
		Queue<uint32>	_indexQueue;
	
	public:
		IndexHandle<UseAllocateMutex, UseDeallocateMutex>	allocateIndex();

	public:
		void deallocateIndex(IndexHandle<UseAllocateMutex, UseDeallocateMutex>& indexHandle);
	};
}

