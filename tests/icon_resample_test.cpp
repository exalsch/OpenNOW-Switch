#include "icon_resample.hpp"

#include <array>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace
{

using Pixel = std::array<std::uint8_t, 3>;

constexpr int kOutput = 256;

struct Image
{
    int width;
    int height;
    std::vector<std::uint8_t> rgb;

    // The vector holds exactly width * height pixels, so a read outside the
    // image is a heap overflow that the sanitizer run reports.
    Image(int w, int h, Pixel fill)
        : width(w), height(h), rgb(static_cast<std::size_t>(w) * h * 3)
    {
        for (int y = 0; y < h; ++y)
            for (int x = 0; x < w; ++x)
                Set(x, y, fill);
    }

    void Set(int x, int y, Pixel pixel)
    {
        const std::size_t offset = (static_cast<std::size_t>(y) * width + x) * 3;
        for (std::size_t channel = 0; channel < 3; ++channel)
            rgb[offset + channel] = pixel[channel];
    }

    std::vector<std::uint8_t> Resample(int output = kOutput) const
    {
        return opennow::ResampleCenterSquare(rgb.data(), width, height, output);
    }
};

Pixel At(const std::vector<std::uint8_t>& square, int x, int y, int size = kOutput)
{
    const std::size_t offset = (static_cast<std::size_t>(y) * size + x) * 3;
    return {square[offset], square[offset + 1], square[offset + 2]};
}

void AssertSolid(const std::vector<std::uint8_t>& square, Pixel expected)
{
    assert(square.size() == static_cast<std::size_t>(kOutput) * kOutput * 3);
    for (int y = 0; y < kOutput; ++y)
        for (int x = 0; x < kOutput; ++x)
            assert(At(square, x, y) == expected);
}

void SolidColourStaysExact()
{
    constexpr Pixel colour {118, 185, 3};
    AssertSolid(Image(600, 900, colour).Resample(), colour);
    AssertSolid(Image(900, 600, colour).Resample(), colour);
    AssertSolid(Image(100, 100, colour).Resample(), colour);
    AssertSolid(Image(1, 1, colour).Resample(), colour);
    AssertSolid(Image(257, 511, {255, 255, 255}).Resample(), {255, 255, 255});
}

void FineDetailIsAveraged()
{
    Image checkerboard(512, 512, {0, 0, 0});
    for (int y = 0; y < 512; ++y)
        for (int x = y % 2; x < 512; x += 2)
            checkerboard.Set(x, y, {255, 255, 255});
    const auto square = checkerboard.Resample();
    // The average is 127.5, which rounds up.
    for (const std::uint8_t value : square)
        assert(value == 128);
}

// Center-aligned bilinear sampling of 0 | 255 at four pixels gives 0, 63.75,
// 191.25 and 255. Nearest neighbour and truncation both miss these values.
void EnlargingInterpolatesAndRounds()
{
    constexpr Pixel black {0, 0, 0};
    constexpr Pixel white {255, 255, 255};
    constexpr std::array<std::uint8_t, 4> ramp {0, 64, 191, 255};
    Image columns(2, 2, black);
    columns.Set(1, 0, white);
    columns.Set(1, 1, white);
    Image rows(2, 2, black);
    rows.Set(0, 1, white);
    rows.Set(1, 1, white);
    const auto across = columns.Resample(4);
    const auto down = rows.Resample(4);
    assert(across.size() == 4 * 4 * 3 && down.size() == across.size());
    for (int y = 0; y < 4; ++y)
    {
        for (int x = 0; x < 4; ++x)
        {
            const std::uint8_t h = ramp[static_cast<std::size_t>(x)];
            const std::uint8_t v = ramp[static_cast<std::size_t>(y)];
            assert((At(across, x, y, 4) == Pixel {h, h, h}));
            assert((At(down, x, y, 4) == Pixel {v, v, v}));
        }
    }
}

void SameSizeIsUnchanged()
{
    Image source(kOutput, kOutput, {0, 0, 0});
    for (int y = 0; y < kOutput; ++y)
        for (int x = 0; x < kOutput; ++x)
            source.Set(x, y, {static_cast<std::uint8_t>(x), static_cast<std::uint8_t>(y),
                              static_cast<std::uint8_t>(x ^ y)});
    assert(source.Resample() == source.rgb);
}

// 300 uses the area average with fractional coverage, 100 the bilinear path.
// This checks the position of the split and the borders; the exact values
// between two colours are in EnlargingInterpolatesAndRounds.
void SplitKeepsBothHalvesWithoutBorder(int size)
{
    constexpr Pixel left {200, 60, 20};
    constexpr Pixel right {20, 60, 200};
    Image source(size, size, left);
    for (int y = 0; y < size; ++y)
        for (int x = size / 2; x < size; ++x)
            source.Set(x, y, right);
    const auto square = source.Resample();
    for (int y = 0; y < kOutput; ++y)
    {
        for (int x = 0; x < kOutput; ++x)
        {
            const Pixel pixel = At(square, x, y);
            if (x < kOutput / 2 - 2)
                assert(pixel == left);
            else if (x >= kOutput / 2 + 2)
                assert(pixel == right);
            else
                assert(pixel[0] >= 20 && pixel[0] <= 200 && pixel[1] == 60 &&
                       pixel[2] >= 20 && pixel[2] <= 200);
        }
    }
}

// Everything outside the center crop is marked, up to the pixel next to it.
void OnlyTheCenterCropShows(int width, int height)
{
    constexpr Pixel inside {10, 120, 40};
    const int crop = width < height ? width : height;
    const int left = (width - crop) / 2;
    const int top = (height - crop) / 2;
    Image source(width, height, {255, 0, 255});
    for (int y = top; y < top + crop; ++y)
        for (int x = left; x < left + crop; ++x)
            source.Set(x, y, inside);
    AssertSolid(source.Resample(), inside);
}

void InvalidInputIsEmpty()
{
    const Image source(4, 4, {1, 2, 3});
    const auto* rgb = source.rgb.data();
    assert(opennow::ResampleCenterSquare(nullptr, 4, 4, kOutput).empty());
    assert(opennow::ResampleCenterSquare(rgb, 0, 4, kOutput).empty());
    assert(opennow::ResampleCenterSquare(rgb, 4, 0, kOutput).empty());
    assert(opennow::ResampleCenterSquare(rgb, -4, 4, kOutput).empty());
    assert(opennow::ResampleCenterSquare(rgb, 4, -4, kOutput).empty());
    assert(opennow::ResampleCenterSquare(rgb, 4, 4, 0).empty());
    assert(opennow::ResampleCenterSquare(rgb, 4, 4, -1).empty());
}

} // namespace

int main()
{
    SolidColourStaysExact();
    FineDetailIsAveraged();
    EnlargingInterpolatesAndRounds();
    SameSizeIsUnchanged();
    SplitKeepsBothHalvesWithoutBorder(300);
    SplitKeepsBothHalvesWithoutBorder(100);
    OnlyTheCenterCropShows(900, 600);
    OnlyTheCenterCropShows(600, 900);
    OnlyTheCenterCropShows(460, 215);
    OnlyTheCenterCropShows(101, 60);
    InvalidInputIsEmpty();
    return 0;
}
