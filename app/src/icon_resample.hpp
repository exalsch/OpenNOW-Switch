#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace opennow
{

namespace detail
{

// One source position and its share of an output pixel.
struct ResampleTap
{
    int source;
    std::uint64_t weight;
};

// The taps of one output pixel along one axis. All arithmetic is in integers:
// the weights of a pixel always add up to ResampleWeightSum, so a solid colour
// stays exact and no border can darken.
inline void ResampleTaps(
    int index, int crop_size, int output_size, std::vector<ResampleTap>& taps)
{
    taps.clear();
    const std::int64_t crop = crop_size;
    const std::int64_t output = output_size;
    if (crop > output)
    {
        // Area average: the output pixel covers [begin, end) in units of
        // 1 / output_size source pixels.
        const std::int64_t begin = index * crop;
        const std::int64_t end = begin + crop;
        for (std::int64_t source = begin / output; source * output < end; ++source)
        {
            const std::int64_t covered =
                std::min(end, (source + 1) * output) - std::max(begin, source * output);
            taps.push_back({static_cast<int>(source), static_cast<std::uint64_t>(covered)});
        }
        return;
    }

    // Bilinear between pixel centers, clamped to the crop at both ends.
    const std::int64_t scale = 2 * output;
    const std::int64_t position = std::clamp<std::int64_t>(
        (2 * static_cast<std::int64_t>(index) + 1) * crop - output, 0, (crop - 1) * scale);
    const std::int64_t source = position / scale;
    const std::int64_t fraction = position % scale;
    taps.push_back({static_cast<int>(source), static_cast<std::uint64_t>(scale - fraction)});
    if (fraction > 0)
        taps.push_back({static_cast<int>(source + 1), static_cast<std::uint64_t>(fraction)});
}

inline std::uint64_t ResampleWeightSum(int crop_size, int output_size)
{
    return crop_size > output_size
        ? static_cast<std::uint64_t>(crop_size)
        : 2 * static_cast<std::uint64_t>(output_size);
}

} // namespace detail

// Scales the center square of a packed RGB image to output_size x output_size.
// Uses an area average to reduce and bilinear sampling to enlarge. Returns an
// empty vector for invalid input.
inline std::vector<std::uint8_t> ResampleCenterSquare(
    const std::uint8_t* rgb, int width, int height, int output_size)
{
    if (!rgb || width <= 0 || height <= 0 || output_size <= 0)
        return {};

    const int crop_size = std::min(width, height);
    const std::size_t crop_x = static_cast<std::size_t>((width - crop_size) / 2);
    const std::size_t crop_y = static_cast<std::size_t>((height - crop_size) / 2);
    const std::size_t stride = static_cast<std::size_t>(width) * 3;
    const std::size_t output = static_cast<std::size_t>(output_size);

    std::vector<std::vector<detail::ResampleTap>> columns(output);
    for (int x = 0; x < output_size; ++x)
        detail::ResampleTaps(x, crop_size, output_size, columns[static_cast<std::size_t>(x)]);

    const std::uint64_t axis_sum = detail::ResampleWeightSum(crop_size, output_size);
    const std::uint64_t total = axis_sum * axis_sum;
    std::vector<std::uint8_t> square(output * output * 3);
    std::vector<detail::ResampleTap> rows;
    std::uint8_t* destination = square.data();
    for (int y = 0; y < output_size; ++y)
    {
        detail::ResampleTaps(y, crop_size, output_size, rows);
        for (const auto& column : columns)
        {
            std::uint64_t sum[3] {};
            for (const auto& row : rows)
            {
                const std::uint8_t* line =
                    rgb + (crop_y + static_cast<std::size_t>(row.source)) * stride + crop_x * 3;
                for (const auto& tap : column)
                {
                    const std::uint8_t* pixel = line + static_cast<std::size_t>(tap.source) * 3;
                    const std::uint64_t weight = row.weight * tap.weight;
                    for (int channel = 0; channel < 3; ++channel)
                        sum[channel] += weight * pixel[channel];
                }
            }
            for (const std::uint64_t value : sum)
                *destination++ = static_cast<std::uint8_t>((value + total / 2) / total);
        }
    }
    return square;
}

} // namespace opennow
