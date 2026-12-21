#include "ReflectPropertyPolicy.h"
namespace keyh
{
#pragma region Base
	template<typename T>
	bool ReflectPropertyPolicy<T>::isDefault(const T& value)
	{
		return isEqual(T{}, value);
	}

	template<typename T>
	bool ReflectPropertyPolicy<T>::isEqual(const T& a, const T& b)
	{
		if constexpr (IsReflectObject_v<T>)
		{
			const IReflectObject& reflectObjectA = a;
			const IReflectObject& reflectObjectB = b;
			return reflectObjectA.isEqual(&reflectObjectB);
		}
		else if constexpr (IsSame_v<T, DynamicDataBuffer<byte>>)
		{
			return a.size() == b.size()
				&& (a.size() == 0 || memcmp(a.getBuffer(), b.getBuffer(), a.size()) == 0);
		}
		else
		{
			return a == b;
		}
	}

	template<typename T>
	void ReflectPropertyPolicy<T>::serializeToJson(IBuffer* buffer, const T& value, size_t depth, bool pretty)
	{
		return ReflectPropertySerializer<T>::serializeToJson(buffer, value, depth, pretty);
	}

	template<typename T>
	void ReflectPropertyPolicy<T>::deserializeFromJson(const JsonValue& json, T& value)
	{
		return ReflectPropertySerializer<T>::deserializeFromJson(json, value);
	}

	template<typename T>
	void ReflectPropertyPolicy<T>::serializeToBinary(IBuffer* buffer, const T& value)
	{
		return ReflectPropertySerializer<T>::serializeToBinary(buffer, value);
	}

	template<typename T>
	size_t ReflectPropertyPolicy<T>::deserializeFromBinary(const void* data, size_t size, T& value)
	{
		return ReflectPropertySerializer<T>::deserializeFromBinary(data, size, value);
	}
#pragma endregion

#pragma region Ptr Policy
	template<typename ElementType>
	bool ReflectPropertyPolicy<Ptr<ElementType>>::isDefault(const Ptr<ElementType>& value)
	{
		return value.get() == nullptr;
	}

	template<typename ElementType>
	bool ReflectPropertyPolicy<Ptr<ElementType>>::isEqual(const Ptr<ElementType>& a, const Ptr<ElementType>& b)
	{
		return isElementEqual(a.get(), b.get());
	}

	template<typename ElementType>
	bool ReflectPropertyPolicy<Ptr<ElementType>>::isElementEqual(const ElementType* left, const ElementType* right)
	{
		if (left == nullptr || right == nullptr)
			return left == right;
		return ReflectPropertyPolicy<ElementType>::isEqual(*left, *right);
	}

	template<typename ElementType>
	void ReflectPropertyPolicy<Ptr<ElementType>>::serializeToJson(IBuffer* buffer, const Ptr<ElementType>& value, size_t depth, bool pretty)
	{
		serializeElementToJson(buffer, value.get(), depth, pretty);
	}

	template<typename ElementType>
	void ReflectPropertyPolicy<Ptr<ElementType>>::serializeElementToJson(IBuffer* buffer, const ElementType* element, size_t depth, bool pretty)
	{
		if (element == nullptr)
		{
			buffer->writeBytes("\"null\"", 6);
			return;
		}
		if constexpr (IsReflectObject_v<ElementType>)
		{
			const StringViewA typeName = ReflectTypeRegistry<ElementType>::findName(*element);
			if (!typeName.empty())
			{
				buffer->writeBytes("{\"$type\":\"", 10);
				buffer->writeBytes(typeName.c_str(), typeName.size());
				buffer->writeBytes("\",\"$value\":", 11);
				ReflectPropertyPolicy<ElementType>::serializeToJson(buffer, *element, depth + 1, pretty);
				buffer->writeBytes("}", 1);
				return;
			}
		}
		ReflectPropertyPolicy<ElementType>::serializeToJson(buffer, *element, depth, pretty);
	}

	template<typename ElementType>
	void ReflectPropertyPolicy<Ptr<ElementType>>::deserializeFromJson(const JsonValue& json, Ptr<ElementType>& value)
	{
		Ptr<ElementType> result;
		JsonValue payload = json;
		if (!readElementJsonHeader(json, result, payload))
			return;
		if (result.get() != nullptr)
			ReflectPropertyPolicy<ElementType>::deserializeFromJson(payload, *result.get());
		value = keyh::move(result);
	}

	template<typename ElementType>
	bool ReflectPropertyPolicy<Ptr<ElementType>>::readElementJsonHeader(const JsonValue& json, Ptr<ElementType>& element, JsonValue& payload)
	{
		if (!json.isValid())
			return false;
		if (json.getValueType() == JsonUtil::TapeType::String && json.getStringValue() == "null")
		{
			element = nullptr;
			return true;
		}
		if constexpr (IsReflectObject_v<ElementType>)
		{
			if (json.getValueType() != JsonUtil::TapeType::ObjectStart)
				return false;
			const JsonObject object = json.getObjectValue();
			StringViewA typeName;
			bool hasType = false;
			bool hasValue = false;
			size_t keyCount = 0;
			for (JsonKey key = object.getFirstKey(); key.isValid(); key = object.getNextKey(key))
			{
				++keyCount;
				if (key.getKeyName() == "$type")
				{
					if (hasType || key.getValue().getValueType() != JsonUtil::TapeType::String)
						return false;
					hasType = true;
					typeName = key.getValue().getStringValue();
				}
				else if (key.getKeyName() == "$value")
				{
					if (hasValue || key.getValue().getValueType() != JsonUtil::TapeType::ObjectStart)
						return false;
					hasValue = true;
					payload = key.getValue();
				}
			}
			if ((hasType || hasValue) && (!hasType || !hasValue || keyCount != 2))
				return false;
			element = hasType ? ReflectTypeRegistry<ElementType>::create(typeName)
				: ReflectTypeRegistry<ElementType>::createLegacy();
		}
		else
		{
			element = makePtr<ElementType>();
		}
		return element.get() != nullptr;
	}

	template<typename ElementType>
	void ReflectPropertyPolicy<Ptr<ElementType>>::serializeToBinary(IBuffer* buffer, const Ptr<ElementType>& value)
	{
		serializeElementToBinary(buffer, value.get());
	}

	template<typename ElementType>
	void ReflectPropertyPolicy<Ptr<ElementType>>::serializeElementToBinary(IBuffer* buffer, const ElementType* element)
	{
		if constexpr (IsReflectObject_v<ElementType>)
		{
			if (element != nullptr)
			{
				const StringViewA typeName = ReflectTypeRegistry<ElementType>::findName(*element);
				if (!typeName.empty())
				{
					const ReflectObjectMarker marker = ReflectObjectMarker::ObjectWithRegisteredType;
					const uint64 nameSize = typeName.size();
					buffer->writeBytes(&marker, sizeof(marker));
					buffer->writeBytes(&nameSize, sizeof(nameSize));
					buffer->writeBytes(typeName.c_str(), typeName.size());
					ReflectPropertyPolicy<ElementType>::serializeToBinary(buffer, *element);
					return;
				}
			}
		}
		const ReflectObjectMarker marker = element != nullptr ? ReflectObjectMarker::Object : ReflectObjectMarker::Null;
		buffer->writeBytes(&marker, sizeof(marker));
		if (element != nullptr)
			ReflectPropertyPolicy<ElementType>::serializeToBinary(buffer, *element);
	}

	template<typename ElementType>
	size_t ReflectPropertyPolicy<Ptr<ElementType>>::deserializeFromBinary(const void* data, size_t size, Ptr<ElementType>& value)
	{
		Ptr<ElementType> result;
		const size_t offset = readElementBinaryHeader(data, size, result);
		if (offset == kInvalidSizeT)
			return kInvalidSizeT;
		const size_t consumed = deserializeElementFromBinary(data, size, offset, result.get());
		if (consumed == kInvalidSizeT)
			return kInvalidSizeT;
		value = keyh::move(result);
		return consumed;
	}

	template<typename ElementType>
	size_t ReflectPropertyPolicy<Ptr<ElementType>>::readElementBinaryHeader(const void* data, size_t size, Ptr<ElementType>& element)
	{
		if (data == nullptr || size == 0)
			return kInvalidSizeT;
		const ReflectObjectMarker marker = static_cast<ReflectObjectMarker>(*static_cast<const uint8*>(data));
		if (marker != ReflectObjectMarker::Null
			&& marker != ReflectObjectMarker::Object
			&& marker != ReflectObjectMarker::ObjectWithRegisteredType)
			return kInvalidSizeT;
		if (marker == ReflectObjectMarker::Null)
		{
			element = nullptr;
			return sizeof(uint8);
		}
		size_t offset = sizeof(uint8);
		if constexpr (IsReflectObject_v<ElementType>)
		{
			if (marker == ReflectObjectMarker::ObjectWithRegisteredType)
			{
				uint64 nameSize = 0;
				if (size - offset < sizeof(nameSize))
					return kInvalidSizeT;
				memcpy(&nameSize, static_cast<const byte*>(data) + offset, sizeof(nameSize));
				offset += sizeof(nameSize);
				if (nameSize == 0 || nameSize > size - offset)
					return kInvalidSizeT;
				const StringViewA typeName(static_cast<const char*>(data) + offset, static_cast<size_t>(nameSize));
				element = ReflectTypeRegistry<ElementType>::create(typeName);
				offset += static_cast<size_t>(nameSize);
			}
			else
				element = ReflectTypeRegistry<ElementType>::createLegacy();
		}
		else
		{
			if (marker != ReflectObjectMarker::Object)
				return kInvalidSizeT;
			element = makePtr<ElementType>();
		}
		return element.get() != nullptr ? offset : kInvalidSizeT;
	}

	template<typename ElementType>
	size_t ReflectPropertyPolicy<Ptr<ElementType>>::deserializeElementFromBinary(const void* data, size_t size, size_t offset, ElementType* element)
	{
		if (element == nullptr)
			return offset;
		const size_t consumed = ReflectPropertyPolicy<ElementType>::deserializeFromBinary(
			static_cast<const byte*>(data) + offset, size - offset, *element);
		if (consumed == kInvalidSizeT || consumed > size - offset)
			return kInvalidSizeT;
		return offset + consumed;
	}
#pragma endregion

#pragma region Vector Policy
	template<typename ElementType>
	bool ReflectPropertyPolicy<Vector<ElementType>>::isDefault(const Vector<ElementType>& value)
	{
		return value.empty();
	}

	template<typename ElementType>
	bool ReflectPropertyPolicy<Vector<ElementType>>::isEqual(const Vector<ElementType>& a, const Vector<ElementType>& b)
	{
		if (a.size() != b.size())
			return false;

		for (size_t i = 0; i < a.size(); ++i)
		{
			if (ReflectPropertyPolicy<ElementType>::isEqual(a[i], b[i]) == false)
				return false;
		}
		return true;
	}

	template<typename ElementType>
	void ReflectPropertyPolicy<Vector<ElementType>>::serializeToJson(IBuffer* buffer, const Vector<ElementType>& value, size_t depth, bool pretty)
	{
		buffer->writeBytes(&ReflectionUtil::kArrayBegin, 1);
		if (pretty && value.empty() == false)
		{
			const char newline = '\n';
			buffer->writeBytes(&newline, 1);
		}
		for (size_t i = 0; i < value.size(); ++i)
		{
			if (i > 0)
			{
				buffer->writeBytes(&ReflectionUtil::kDelimiter, 1);
				if (pretty)
				{
					const char newline = '\n';
					buffer->writeBytes(&newline, 1);
				}
			}

			if (pretty)
			{
				for (size_t indent = 0; indent < depth + 1; ++indent)
				{
					buffer->writeBytes("  ", 2);
				}
			}

			ReflectPropertyPolicy<ElementType>::serializeToJson(buffer, value[i], depth + 1, pretty);
		}
		if (pretty && value.empty() == false)
		{
			const char newline = '\n';
			buffer->writeBytes(&newline, 1);
			for (size_t indent = 0; indent < depth; ++indent)
			{
				buffer->writeBytes("  ", 2);
			}
		}
		buffer->writeBytes(&ReflectionUtil::kArrayEnd, 1);
	}
	
	template<typename ElementType>
	void ReflectPropertyPolicy<Vector<ElementType>>::deserializeFromJson(const JsonValue& json, Vector<ElementType>&value)
	{
		JsonArray jsonArray = json.getArrayValue();
		for (JsonValue jsonValue = jsonArray.getFirstValue(); jsonValue.isValid(); jsonValue = jsonArray.getNextValue(jsonValue))
		{
			ElementType& element = value.push_back(ElementType());
			ReflectPropertyPolicy<ElementType>::deserializeFromJson(jsonValue, element);
		}
	}
	
	template<typename ElementType>
	void ReflectPropertyPolicy<Vector<ElementType>>::serializeToBinary(IBuffer * buffer, const Vector<ElementType>&value)
	{
		const uint64 count = value.size();
		buffer->writeBytes(&count, sizeof(count));
		for (const ElementType& element : value)
		{
			ReflectPropertyPolicy<ElementType>::serializeToBinary(buffer, element);
		}
	}
	template<typename ElementType>
	
	size_t ReflectPropertyPolicy<Vector<ElementType>>::deserializeFromBinary(const void* data, size_t size, Vector<ElementType>&value)
	{
		uint64 count = 0;
		if (data == nullptr || size < sizeof(count))
			return kInvalidSizeT;
		memcpy(&count, data, sizeof(count));
		size_t offset = sizeof(count);
		Vector<ElementType> result;
		for (uint64 i = 0; i < count; ++i)
		{
			ElementType& element = result.push_back(ElementType{});
			const size_t consumed = ReflectPropertyPolicy<ElementType>::deserializeFromBinary(static_cast<const byte*>(data) + offset, size - offset, element);
			if (consumed == kInvalidSizeT || consumed > size - offset)
				return kInvalidSizeT;
			offset += consumed;
		}
		value = keyh::move(result);
		return offset;
	}
#pragma endregion

#pragma region OwnerVector Policy
	template<typename ElementType>
	bool ReflectPropertyPolicy<OwnerVector<ElementType>>::isDefault(const OwnerVector<ElementType>& value)
	{
		return value.size() == 0;
	}

	template<typename ElementType>
	bool ReflectPropertyPolicy<OwnerVector<ElementType>>::isEqual(const OwnerVector<ElementType>& a, const OwnerVector<ElementType>& b)
	{
		if (a.size() != b.size())
			return false;

		for (size_t i = 0; i < a.size(); ++i)
		{
			if (!ReflectPropertyPolicy<Ptr<ElementType>>::isElementEqual(a[i], b[i]))
				return false;
		}
		return true;
	}

	template<typename ElementType>
	void ReflectPropertyPolicy<OwnerVector<ElementType>>::serializeToJson(IBuffer* buffer, const OwnerVector<ElementType>& value, size_t depth, bool pretty)
	{
		buffer->writeBytes(&ReflectionUtil::kArrayBegin, 1);
		if (pretty && value.size() > 0)
		{
			const char newline = '\n';
			buffer->writeBytes(&newline, 1);
		}

		for (size_t i = 0; i < value.size(); ++i)
		{
			if (i > 0)
			{
				buffer->writeBytes(&ReflectionUtil::kDelimiter, 1);
				if (pretty)
				{
					const char newline = '\n';
					buffer->writeBytes(&newline, 1);
				}
			}

			if (pretty)
			{
				for (size_t indent = 0; indent < depth + 1; ++indent)
				{
					buffer->writeBytes("  ", 2);
				}
			}

			ReflectPropertyPolicy<Ptr<ElementType>>::serializeElementToJson(buffer, value[i], depth + 1, pretty);
		}

		if (pretty && value.size() > 0)
		{
			const char newline = '\n';
			buffer->writeBytes(&newline, 1);
			for (size_t indent = 0; indent < depth; ++indent)
			{
				buffer->writeBytes("  ", 2);
			}
		}
		buffer->writeBytes(&ReflectionUtil::kArrayEnd, 1);
	}

	template<typename ElementType>
	void ReflectPropertyPolicy<OwnerVector<ElementType>>::deserializeFromJson(const JsonValue& json, OwnerVector<ElementType>& value)
	{
		const StringViewA rawJson = json.getRawJsonValue();
		KEYH_ASSERT_ARGS(json.isValid() && json.getValueType() == JsonUtil::TapeType::ArrayStart,
			"OwnerVector JSON value must be an array (type %u, value '%.*s').",
			static_cast<unsigned int>(json.isValid() ? json.getValueType() : JsonUtil::TapeType::ObjectEnd),
			static_cast<int>(rawJson.length()), rawJson.data() != nullptr ? rawJson.data() : "");
		if (!json.isValid() || json.getValueType() != JsonUtil::TapeType::ArrayStart)
			return;
		OwnerVector<ElementType> result;
		JsonArray jsonArray = json.getArrayValue();
		for (JsonValue jsonValue = jsonArray.getFirstValue(); jsonValue.isValid(); jsonValue = jsonArray.getNextValue(jsonValue))
		{
			Ptr<ElementType> owned;
			JsonValue payload = jsonValue;
			if (!ReflectPropertyPolicy<Ptr<ElementType>>::readElementJsonHeader(jsonValue, owned, payload))
				return;
			ElementType* element = result.push_back(keyh::move(owned));
			if (element != nullptr)
				ReflectPropertyPolicy<ElementType>::deserializeFromJson(payload, *element);
		}
		value = keyh::move(result);
	}

	template<typename ElementType>
	void ReflectPropertyPolicy<OwnerVector<ElementType>>::serializeToBinary(IBuffer* buffer, const OwnerVector<ElementType>& value)
	{
		const uint64 count = value.size();
		buffer->writeBytes(&count, sizeof(count));
		for (const ElementType* element : value)
		{
			ReflectPropertyPolicy<Ptr<ElementType>>::serializeElementToBinary(buffer, element);
		}
	}

	template<typename ElementType>
	size_t ReflectPropertyPolicy<OwnerVector<ElementType>>::deserializeFromBinary(const void* data, size_t size, OwnerVector<ElementType>& value)
	{
		uint64 count = 0;
		if (data == nullptr || size < sizeof(count))
			return kInvalidSizeT;
		memcpy(&count, data, sizeof(count));
		size_t offset = sizeof(count);
		OwnerVector<ElementType> result;
		for (uint64 i = 0; i < count; ++i)
		{
			const byte* elementData = static_cast<const byte*>(data) + offset;
			const size_t elementSize = size - offset;
			Ptr<ElementType> owned;
			const size_t headerSize = ReflectPropertyPolicy<Ptr<ElementType>>::readElementBinaryHeader(elementData, elementSize, owned);
			if (headerSize == kInvalidSizeT)
				return kInvalidSizeT;
			ElementType* element = result.push_back(keyh::move(owned));
			const size_t consumed = ReflectPropertyPolicy<Ptr<ElementType>>::deserializeElementFromBinary(elementData, elementSize, headerSize, element);
			if (consumed == kInvalidSizeT)
				return kInvalidSizeT;
			offset += consumed;
		}
		value = keyh::move(result);
		return offset;
	}
#pragma endregion

#pragma region HashMap Policy
	template<typename KeyType, typename ValueType, typename Hasher>
	bool ReflectPropertyPolicy<HashMap<KeyType, ValueType, Hasher>>::isDefault(const HashMap<KeyType, ValueType, Hasher>& value)
	{
		return value.size() == 0;
	}

	template<typename KeyType, typename ValueType, typename Hasher>
	bool ReflectPropertyPolicy<HashMap<KeyType, ValueType, Hasher>>::isEqual(const HashMap<KeyType, ValueType, Hasher>& a, const HashMap<KeyType, ValueType, Hasher>& b)
	{
		if (a.size() != b.size())
			return false;

		for (const typename HashMap<KeyType, ValueType, Hasher>::Bucket& bucket : a)
		{
			typename HashMap<KeyType, ValueType, Hasher>::ConstFindResult findResult = b.find(bucket.key());
			if (findResult.isFound() == false)
				return false;

			if (ReflectPropertyPolicy<ValueType>::isEqual(bucket.value(), *findResult.value()) == false)
				return false;
		}
		return true;
	}
	
	template<typename KeyType, typename ValueType, typename Hasher>
	void ReflectPropertyPolicy<HashMap<KeyType, ValueType, Hasher>>::serializeToJson(IBuffer* buffer, const HashMap<KeyType, ValueType, Hasher>& value, size_t depth, bool pretty)
	{
		buffer->writeBytes(&ReflectionUtil::kArrayBegin, 1);
		if (pretty && value.empty() == false)
		{
			const char newline = '\n';
			buffer->writeBytes(&newline, 1);
		}
		bool isFirst = true;
		for (const typename HashMap<KeyType, ValueType, Hasher>::Bucket& bucket : value)
		{
			if (!isFirst)
			{
				buffer->writeBytes(&ReflectionUtil::kDelimiter, 1);
				if (pretty)
				{
					const char newline = '\n';
					buffer->writeBytes(&newline, 1);
				}
			}
			isFirst = false;

			if (pretty)
			{
				for (size_t indent = 0; indent < depth + 1; ++indent)
				{
					buffer->writeBytes("  ", 2);
				}
			}

			buffer->writeBytes(&ReflectionUtil::kObjectBegin, 1);
			if (pretty)
			{
				const char newline = '\n';
				buffer->writeBytes(&newline, 1);
				for (size_t indent = 0; indent < depth + 2; ++indent)
				{
					buffer->writeBytes("  ", 2);
				}
			}

			buffer->writeBytes(&ReflectionUtil::kQuote, 1);
			buffer->writeBytes("Key", 3);
			buffer->writeBytes(&ReflectionUtil::kQuote, 1);
			buffer->writeBytes(&ReflectionUtil::kValueBegin, 1);
			if (pretty)
				buffer->writeBytes(" ", 1);
			ReflectPropertyPolicy<KeyType>::serializeToJson(buffer, bucket.key(), depth + 2, pretty);

			buffer->writeBytes(&ReflectionUtil::kDelimiter, 1);
			if (pretty)
			{
				const char newline = '\n';
				buffer->writeBytes(&newline, 1);
				for (size_t indent = 0; indent < depth + 2; ++indent)
				{
					buffer->writeBytes("  ", 2);
				}
			}

			buffer->writeBytes(&ReflectionUtil::kQuote, 1);
			buffer->writeBytes("Value", 5);
			buffer->writeBytes(&ReflectionUtil::kQuote, 1);
			buffer->writeBytes(&ReflectionUtil::kValueBegin, 1);
			if (pretty)
				buffer->writeBytes(" ", 1);
			ReflectPropertyPolicy<ValueType>::serializeToJson(buffer, bucket.value(), depth + 2, pretty);

			if (pretty)
			{
				const char newline = '\n';
				buffer->writeBytes(&newline, 1);
				for (size_t indent = 0; indent < depth + 1; ++indent)
				{
					buffer->writeBytes("  ", 2);
				}
			}
			buffer->writeBytes(&ReflectionUtil::kObjectEnd, 1);
		}
		if (pretty && value.empty() == false)
		{
			const char newline = '\n';
			buffer->writeBytes(&newline, 1);
			for (size_t indent = 0; indent < depth; ++indent)
			{
				buffer->writeBytes("  ", 2);
			}
		}
		buffer->writeBytes(&ReflectionUtil::kArrayEnd, 1);
	}
	
	template<typename KeyType, typename ValueType, typename Hasher>
	void ReflectPropertyPolicy<HashMap<KeyType, ValueType, Hasher>>::deserializeFromJson(const JsonValue& json, HashMap<KeyType, ValueType, Hasher>& value)
	{
		value.clear();
		JsonArray jsonArray = json.getArrayValue();
		for (JsonValue jsonEntry = jsonArray.getFirstValue(); jsonEntry.isValid(); jsonEntry = jsonArray.getNextValue(jsonEntry))
		{
			JsonObject entryObj = jsonEntry.getObjectValue();
			if (!entryObj.isValid())
				continue;

			KeyType k;
			ValueType v;
			bool hasKey = false;
			bool hasValue = false;
			for (JsonKey jsonKey = entryObj.getFirstKey(); jsonKey.isValid(); jsonKey = entryObj.getNextKey(jsonKey))
			{
				StringViewA keyName = jsonKey.getKeyName();
				if (keyName == "Key")
				{
					ReflectPropertyPolicy<KeyType>::deserializeFromJson(jsonKey.getValue(), k);
					hasKey = true;
				}
				else if (keyName == "Value")
				{
					ReflectPropertyPolicy<ValueType>::deserializeFromJson(jsonKey.getValue(), v);
					hasValue = true;
				}
			}
			if (hasKey && hasValue)
				value.insert(keyh::move(k), keyh::move(v));
		}
	}
	
	template<typename KeyType, typename ValueType, typename Hasher>
	void ReflectPropertyPolicy<HashMap<KeyType, ValueType, Hasher>>::serializeToBinary(IBuffer* buffer, const HashMap<KeyType, ValueType, Hasher>& value)
	{
		const uint64 count = value.size();
		buffer->writeBytes(&count, sizeof(count));
		for (const typename HashMap<KeyType, ValueType, Hasher>::Bucket& bucket : value)
		{
			ReflectPropertyPolicy<KeyType>::serializeToBinary(buffer, bucket.key());
			ReflectPropertyPolicy<ValueType>::serializeToBinary(buffer, bucket.value());
		}
	}
	
	template<typename KeyType, typename ValueType, typename Hasher>
	size_t ReflectPropertyPolicy<HashMap<KeyType, ValueType, Hasher>>::deserializeFromBinary(const void* data, size_t size, HashMap<KeyType, ValueType, Hasher>& value)
	{
		uint64 count = 0;
		if (data == nullptr || size < sizeof(count))
			return kInvalidSizeT;
		memcpy(&count, data, sizeof(count));
		size_t offset = sizeof(count);
		HashMap<KeyType, ValueType, Hasher> result;
		for (uint64 i = 0; i < count; ++i)
		{
			KeyType key{};
			ValueType element{};
			const size_t keyConsumed = ReflectPropertyPolicy<KeyType>::deserializeFromBinary(static_cast<const byte*>(data) + offset, size - offset, key);
			if (keyConsumed == kInvalidSizeT || keyConsumed > size - offset)
				return kInvalidSizeT;
			offset += keyConsumed;
			const size_t valueConsumed = ReflectPropertyPolicy<ValueType>::deserializeFromBinary(static_cast<const byte*>(data) + offset, size - offset, element);
			if (valueConsumed == kInvalidSizeT || valueConsumed > size - offset)
				return kInvalidSizeT;
			offset += valueConsumed;
			if (result.find(key).isFound())
				return kInvalidSizeT;
			result.insert(keyh::move(key), keyh::move(element));
		}
		value = keyh::move(result);
		return offset;
	}
#pragma endregion
}
