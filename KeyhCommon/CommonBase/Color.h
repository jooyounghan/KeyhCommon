#pragma once

#include "ScalarVectorTypes.h"

namespace keyh
{
    struct LinearColor;

    // sRGB-encoded RGB channels and linear, unorm alpha.
    struct sRGB
    {
        uint8 _r;
        uint8 _g;
        uint8 _b;
        uint8 _a;

        constexpr sRGB() noexcept : _r(0), _g(0), _b(0), _a(255) {}
        constexpr sRGB(uint8 r, uint8 g, uint8 b, uint8 a = 255) noexcept
            : _r(r), _g(g), _b(b), _a(a) {}

        LinearColor toLinear() const noexcept;

        constexpr bool operator==(const sRGB& other) const noexcept
        {
            return _r == other._r && _g == other._g && _b == other._b && _a == other._a;
        }
        constexpr bool operator!=(const sRGB& other) const noexcept { return !(*this == other); }
    };

    // Linear-light RGB and alpha. RGB may exceed 1 for HDR values.
    struct LinearColor
    {
        float _r;
        float _g;
        float _b;
        float _a;

        constexpr LinearColor() noexcept : _r(0.0f), _g(0.0f), _b(0.0f), _a(1.0f) {}
        constexpr LinearColor(float r, float g, float b, float a = 1.0f) noexcept
            : _r(r), _g(g), _b(b), _a(a) {}

        // Clamp to [0, 1] when converting to 8-bit sRGB.
        sRGB toSRGB() const noexcept;

        // Convert each linear channel to half precision without sRGB encoding.
        half4 toHalf4() const noexcept;

        constexpr bool operator==(const LinearColor& other) const noexcept
        {
            return _r == other._r && _g == other._g && _b == other._b && _a == other._a;
        }
        constexpr bool operator!=(const LinearColor& other) const noexcept { return !(*this == other); }
    };

    static_assert(sizeof(sRGB) == 4, "sRGB must contain four bytes.");
    static_assert(sizeof(LinearColor) == 16, "LinearColor must contain four floats.");
}
