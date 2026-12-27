#include "CommonBasePch.h"
#include "Color.h"

namespace keyh
{
    static float decodeSRGB(uint8 channel) noexcept
    {
        const float value = static_cast<float>(channel) / 255.0f;
        return value <= 0.04045f ? value / 12.92f : ::powf((value + 0.055f) / 1.055f, 2.4f);
    }

    inline static float saturateColorChannel(float value) noexcept
    {
        return value >= 1.0f ? 1.0f : value;
    }

    inline static uint8 quantizeColorChannel(float value) noexcept
    {
        return static_cast<uint8>(saturateColorChannel(value) * 255.0f + 0.5f);
    }

    static uint8 encodeSRGB(float channel) noexcept
    {
        const float value = saturateColorChannel(channel);
        const float encoded = value <= 0.0031308f ? value * 12.92f : 1.055f * ::powf(value, 1.0f / 2.4f) - 0.055f;
        return quantizeColorChannel(encoded);
    }

    LinearColor sRGB::toLinear() const noexcept
    {
        return LinearColor(decodeSRGB(_r), decodeSRGB(_g), decodeSRGB(_b), static_cast<float>(_a) / 255.0f);
    }

    sRGB LinearColor::toSRGB() const noexcept
    {
        return sRGB(encodeSRGB(_r), encodeSRGB(_g), encodeSRGB(_b), quantizeColorChannel(_a));
    }

    half4 LinearColor::toHalf4() const noexcept
    {
        return half4(_r, _g, _b, _a);
    }
}
