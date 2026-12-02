#pragma once
#include "CommonCore.h"

#include <cstring>
#include <cstdlib>

#if defined(_MSC_VER)
#include <malloc.h>
#else
#include <cstdlib>
#endif

#define ALIGNAS_CACHELINE alignas(keyh::MemoryUtil::kCachelineAlignSize)

namespace keyh
{
	struct MemoryUtil
	{
		static constexpr size_t kCapacityGrowthFactor = 2;
		static_assert(kCapacityGrowthFactor > 1, "Capacity growth factor must be greater than 1 to ensure growth.");
		static_assert((kCapacityGrowthFactor& (kCapacityGrowthFactor - 1)) == 0, "Capacity growth factor must be a power of 2 for optimal performance.");

		static constexpr size_t kPageThresholdSize = 4096;
		static constexpr size_t kCachelineAlignSize = (sizeof(void*) == 8) ? 64 : 32;

		template<typename T>
		static constexpr T* addressOf(T& arg) noexcept;

		template<typename T>
		static constexpr T align(T input, TypeIdentity_t<T> alignedValue) noexcept;

		template<typename T>
		static constexpr bool hasSingleBit(T value) noexcept;

		template<typename T>
		static constexpr T bitCeil(T value) noexcept;
		
		static size_t fastBitCeil(size_t value);

		template <typename T1, typename... Types>
		static constexpr size_t alignOf() noexcept;

		template<size_t ColumnIndex, typename... Types>
		static constexpr size_t getOffset() noexcept;

	private:
		template <typename T>
		static constexpr size_t getPaddedSizeOfImpl() noexcept;
		template <typename T1, typename T2, typename... Types>
		static constexpr size_t getPaddedSizeOfImpl() noexcept;

	public:
		template <typename ...Types>
		static constexpr size_t getPaddedSizeOf() noexcept;

		template <typename T, typename... Types>
		static constexpr size_t getSizeOf() noexcept;

	public:
		static void* alignedAlloc(size_t size, size_t alignment);
		static void alignedFree(void* aligned);

		template<typename T>
		static void safeRelease(T*& ptr) noexcept;

	public:
		template <typename T>
		static void swap(T& a, T& b) noexcept;
	};
}
#include "MemoryUtil.hpp"