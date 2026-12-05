#pragma once
#include "CommonCore.h"
#include "ScalarVectorTypes.h"

namespace keyh
{
	struct RandomUtil
	{
		static uint8 generateUInt8();
		static uint8 generateUInt8(uint64 seed);
		static uint8 generateUInt8(uint8 minValue, uint8 maxValue);
		static uint8 generateUInt8(uint8 minValue, uint8 maxValue, uint64 seed);
		static uint16 generateUInt16();
		static uint16 generateUInt16(uint64 seed);
		static uint16 generateUInt16(uint16 minValue, uint16 maxValue);
		static uint16 generateUInt16(uint16 minValue, uint16 maxValue, uint64 seed);
		static uint32 generateUInt32();
		static uint32 generateUInt32(uint64 seed);
		static uint32 generateUInt32(uint32 minValue, uint32 maxValue);
		static uint32 generateUInt32(uint32 minValue, uint32 maxValue, uint64 seed);
		static uint64 generateUInt64();
		static uint64 generateUInt64(uint64 seed);
		static uint64 generateUInt64(uint64 minValue, uint64 maxValue);
		static uint64 generateUInt64(uint64 minValue, uint64 maxValue, uint64 seed);

		static int8 generateInt8();
		static int8 generateInt8(uint64 seed);
		static int8 generateInt8(int8 minValue, int8 maxValue);
		static int8 generateInt8(int8 minValue, int8 maxValue, uint64 seed);
		static int16 generateInt16();
		static int16 generateInt16(uint64 seed);
		static int16 generateInt16(int16 minValue, int16 maxValue);
		static int16 generateInt16(int16 minValue, int16 maxValue, uint64 seed);
		static int32 generateInt32();
		static int32 generateInt32(uint64 seed);
		static int32 generateInt32(int32 minValue, int32 maxValue);
		static int32 generateInt32(int32 minValue, int32 maxValue, uint64 seed);
		static int64 generateInt64();
		static int64 generateInt64(uint64 seed);
		static int64 generateInt64(int64 minValue, int64 maxValue);
		static int64 generateInt64(int64 minValue, int64 maxValue, uint64 seed);

		static float generateFloat();
		static float generateFloat(uint64 seed);
		static float generateFloat(float minValue, float maxValue);
		static float generateFloat(float minValue, float maxValue, uint64 seed);
		static double generateDouble();
		static double generateDouble(uint64 seed);
		static double generateDouble(double minValue, double maxValue);
		static double generateDouble(double minValue, double maxValue, uint64 seed);
		static half generateHalf();
		static half generateHalf(uint64 seed);
		static half generateHalf(half minValue, half maxValue);
		static half generateHalf(half minValue, half maxValue, uint64 seed);

	private:
		static uint64 createSeed();
		static uint64 nextValue(uint64& state) noexcept;
		static uint64 generateBounded(uint64 seed, uint64 minValue, uint64 maxValue) noexcept;
	};
}
