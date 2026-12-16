#define HASHMAP_TEMPLATE_TYPE template<typename Key, typename Value, typename Hasher>
#define HASHMAP_CLASS HashMap<Key, Value, Hasher>

namespace keyh
{
	HASHMAP_TEMPLATE_TYPE
	HASHMAP_CLASS::~HashMap()
	{
		clear();
	}
	
	HASHMAP_TEMPLATE_TYPE
	HASHMAP_CLASS::HashMap(HashMap && other) noexcept
		: Base(other._capacity, other._size), _buckets(other._buckets)
	{
		other._buckets = nullptr;
		other._capacity = 0;
		other._size = 0;
	}
	
	HASHMAP_TEMPLATE_TYPE
	HASHMAP_CLASS& HASHMAP_CLASS::operator=(HashMap && other) noexcept
	{
		if (this != &other)
		{
			clear();
			_buckets = other._buckets;
			Base::_size = other._size;
			Base::_capacity = other._capacity;
			other._buckets = nullptr;
			other.Base::_capacity = 0;
			other.Base::_size = 0;
		}
		return *this;
	}

	HASHMAP_TEMPLATE_TYPE
	Value& HASHMAP_CLASS::operator[](const Key& key)
	{
		size_t hash = _hasher(key);
		FindResult result = find(key, &hash);
		if (!result.isFound())
		{
			insert(key, Value{}, false, &hash);
			result = find(key, &hash);
		}
		return *result.value();
	}

	HASHMAP_TEMPLATE_TYPE
	HASHMAP_CLASS::InsertResult HASHMAP_CLASS::insert(const Key& key, const Value& value, bool replace, size_t* hashCache)
	{
		return insertImpl(replace, hashCache, key, value);
	}

	HASHMAP_TEMPLATE_TYPE
	HASHMAP_CLASS::InsertResult HASHMAP_CLASS::insert(const Key& key, Value&& value, bool replace, size_t* hashCache)
	{
		return insertImpl(replace, hashCache, key, keyh::move(value));
	}

	HASHMAP_TEMPLATE_TYPE
	HASHMAP_CLASS::InsertResult HASHMAP_CLASS::insert(Key&& key, Value&& value, bool replace, size_t* hashCache)
	{
		return insertImpl(replace, hashCache, keyh::move(key), keyh::move(value));
	}

	HASHMAP_TEMPLATE_TYPE
	HASHMAP_CLASS::FindResult HASHMAP_CLASS::find(const Key& key, size_t* hashCache)
	{
		return findImpl(key, hashCache);
	}

	HASHMAP_TEMPLATE_TYPE
	HASHMAP_CLASS::ConstFindResult HASHMAP_CLASS::find(const Key& key, size_t* hashCache) const
	{
		return findImpl(key, hashCache);
	}

	HASHMAP_TEMPLATE_TYPE
	bool HASHMAP_CLASS::remove(const Key& key, size_t* hashCache)
	{
		return removeImpl(key, hashCache);
	}

	HASHMAP_TEMPLATE_TYPE
	HASHMAP_CLASS::InsertResult HASHMAP_CLASS::makeInsertResult(Bucket* bucket, HashUtil::InsertStatus status)
	{
		return InsertResult(bucket->value(), status);
	}

	HASHMAP_TEMPLATE_TYPE
	HASHMAP_CLASS::FindResult HASHMAP_CLASS::makeFindResult(Bucket* bucket, bool found)
	{
		return FindResult(bucket ? MemoryUtil::addressOf(bucket->value()) : nullptr, found);
	}

	HASHMAP_TEMPLATE_TYPE
	HASHMAP_CLASS::ConstFindResult HASHMAP_CLASS::makeFindResult(const Bucket* bucket, bool found) const
	{
		using ConstValue = HashConstFindValue_t<Value>;
		return ConstFindResult(bucket ? const_cast<ConstValue*>(MemoryUtil::addressOf(bucket->value())) : nullptr, found);
	}
}

#undef HASHMAP_TEMPLATE_TYPE
#undef HASHMAP_CLASS
