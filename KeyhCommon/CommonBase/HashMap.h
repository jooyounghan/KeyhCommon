#pragma once
#include "HashCore.h"
#include "HashContainerBase.h"

namespace keyh
{
	template<typename Key, typename Value, typename HasherType = FNV1aHash<Key>>
	class HashMap : public HashContainerBase<HashMap<Key, Value, HasherType>>
	{
	private:
		using Base = HashContainerBase<HashMap<Key, Value, HasherType>>;
		friend class HashContainerBase<HashMap<Key, Value, HasherType>>;
		
	protected:
		using Base::_capacity;
		using Base::_size;
		using Base::insertImpl;
		using Base::findImpl;
		using Base::removeImpl;

	public:
		using Hasher = HasherType;
		using Base::clear;

		using Bucket = HashBucket<Key, Value>;
		using InsertResult = HashInsertResult<Value>;
		using FindResult = HashFindResult<Value>;
		using ConstFindResult = HashFindResult<HashConstFindValue_t<Value>>;
		using Iterator = typename Base::Iterator;
		using ConstIterator = typename Base::ConstIterator;

	public:
		HashMap() = default;
		~HashMap();

	public:
		REMOVE_COPY(HashMap);

	public:
		HashMap(HashMap&& other) noexcept;
		HashMap& operator=(HashMap&& other) noexcept;

	private:
		Bucket* _buckets = nullptr;
		Hasher	_hasher;

	public:
		Value& operator[](const Key& key);

		// hashCache is optional and, when non-null, must point to a valid precomputed hash value for key.
		InsertResult	insert(const Key& key, const Value& value, bool replace = false, size_t* hashCache = nullptr);
		InsertResult	insert(const Key& key, Value&& value, bool replace = false, size_t* hashCache = nullptr);
		InsertResult	insert(Key&& key, Value&& value, bool replace = false, size_t* hashCache = nullptr);
		FindResult	find(const Key& key, size_t* hashCache = nullptr);
		ConstFindResult	find(const Key& key, size_t* hashCache = nullptr) const;
		bool			remove(const Key& key, size_t* hashCache = nullptr);

	private:
		InsertResult	makeInsertResult(Bucket* bucket, HashUtil::InsertStatus status);
		FindResult		makeFindResult(Bucket* bucket, bool found);
		ConstFindResult	makeFindResult(const Bucket* bucket, bool found) const;
	};
}
#include "HashMap.hpp"
