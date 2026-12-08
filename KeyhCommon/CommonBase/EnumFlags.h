#pragma once
#include "TypeTraitCommon.h"

namespace keyh
{
	template<typename E>
	constexpr E operator|(E lhs, E rhs) noexcept
	{
		static_assert(IsEnum_v<E>, "Enum flag operators require an enum type");
		using UnderlyingType = __underlying_type(E);
		return static_cast<E>(static_cast<UnderlyingType>(lhs) | static_cast<UnderlyingType>(rhs));
	}

	template<typename E>
	constexpr E operator&(E lhs, E rhs) noexcept
	{
		static_assert(IsEnum_v<E>, "Enum flag operators require an enum type");
		using UnderlyingType = __underlying_type(E);
		return static_cast<E>(static_cast<UnderlyingType>(lhs) & static_cast<UnderlyingType>(rhs));
	}

	template<typename E>
	constexpr E operator~(E value) noexcept
	{
		static_assert(IsEnum_v<E>, "Enum flag operators require an enum type");
		using UnderlyingType = __underlying_type(E);
		return static_cast<E>(static_cast<UnderlyingType>(~static_cast<UnderlyingType>(value)));
	}

	template<typename E>
	constexpr E& operator|=(E& lhs, E rhs) noexcept
	{
		lhs = lhs | rhs;
		return lhs;
	}

	template<typename E>
	constexpr E& operator&=(E& lhs, E rhs) noexcept
	{
		lhs = lhs & rhs;
		return lhs;
	}

	template<typename E>
	constexpr bool hasFlag(E value, E flag) noexcept
	{
		return (value & flag) == flag;
	}

	template<typename E>
	constexpr void setFlag(E& origin, E flag, bool value) noexcept
	{
		if (value)
		{
			origin |= flag;
		}
		else
		{
			origin &= ~flag;
		}
	}
}
