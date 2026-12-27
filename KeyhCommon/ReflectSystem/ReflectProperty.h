#pragma once
#include "IReflectProperty.h"
#include "ReflectPropertySerializer.h"

namespace keyh
{
	template<typename ObjectType, typename ValueType>
	class ReflectProperty : public IReflectProperty
	{
	public:
		ReflectProperty(
			const FlyweightStringA& propertyName
			, const FlyweightStringA& groupName
			, ReflectDefaultChecker<ValueType> defaultChecker
			, ReflectRefGetter<ObjectType, ValueType> refGetter
			, ReflectConstGetter<ObjectType, ValueType> constGetter
		);

	protected:
		ReflectDefaultChecker<ValueType>			_defaultChecker = nullptr;
		ReflectRefGetter<ObjectType, ValueType>		_refGetter = nullptr;
		ReflectConstGetter<ObjectType, ValueType>	_constGetter = nullptr;

	public:
		ValueType& getValueRef(IReflectObject* object) const;
		const ValueType& getValueConstRef(const IReflectObject* object) const;

	public:
		virtual Ptr<IReflectProperty> clone() const override;
		virtual bool isDefault(const IReflectObject* object) const override;
		virtual bool isEqual(const IReflectObject* objectA, const IReflectObject* objectB) const override;

	public:
		virtual void serializeToJson(IBuffer* buffer, const IReflectObject* object, size_t depth = 0, bool pretty = false) const override;
		virtual void deserializeFromJson(const JsonValue& jsonValue, IReflectObject* object) const override;
		virtual void serializeToBinary(IBuffer* buffer, const IReflectObject* object) const override;
		virtual size_t deserializeFromBinary(const void* data, size_t size, IReflectObject* object) const override;
	};
}
#include "ReflectProperty.hpp"
