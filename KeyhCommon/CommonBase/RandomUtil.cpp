#include "CommonBasePch.h"
#include <Windows.h>

namespace keyh
{
	namespace
	{
		volatile LONG64 g_randomSeedCounter = 0;

		uint64 mapSignedValue(int64 value) noexcept
		{
			return static_cast<uint64>(value) ^ (static_cast<uint64>(1) << 63);
		}

		int64 unmapSignedValue(uint64 value) noexcept
		{
			const uint64 rawValue = value ^ (static_cast<uint64>(1) << 63);
			if (rawValue <= 0x7fffffffffffffffULL)
				return static_cast<int64>(rawValue);
			return -1 - static_cast<int64>(~rawValue);
		}
	}

	uint64 RandomUtil::createSeed()
	{
		static thread_local uint64 threadState = 0;
		static thread_local bool isInitialized = false;
		if (!isInitialized)
		{
			FILETIME systemTime = {};
			GetSystemTimeAsFileTime(&systemTime);
			const uint64 timeValue = (static_cast<uint64>(systemTime.dwHighDateTime) << 32) | systemTime.dwLowDateTime;
			const uint64 counterValue = static_cast<uint64>(InterlockedIncrement64(&g_randomSeedCounter));
			threadState = timeValue ^ (counterValue * 0x9e3779b97f4a7c15ULL);
			isInitialized = true;
		}
		const uint64 seed = threadState;
		threadState += 0x9e3779b97f4a7c15ULL;
		return seed;
	}

	uint64 RandomUtil::nextValue(uint64& state) noexcept
	{
		state += 0x9e3779b97f4a7c15ULL;
		uint64 value = state;
		value = (value ^ (value >> 30)) * 0xbf58476d1ce4e5b9ULL;
		value = (value ^ (value >> 27)) * 0x94d049bb133111ebULL;
		return value ^ (value >> 31);
	}

	uint64 RandomUtil::generateBounded(uint64 seed, uint64 minValue, uint64 maxValue) noexcept
	{
		uint64 state = seed;
		const uint64 value = nextValue(state);
		const uint64 range = maxValue - minValue + 1;
		return range == 0 ? value : minValue + (value % range);
	}

#define KEYH_DEFINE_UNSIGNED_RANDOM(Type, Name) \
	Type RandomUtil::Name() { return Name(static_cast<Type>(0), static_cast<Type>(-1)); } \
	Type RandomUtil::Name(uint64 seed) { return Name(static_cast<Type>(0), static_cast<Type>(-1), seed); } \
	Type RandomUtil::Name(Type minValue, Type maxValue) { return Name(minValue, maxValue, createSeed()); } \
	Type RandomUtil::Name(Type minValue, Type maxValue, uint64 seed) \
	{ KEYH_ASSERT(minValue <= maxValue, "RandomUtil range minimum must not exceed maximum."); return static_cast<Type>(generateBounded(seed, minValue, maxValue)); }

	KEYH_DEFINE_UNSIGNED_RANDOM(uint8, generateUInt8)
	KEYH_DEFINE_UNSIGNED_RANDOM(uint16, generateUInt16)
	KEYH_DEFINE_UNSIGNED_RANDOM(uint32, generateUInt32)
	KEYH_DEFINE_UNSIGNED_RANDOM(uint64, generateUInt64)
#undef KEYH_DEFINE_UNSIGNED_RANDOM

#define KEYH_DEFINE_SIGNED_RANDOM(Type, Name, Min, Max) \
	Type RandomUtil::Name() { return Name(static_cast<Type>(Min), static_cast<Type>(Max)); } \
	Type RandomUtil::Name(uint64 seed) { return Name(static_cast<Type>(Min), static_cast<Type>(Max), seed); } \
	Type RandomUtil::Name(Type minValue, Type maxValue) { return Name(minValue, maxValue, createSeed()); } \
	Type RandomUtil::Name(Type minValue, Type maxValue, uint64 seed) \
	{ KEYH_ASSERT(minValue <= maxValue, "RandomUtil range minimum must not exceed maximum."); const uint64 mappedMin = mapSignedValue(minValue); const uint64 mappedMax = mapSignedValue(maxValue); return static_cast<Type>(unmapSignedValue(generateBounded(seed, mappedMin, mappedMax))); }

	KEYH_DEFINE_SIGNED_RANDOM(int8, generateInt8, -128, 127)
	KEYH_DEFINE_SIGNED_RANDOM(int16, generateInt16, -32768, 32767)
	KEYH_DEFINE_SIGNED_RANDOM(int32, generateInt32, -2147483647 - 1, 2147483647)
	KEYH_DEFINE_SIGNED_RANDOM(int64, generateInt64, (-9223372036854775807LL - 1), 9223372036854775807LL)
#undef KEYH_DEFINE_SIGNED_RANDOM

	float RandomUtil::generateFloat() { return generateFloat(0.0f, 1.0f); }
	float RandomUtil::generateFloat(uint64 seed) { return generateFloat(0.0f, 1.0f, seed); }
	float RandomUtil::generateFloat(float minValue, float maxValue) { return generateFloat(minValue, maxValue, createSeed()); }
	float RandomUtil::generateFloat(float minValue, float maxValue, uint64 seed)
	{
		KEYH_ASSERT(minValue <= maxValue, "RandomUtil range minimum must not exceed maximum.");
		uint64 state = seed;
		const uint32 bits = static_cast<uint32>(nextValue(state) >> 40);
		const float unitValue = static_cast<float>(bits) / 16777216.0f;
		return minValue + (maxValue - minValue) * unitValue;
	}

	double RandomUtil::generateDouble() { return generateDouble(0.0, 1.0); }
	double RandomUtil::generateDouble(uint64 seed) { return generateDouble(0.0, 1.0, seed); }
	double RandomUtil::generateDouble(double minValue, double maxValue) { return generateDouble(minValue, maxValue, createSeed()); }
	double RandomUtil::generateDouble(double minValue, double maxValue, uint64 seed)
	{
		KEYH_ASSERT(minValue <= maxValue, "RandomUtil range minimum must not exceed maximum.");
		uint64 state = seed;
		const uint64 bits = nextValue(state) >> 11;
		const double unitValue = static_cast<double>(bits) / 9007199254740992.0;
		return minValue + (maxValue - minValue) * unitValue;
	}

	half RandomUtil::generateHalf() { return generateHalf(half::fromFloat(0.0f), half::fromFloat(1.0f)); }
	half RandomUtil::generateHalf(uint64 seed) { return generateHalf(half::fromFloat(0.0f), half::fromFloat(1.0f), seed); }
	half RandomUtil::generateHalf(half minValue, half maxValue) { return generateHalf(minValue, maxValue, createSeed()); }
	half RandomUtil::generateHalf(half minValue, half maxValue, uint64 seed)
	{
		return half::fromFloat(generateFloat(half::toFloat(minValue), half::toFloat(maxValue), seed));
	}
}
