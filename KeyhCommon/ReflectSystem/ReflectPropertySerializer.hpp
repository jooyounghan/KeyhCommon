#include "ReflectPropertySerializer.h"
namespace keyh
{
#pragma region Base
	template<typename T>
	bool ReflectPropertySerializer<T>::isDefault(const T& value)
	{
		return isEqual(T{}, value);
	}

	template<typename T>
	bool ReflectPropertySerializer<T>::isEqual(const T& a, const T& b)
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
	void ReflectPropertySerializer<T>::serializeToJson(IBuffer* buffer, const T& value, size_t depth, bool pretty)
	{
		if constexpr (IsReflectObject_v<T>)
		{
	        const IReflectObject* reflectObject = static_cast<const IReflectObject*>(&value);
	        ReflectSerializer::serializeObjectToBuffer(buffer, reflectObject, depth, pretty);
		}
		else
		{
	        if constexpr (IsEnum_v<T>)
	        {
	            if constexpr (ReflectEnumTraits<T>::kIsRegistered)
	            {
	                const char* enumName = ReflectEnumTraits<T>::toString(value);
	                if (enumName != nullptr)
	                {
	                    buffer->writeBytes(&ReflectionUtil::kQuote, 1);
	                    buffer->writeBytes(enumName, StrUtil::strlen(enumName));
	                    buffer->writeBytes(&ReflectionUtil::kQuote, 1);
	                    return;
	                }

	                KEYH_ASSERT_DEV_ARGS(false, "Enum value is not registered in ReflectEnumTraits. Fallback to integer output.");
	            }
	            else
	            {
	                KEYH_ASSERT_DEV_ARGS(false, "Enum type is not registered in ReflectEnumTraits. Fallback to integer output.");
	            }
	            const bool isNegative = static_cast<int64>(value) < 0;
	            const uint64 absValue = isNegative
	                ? static_cast<uint64>(-static_cast<int64>(value))
	                : static_cast<uint64>(value);
	            StrUtil::intToStr(isNegative, absValue, buffer);
	            return;
	        }
	        else
	        {
	            STATIC_ASSERT_FUNCTION_NOT_SUPPORTED();
	        }
		}
	}

	template<typename T>
	void ReflectPropertySerializer<T>::deserializeFromJson(const JsonValue& json, T& value)
	{
		if constexpr (IsReflectObject_v<T>)
		{
	        JsonObject jsonObject = json.getObjectValue();
	        if (jsonObject.isValid() == false)
	        {
	            const StringViewA rawJson = json.getRawJsonValue();
	            KEYH_ASSERT_ARGS(false, "JSON value is not an object (type %u, raw string value '%.*s').",
	                static_cast<unsigned int>(json.getValueType()), static_cast<int>(rawJson.length()),
	                rawJson.data() != nullptr ? rawJson.data() : "");
	            return;
	        }
	        ReflectSerializer::deserializeObjectFromJson(jsonObject, &value);
		}
		else
		{
	        if constexpr (IsEnum_v<T>)
	        {
	            if (json.getValueType() == JsonUtil::TapeType::String)
	            {
	                if constexpr (ReflectEnumTraits<T>::kIsRegistered)
	                {
	                    if (ReflectEnumTraits<T>::fromString(json.getStringValue(), value))
	                        return;
	                }

	                const StringViewA enumString = json.getStringValue();
	                KEYH_ASSERT_ARGS(false, "Invalid enum string while deserializing JSON: '%.*s'.",
	                    static_cast<int>(enumString.length()), enumString.data() != nullptr ? enumString.data() : "");
	                return;
	            }

	            value = static_cast<T>(json.getIntValue());
	            return;
	        }
	        else
	        {
	            STATIC_ASSERT_FUNCTION_NOT_SUPPORTED();
	        }
		}
	}

	template<typename T>
	void ReflectPropertySerializer<T>::serializeToBinary(IBuffer* buffer, const T& value)
	{
		if constexpr (IsReflectObject_v<T>)
		{
	        ReflectSerializer::serializeObjectToBinary(buffer, &value);
		}
		else
		{
	        if constexpr (IsEnum_v<T>)
	        {
	            using RawType = __underlying_type(T);
	            const RawType rawValue = static_cast<RawType>(value);
	            buffer->writeBytes(&rawValue, sizeof(rawValue));
	            return;
	        }
	        else
	        {
	            STATIC_ASSERT_FUNCTION_NOT_SUPPORTED();
	        }
		}
	}

	template<typename T>
	size_t ReflectPropertySerializer<T>::deserializeFromBinary(const void* data, size_t size, T& value)
	{
		if constexpr (IsReflectObject_v<T>)
		{
	        return ReflectSerializer::deserializeObjectFromBinary(data, size, &value);
		}
		else
		{
	        if constexpr (IsEnum_v<T>)
	        {
	            using RawType = __underlying_type(T);
	            if (data == nullptr || size < sizeof(RawType))
	            {
	                return kInvalidSizeT;
	            }
	            RawType rawValue = 0;
	            memcpy(&rawValue, data, sizeof(RawType));
	            value = static_cast<T>(rawValue);
	            return sizeof(RawType);
	        }
	        else
	        {
	            STATIC_ASSERT_FUNCTION_NOT_SUPPORTED();
	        }
		}
	}
#define DECLARE_REFLECT_PROPERTY_SERIALIZER(Type)                                                                   \
    template<> void ReflectPropertySerializer<Type>::serializeToJson(IBuffer* buffer, const Type& value, size_t depth, bool pretty);                   \
    template<> void ReflectPropertySerializer<Type>::deserializeFromJson(const JsonValue& json, Type& value);             \
    template<> void ReflectPropertySerializer<Type>::serializeToBinary(IBuffer* buffer, const Type& value);                 \
    template<> size_t ReflectPropertySerializer<Type>::deserializeFromBinary(const void* data, size_t size, Type& value);

    DECLARE_REFLECT_PROPERTY_SERIALIZER(int8)
    DECLARE_REFLECT_PROPERTY_SERIALIZER(int16)
    DECLARE_REFLECT_PROPERTY_SERIALIZER(int32)
    DECLARE_REFLECT_PROPERTY_SERIALIZER(int64)
    DECLARE_REFLECT_PROPERTY_SERIALIZER(uint8)
    DECLARE_REFLECT_PROPERTY_SERIALIZER(uint16)
    DECLARE_REFLECT_PROPERTY_SERIALIZER(uint32)
    DECLARE_REFLECT_PROPERTY_SERIALIZER(uint64)
    DECLARE_REFLECT_PROPERTY_SERIALIZER(float)
    DECLARE_REFLECT_PROPERTY_SERIALIZER(double)
    DECLARE_REFLECT_PROPERTY_SERIALIZER(half)
    DECLARE_REFLECT_PROPERTY_SERIALIZER(sRGB)
    DECLARE_REFLECT_PROPERTY_SERIALIZER(half2)
    DECLARE_REFLECT_PROPERTY_SERIALIZER(half4)
    DECLARE_REFLECT_PROPERTY_SERIALIZER(float2)
    DECLARE_REFLECT_PROPERTY_SERIALIZER(float3)
    DECLARE_REFLECT_PROPERTY_SERIALIZER(float4)
    DECLARE_REFLECT_PROPERTY_SERIALIZER(Matrix)
    DECLARE_REFLECT_PROPERTY_SERIALIZER(int2)
    DECLARE_REFLECT_PROPERTY_SERIALIZER(int3)
    DECLARE_REFLECT_PROPERTY_SERIALIZER(int4)
    DECLARE_REFLECT_PROPERTY_SERIALIZER(uint2)
    DECLARE_REFLECT_PROPERTY_SERIALIZER(uint3)
    DECLARE_REFLECT_PROPERTY_SERIALIZER(uint4)
    DECLARE_REFLECT_PROPERTY_SERIALIZER(bool)
    DECLARE_REFLECT_PROPERTY_SERIALIZER(StaticStringA)
    DECLARE_REFLECT_PROPERTY_SERIALIZER(StaticStringW)
    DECLARE_REFLECT_PROPERTY_SERIALIZER(FlyweightStringA)
    DECLARE_REFLECT_PROPERTY_SERIALIZER(FlyweightStringW)
    DECLARE_REFLECT_PROPERTY_SERIALIZER(DynamicDataBuffer<byte>)
#undef DECLARE_REFLECT_PROPERTY_SERIALIZER

#pragma endregion

#pragma region Ptr Policy
	template<typename ElementType>
	bool ReflectPropertySerializer<Ptr<ElementType>>::isDefault(const Ptr<ElementType>& value)
	{
		return value.get() == nullptr;
	}

	template<typename ElementType>
	bool ReflectPropertySerializer<Ptr<ElementType>>::isEqual(const Ptr<ElementType>& a, const Ptr<ElementType>& b)
	{
		return isElementEqual(a.get(), b.get());
	}

	template<typename ElementType>
	bool ReflectPropertySerializer<Ptr<ElementType>>::isElementEqual(const ElementType* left, const ElementType* right)
	{
		if (left == nullptr || right == nullptr)
			return left == right;
		return ReflectPropertySerializer<ElementType>::isEqual(*left, *right);
	}

	template<typename ElementType>
	void ReflectPropertySerializer<Ptr<ElementType>>::serializeToJson(IBuffer* buffer, const Ptr<ElementType>& value, size_t depth, bool pretty)
	{
		serializeElementToJson(buffer, value.get(), depth, pretty);
	}

	template<typename ElementType>
	void ReflectPropertySerializer<Ptr<ElementType>>::serializeElementToJson(IBuffer* buffer, const ElementType* element, size_t depth, bool pretty)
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
				ReflectPropertySerializer<ElementType>::serializeToJson(buffer, *element, depth + 1, pretty);
				buffer->writeBytes("}", 1);
				return;
			}
		}
		ReflectPropertySerializer<ElementType>::serializeToJson(buffer, *element, depth, pretty);
	}

	template<typename ElementType>
	void ReflectPropertySerializer<Ptr<ElementType>>::deserializeFromJson(const JsonValue& json, Ptr<ElementType>& value)
	{
		Ptr<ElementType> result;
		JsonValue payload = json;
		if (!readElementJsonHeader(json, result, payload))
			return;
		if (result.get() != nullptr)
			ReflectPropertySerializer<ElementType>::deserializeFromJson(payload, *result.get());
		value = keyh::move(result);
	}

	template<typename ElementType>
	bool ReflectPropertySerializer<Ptr<ElementType>>::readElementJsonHeader(const JsonValue& json, Ptr<ElementType>& element, JsonValue& payload)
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
	void ReflectPropertySerializer<Ptr<ElementType>>::serializeToBinary(IBuffer* buffer, const Ptr<ElementType>& value)
	{
		serializeElementToBinary(buffer, value.get());
	}

	template<typename ElementType>
	void ReflectPropertySerializer<Ptr<ElementType>>::serializeElementToBinary(IBuffer* buffer, const ElementType* element)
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
					ReflectPropertySerializer<ElementType>::serializeToBinary(buffer, *element);
					return;
				}
			}
		}
		const ReflectObjectMarker marker = element != nullptr ? ReflectObjectMarker::Object : ReflectObjectMarker::Null;
		buffer->writeBytes(&marker, sizeof(marker));
		if (element != nullptr)
			ReflectPropertySerializer<ElementType>::serializeToBinary(buffer, *element);
	}

	template<typename ElementType>
	size_t ReflectPropertySerializer<Ptr<ElementType>>::deserializeFromBinary(const void* data, size_t size, Ptr<ElementType>& value)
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
	size_t ReflectPropertySerializer<Ptr<ElementType>>::readElementBinaryHeader(const void* data, size_t size, Ptr<ElementType>& element)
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
	size_t ReflectPropertySerializer<Ptr<ElementType>>::deserializeElementFromBinary(const void* data, size_t size, size_t offset, ElementType* element)
	{
		if (element == nullptr)
			return offset;
		const size_t consumed = ReflectPropertySerializer<ElementType>::deserializeFromBinary(
			static_cast<const byte*>(data) + offset, size - offset, *element);
		if (consumed == kInvalidSizeT || consumed > size - offset)
			return kInvalidSizeT;
		return offset + consumed;
	}
#pragma endregion

#pragma region Vector Policy
	template<typename ElementType>
	bool ReflectPropertySerializer<Vector<ElementType>>::isDefault(const Vector<ElementType>& value)
	{
		return value.empty();
	}

	template<typename ElementType>
	bool ReflectPropertySerializer<Vector<ElementType>>::isEqual(const Vector<ElementType>& a, const Vector<ElementType>& b)
	{
		if (a.size() != b.size())
			return false;

		for (size_t i = 0; i < a.size(); ++i)
		{
			if (ReflectPropertySerializer<ElementType>::isEqual(a[i], b[i]) == false)
				return false;
		}
		return true;
	}

	template<typename ElementType>
	void ReflectPropertySerializer<Vector<ElementType>>::serializeToJson(IBuffer* buffer, const Vector<ElementType>& value, size_t depth, bool pretty)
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

			ReflectPropertySerializer<ElementType>::serializeToJson(buffer, value[i], depth + 1, pretty);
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
	void ReflectPropertySerializer<Vector<ElementType>>::deserializeFromJson(const JsonValue& json, Vector<ElementType>&value)
	{
		JsonArray jsonArray = json.getArrayValue();
		for (JsonValue jsonValue = jsonArray.getFirstValue(); jsonValue.isValid(); jsonValue = jsonArray.getNextValue(jsonValue))
		{
			ElementType& element = value.push_back(ElementType());
			ReflectPropertySerializer<ElementType>::deserializeFromJson(jsonValue, element);
		}
	}
	
	template<typename ElementType>
	void ReflectPropertySerializer<Vector<ElementType>>::serializeToBinary(IBuffer * buffer, const Vector<ElementType>&value)
	{
		const uint64 count = value.size();
		buffer->writeBytes(&count, sizeof(count));
		for (const ElementType& element : value)
		{
			ReflectPropertySerializer<ElementType>::serializeToBinary(buffer, element);
		}
	}
	template<typename ElementType>
	
	size_t ReflectPropertySerializer<Vector<ElementType>>::deserializeFromBinary(const void* data, size_t size, Vector<ElementType>&value)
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
			const size_t consumed = ReflectPropertySerializer<ElementType>::deserializeFromBinary(static_cast<const byte*>(data) + offset, size - offset, element);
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
	bool ReflectPropertySerializer<OwnerVector<ElementType>>::isDefault(const OwnerVector<ElementType>& value)
	{
		return value.size() == 0;
	}

	template<typename ElementType>
	bool ReflectPropertySerializer<OwnerVector<ElementType>>::isEqual(const OwnerVector<ElementType>& a, const OwnerVector<ElementType>& b)
	{
		if (a.size() != b.size())
			return false;

		for (size_t i = 0; i < a.size(); ++i)
		{
			if (!ReflectPropertySerializer<Ptr<ElementType>>::isElementEqual(a[i], b[i]))
				return false;
		}
		return true;
	}

	template<typename ElementType>
	void ReflectPropertySerializer<OwnerVector<ElementType>>::serializeToJson(IBuffer* buffer, const OwnerVector<ElementType>& value, size_t depth, bool pretty)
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

			ReflectPropertySerializer<Ptr<ElementType>>::serializeElementToJson(buffer, value[i], depth + 1, pretty);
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
	void ReflectPropertySerializer<OwnerVector<ElementType>>::deserializeFromJson(const JsonValue& json, OwnerVector<ElementType>& value)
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
			if (!ReflectPropertySerializer<Ptr<ElementType>>::readElementJsonHeader(jsonValue, owned, payload))
				return;
			ElementType* element = result.push_back(keyh::move(owned));
			if (element != nullptr)
				ReflectPropertySerializer<ElementType>::deserializeFromJson(payload, *element);
		}
		value = keyh::move(result);
	}

	template<typename ElementType>
	void ReflectPropertySerializer<OwnerVector<ElementType>>::serializeToBinary(IBuffer* buffer, const OwnerVector<ElementType>& value)
	{
		const uint64 count = value.size();
		buffer->writeBytes(&count, sizeof(count));
		for (const ElementType* element : value)
		{
			ReflectPropertySerializer<Ptr<ElementType>>::serializeElementToBinary(buffer, element);
		}
	}

	template<typename ElementType>
	size_t ReflectPropertySerializer<OwnerVector<ElementType>>::deserializeFromBinary(const void* data, size_t size, OwnerVector<ElementType>& value)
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
			const size_t headerSize = ReflectPropertySerializer<Ptr<ElementType>>::readElementBinaryHeader(elementData, elementSize, owned);
			if (headerSize == kInvalidSizeT)
				return kInvalidSizeT;
			ElementType* element = result.push_back(keyh::move(owned));
			const size_t consumed = ReflectPropertySerializer<Ptr<ElementType>>::deserializeElementFromBinary(elementData, elementSize, headerSize, element);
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
	bool ReflectPropertySerializer<HashMap<KeyType, ValueType, Hasher>>::isDefault(const HashMap<KeyType, ValueType, Hasher>& value)
	{
		return value.size() == 0;
	}

	template<typename KeyType, typename ValueType, typename Hasher>
	bool ReflectPropertySerializer<HashMap<KeyType, ValueType, Hasher>>::isEqual(const HashMap<KeyType, ValueType, Hasher>& a, const HashMap<KeyType, ValueType, Hasher>& b)
	{
		if (a.size() != b.size())
			return false;

		for (const typename HashMap<KeyType, ValueType, Hasher>::Bucket& bucket : a)
		{
			typename HashMap<KeyType, ValueType, Hasher>::ConstFindResult findResult = b.find(bucket.key());
			if (findResult.isFound() == false)
				return false;

			if (ReflectPropertySerializer<ValueType>::isEqual(bucket.value(), *findResult.value()) == false)
				return false;
		}
		return true;
	}
	

	template<typename K, typename V, typename H>
	void StringMapJsonSerializer<K, V, H>::serialize(IBuffer* buffer, const Map& value, size_t depth, bool pretty)
	{
		buffer->writeBytes("[{", 2);
		bool first = true;
		for (const typename Map::Bucket& bucket : value)
		{
			if (!first) buffer->writeBytes(",", 1);
			first = false;
			if (pretty)
			{
				buffer->writeBytes("\n", 1);
				for (size_t i = 0; i < depth + 2; ++i) buffer->writeBytes("  ", 2);
			}
			ReflectPropertySerializer<K>::serializeToJson(buffer, bucket.key(), depth + 2, pretty);
			buffer->writeBytes(": ", 2);
			ReflectPropertySerializer<V>::serializeToJson(buffer, bucket.value(), depth + 2, pretty);
		}
		buffer->writeBytes("}]", 2);
	}

	template<typename K, typename V, typename H>
	bool StringMapJsonSerializer<K, V, H>::deserialize(const JsonValue& json, Map& value)
	{
		if (json.getValueType() != JsonUtil::TapeType::ArrayStart)
			return false;
		const JsonArray array = json.getArrayValue();
		const JsonValue entry = array.getFirstValue();
		if (!entry.isValid() || entry.getValueType() != JsonUtil::TapeType::ObjectStart
			|| array.getNextValue(entry).isValid())
			return false;
		const JsonObject object = entry.getObjectValue();
		value.clear();
		for (JsonKey key = object.getFirstKey(); key.isValid(); key = object.getNextKey(key))
		{
			if (key.getValue().getValueType() != JsonUtil::TapeType::String) continue;
			const StringViewA name = key.getKeyName();
			const K mapKey(StaticStringA(name.c_str(), name.length()));
			V mapValue;
			ReflectPropertySerializer<V>::deserializeFromJson(key.getValue(), mapValue);
			value.insert(mapKey, keyh::move(mapValue));
		}
		return true;
	}

template<typename KeyType, typename ValueType, typename Hasher>
	void ReflectPropertySerializer<HashMap<KeyType, ValueType, Hasher>>::serializeToJson(IBuffer* buffer, const HashMap<KeyType, ValueType, Hasher>& value, size_t depth, bool pretty)
	{
        if constexpr (kIsJsonStringMapType<KeyType> && kIsJsonStringMapType<ValueType>)
        {
            StringMapJsonSerializer<KeyType, ValueType, Hasher>::serialize(buffer, value, depth, pretty);
            return;
        }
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
			ReflectPropertySerializer<KeyType>::serializeToJson(buffer, bucket.key(), depth + 2, pretty);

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
			ReflectPropertySerializer<ValueType>::serializeToJson(buffer, bucket.value(), depth + 2, pretty);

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
	void ReflectPropertySerializer<HashMap<KeyType, ValueType, Hasher>>::deserializeFromJson(const JsonValue& json, HashMap<KeyType, ValueType, Hasher>& value)
	{
        if constexpr (kIsJsonStringMapType<KeyType> && kIsJsonStringMapType<ValueType>)
        {
            StringMapJsonSerializer<KeyType, ValueType, Hasher>::deserialize(json, value);
            return;
        }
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
					ReflectPropertySerializer<KeyType>::deserializeFromJson(jsonKey.getValue(), k);
					hasKey = true;
				}
				else if (keyName == "Value")
				{
					ReflectPropertySerializer<ValueType>::deserializeFromJson(jsonKey.getValue(), v);
					hasValue = true;
				}
			}
			if (hasKey && hasValue)
				value.insert(keyh::move(k), keyh::move(v));
		}
	}
	
	template<typename KeyType, typename ValueType, typename Hasher>
	void ReflectPropertySerializer<HashMap<KeyType, ValueType, Hasher>>::serializeToBinary(IBuffer* buffer, const HashMap<KeyType, ValueType, Hasher>& value)
	{
		const uint64 count = value.size();
		buffer->writeBytes(&count, sizeof(count));
		for (const typename HashMap<KeyType, ValueType, Hasher>::Bucket& bucket : value)
		{
			ReflectPropertySerializer<KeyType>::serializeToBinary(buffer, bucket.key());
			ReflectPropertySerializer<ValueType>::serializeToBinary(buffer, bucket.value());
		}
	}
	
	template<typename KeyType, typename ValueType, typename Hasher>
	size_t ReflectPropertySerializer<HashMap<KeyType, ValueType, Hasher>>::deserializeFromBinary(const void* data, size_t size, HashMap<KeyType, ValueType, Hasher>& value)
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
			const size_t keyConsumed = ReflectPropertySerializer<KeyType>::deserializeFromBinary(static_cast<const byte*>(data) + offset, size - offset, key);
			if (keyConsumed == kInvalidSizeT || keyConsumed > size - offset)
				return kInvalidSizeT;
			offset += keyConsumed;
			const size_t valueConsumed = ReflectPropertySerializer<ValueType>::deserializeFromBinary(static_cast<const byte*>(data) + offset, size - offset, element);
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
