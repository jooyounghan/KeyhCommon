namespace keyh
{
	template<typename ObjectType, typename ValueType>
	ReflectProperty<ObjectType, ValueType>::ReflectProperty(
		const FlyweightStringA& propertyName
		, const FlyweightStringA& groupName
		, ReflectDefaultChecker<ValueType> defaultChecker
		, ReflectRefGetter<ObjectType, ValueType> refGetter
		, ReflectConstGetter<ObjectType, ValueType> constGetter
	)
		: IReflectProperty(propertyName, groupName), _defaultChecker(defaultChecker), _refGetter(refGetter), _constGetter(constGetter)
	{
		TypeTrait::requireDerivedFrom<ObjectType, IReflectObject>();
	}

	template<typename ObjectType, typename ValueType>
	Ptr<IReflectProperty> ReflectProperty<ObjectType, ValueType>::clone() const
	{
		return makePtr<IReflectProperty, ReflectProperty<ObjectType, ValueType>>(_propertyName, _groupName, _defaultChecker, _refGetter, _constGetter);
	}

	template<typename ObjectType, typename ValueType>
	ValueType& ReflectProperty<ObjectType, ValueType>::getValueRef(IReflectObject* object) const
	{
		return _refGetter(*static_cast<ObjectType*>(object));
	}

	template<typename ObjectType, typename ValueType>
	const ValueType& ReflectProperty<ObjectType, ValueType>::getValueConstRef(const IReflectObject* object) const
	{
		return _constGetter(*static_cast<const ObjectType*>(object));
	}

	template<typename ObjectType, typename ValueType>
	bool ReflectProperty<ObjectType, ValueType>::isDefault(const IReflectObject* object) const
	{
		return _defaultChecker(getValueConstRef(object));
	}

	template<typename ObjectType, typename ValueType>
	bool ReflectProperty<ObjectType, ValueType>::isEqual(const IReflectObject* objectA, const IReflectObject* objectB) const
	{
		return ReflectPropertySerializer<ValueType>::isEqual(getValueConstRef(objectA), getValueConstRef(objectB));
	}

	template<typename ObjectType, typename ValueType>
	void ReflectProperty<ObjectType, ValueType>::serializeToJson(IBuffer* buffer, const IReflectObject* object, size_t depth, bool pretty) const
	{
		ReflectPropertySerializer<ValueType>::serializeToJson(buffer, getValueConstRef(object), depth, pretty);
	}

	template<typename ObjectType, typename ValueType>
	void ReflectProperty<ObjectType, ValueType>::deserializeFromJson(const JsonValue& jsonValue, IReflectObject* object) const
	{
		ReflectPropertySerializer<ValueType>::deserializeFromJson(jsonValue, getValueRef(object));
	}

	template<typename ObjectType, typename ValueType>
	void ReflectProperty<ObjectType, ValueType>::serializeToBinary(IBuffer* buffer, const IReflectObject* object) const
	{
		ReflectPropertySerializer<ValueType>::serializeToBinary(buffer, getValueConstRef(object));
	}

	template<typename ObjectType, typename ValueType>
	size_t ReflectProperty<ObjectType, ValueType>::deserializeFromBinary(const void* data, size_t size, IReflectObject* object) const
	{
		return ReflectPropertySerializer<ValueType>::deserializeFromBinary(data, size, getValueRef(object));
	}

}
