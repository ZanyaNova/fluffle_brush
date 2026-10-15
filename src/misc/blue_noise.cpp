#include "blue_noise.h"
#include "blue_noise_table.h"

static_assert(sizeof(BlueNoiseRanks) / sizeof(BlueNoiseRanks[0]) == BlueNoise::Size * BlueNoise::Size, "blue_noise_table.h doesn't match BlueNoise::Size");

float BlueNoise::getThreshold(int64_t x, int64_t y) {
    int64_t wrappedX = ((x % Size) + Size) % Size;
    int64_t wrappedY = ((y % Size) + Size) % Size;
    return (BlueNoiseRanks[wrappedY * Size + wrappedX] + 0.5f) / (Size * Size);
}
