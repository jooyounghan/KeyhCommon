#include "MathUtil.h"
namespace keyh
{
    template<typename T>
    constexpr T MathUtil::ceil(T value) noexcept
    {
        const int64 integer = static_cast<int64>(value);
        return static_cast<T>(value > static_cast<T>(integer) ? integer + 1 : integer);
    }

    template<typename T>
    constexpr T MathUtil::floor(T value) noexcept
    {
        const int64 integer = static_cast<int64>(value);
        return static_cast<T>(value < static_cast<T>(integer) ? integer - 1 : integer);
    }

    template<typename T>
    constexpr T MathUtil::round(T value) noexcept
    {
        const T offset = value < static_cast<T>(0) ? static_cast<T>(-0.5) : static_cast<T>(0.5);
        return static_cast<T>(static_cast<int64>(value + offset));
    }

    template<typename T, typename Pred>
    constexpr T MathUtil::max(T left, TypeIdentity_t<T> right, Pred pred) noexcept
    {
        return pred(left, right) ? right : left;
    }

    template<typename T>
    constexpr T MathUtil::max(T left, TypeIdentity_t<T> right) noexcept
    {
        return left < right ? right : left;
    }

    template<typename T, typename Pred>
    constexpr T MathUtil::min(T left, TypeIdentity_t<T> right, Pred pred) noexcept
    {
        return pred(left, right) ? left : right;
    }

    template<typename T>
    constexpr T MathUtil::min(T left, TypeIdentity_t<T> right) noexcept
    {
        return left < right ? left : right;
    }

    template<typename T>
    constexpr T MathUtil::clamp(T input, TypeIdentity_t<T> minLimit, TypeIdentity_t<T> maxLimit) noexcept
    {
        return MathUtil::max(MathUtil::min(input, maxLimit), minLimit);
    }

    template<typename T>
    constexpr T MathUtil::saturate(T input) noexcept
    {
        return MathUtil::clamp(input, static_cast<T>(0), static_cast<T>(1));
    }

    template<typename T>
    constexpr bool MathUtil::isEqual(T left, TypeIdentity_t<T> right, T epsilon) noexcept
    {
        const T difference = left - right;
        return difference >= -epsilon && difference <= epsilon;
    }

    template<typename T>
    constexpr bool MathUtil::isLess(T left, TypeIdentity_t<T> right, T epsilon) noexcept
    {
        return left < right - epsilon;
    }

    template<typename T>
    constexpr bool MathUtil::isLessEqual(T left, TypeIdentity_t<T> right, T epsilon) noexcept
    {
        return left <= right + epsilon;
    }

    template<typename T>
    constexpr bool MathUtil::isGreater(T left, TypeIdentity_t<T> right, T epsilon) noexcept
    {
        return left > right + epsilon;
    }

    template<typename T>
    constexpr bool MathUtil::isGreaterEqual(T left, TypeIdentity_t<T> right, T epsilon) noexcept
    {
        return left >= right - epsilon;
    }

    template<typename T>
    constexpr bool MathUtil::isPrime(T n)
    {
        if (n < 2) return false;
        for (T i = 2; i * i <= n; ++i)
        {
            if (n % i == 0) return false;
        }
        return true;
    }

    template<typename T>
    constexpr T MathUtil::nextPrime(T n)
    {
        T limit = (n == 0) ? 2 : n * 2;
        for (T candidate = n + 1; candidate <= limit; ++candidate)
        {
            if (isPrime(candidate))
            {
                return candidate;
            }
        }
        return n + 1;
    }

    template<typename T>
    constexpr T keyh::MathUtil::degreesToRadians(T degrees) noexcept
    {
		return degrees * static_cast<T>(KEYH_PI / 180.0);
    }

    template<typename T>
    constexpr T MathUtil::radiansToDegrees(T radians) noexcept
    {
		return radians * static_cast<T>(180.0 / KEYH_PI);
    }
}
