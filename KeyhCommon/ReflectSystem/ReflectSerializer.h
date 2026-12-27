#pragma once
#include "JsonElement.h"
#include "ReflectionUtil.h"
#include "IReflectProperty.h"
#include "IReflectObject.h"
#include "ReflectMetaObject.h"
#include "ScalarVectorTypes.h"
#include "Matrix.h"

namespace keyh
{
	class IBuffer;

	template<typename T>
	struct ReflectPropertySerializer;


	template<typename EnumType>
	struct ReflectEnumTraits
	{
		static constexpr bool kIsRegistered = false;
		static const char* toString(EnumType) { return nullptr; }
		static bool fromString(const StringViewA&, EnumType&) { return false; }
	};

	// Marker for enum code generation:
	// KEYH_REFLECT_ENUM
	// enum class MyEnum { ... };
#define KEYH_REFLECT_ENUM

	// Register Enum <-> string mapping for Reflect JSON serialization.
	// Must be used inside namespace keyh.
	// Example:
	// KEYH_REFLECT_ENUM_BEGIN(MyEnum)
	//     KEYH_REFLECT_ENUM_VALUE(MyEnum, ValueA)
	//     KEYH_REFLECT_ENUM_VALUE(MyEnum, ValueB)
	// KEYH_REFLECT_ENUM_END()
#define KEYH_REFLECT_ENUM_BEGIN(EnumType) \
	template<> struct ReflectEnumTraits<EnumType> \
	{ \
		static constexpr bool kIsRegistered = true; \
		struct Entry \
		{ \
			EnumType _value; \
			const char* _name; \
		}; \
		static constexpr Entry kEntries[] = {

#define KEYH_REFLECT_ENUM_VALUE(EnumType, EnumValue) \
			{ EnumType::EnumValue, #EnumValue },

#define KEYH_REFLECT_ENUM_END(EnumType) \
		}; \
		static const char* toString(EnumType value) \
		{ \
			for (const Entry& entry : kEntries) \
			{ \
				if (entry._value == value) \
					return entry._name; \
			} \
			return nullptr; \
		} \
		static bool fromString(const StringViewA& name, EnumType& outValue) \
		{ \
			for (const Entry& entry : kEntries) \
			{ \
				if (name == entry._name) \
				{ \
					outValue = entry._value; \
					return true; \
				} \
			} \
			return false; \
		} \
	};

	// -----------------------------------------------------------------------
	// ReflectSerializer
	// File-level entry points. Also exposes the shared object-level helpers
	// used by ReflectPropertySerializer.
	// -----------------------------------------------------------------------
	struct ReflectSerializer
	{
		template<typename T>
		friend struct ReflectPropertySerializer;

		// File-level API
		static bool serializeToJson(const char* filePath, const IReflectObject* reflectObject, bool pretty = true);
		static bool deserializeFromJson(const char* filePath, IReflectObject* reflectObject);
		static bool serializeToBinary(const char* filePath, const IReflectObject* reflectObject);
		static bool deserializeFromBinary(const char* filePath, IReflectObject* reflectObject);

		// All properties, including defaults, are stored in metadata order.
		// Failed object reads may leave earlier properties updated.
	private:
		static void serializeObjectToBinary(IBuffer* buffer, const IReflectObject* reflectObject);
		static size_t deserializeObjectFromBinary(const void* data, size_t size, IReflectObject* reflectObject);

	private:
		// Shared helpers (used internally and by ReflectPropertySerializer)
		static void serializeObjectToBuffer(IBuffer* buffer, const IReflectObject* reflectObject, size_t depth = 0, bool pretty = false);
		static void deserializeObjectFromJson(const JsonObject& jsonObject, IReflectObject* reflectObject);
	};
}
