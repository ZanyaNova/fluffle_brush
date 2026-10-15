#ifndef BLUE_NOISE_H
#define BLUE_NOISE_H

#include <cstdint>
#include <vector>

// Tileable blue noise threshold map. Comparing a density against it gives evenly spread points,
// and the points kept at a lower density are always a subset of those kept at a higher one.
class BlueNoise {
    public:
        static constexpr int Size = 128;

        // Returns a threshold in (0, 1) for any integer position, wrapping around the tile
        static float getThreshold(int64_t x, int64_t y);

    private:
        static const std::vector<float> &getThresholds();
        static std::vector<float> generateThresholds();
};
#endif
