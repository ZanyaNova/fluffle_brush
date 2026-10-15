#include "blue_noise.h"

#include <algorithm>
#include <cmath>
#include <random>

namespace {
    constexpr int TotalCells = BlueNoise::Size * BlueNoise::Size;
    constexpr double Sigma = 1.9;

    // Energy field of a set of points, using a toroidal gaussian kernel over the whole tile (void-and-cluster, Ulichney 1993).
    // The kernel isn't truncated and uses doubles, so sparse points (low densities) still see their far neighbours.
    class EnergyField {
        public:
            std::vector<double> energy = std::vector<double>(TotalCells, 0.0);
            std::vector<uint8_t> points = std::vector<uint8_t>(TotalCells, 0);

            EnergyField() {
                _kernel = std::vector<double>(TotalCells, 0.0);
                for (int y = 0; y < BlueNoise::Size; y++) {
                    int distanceY = std::min(y, BlueNoise::Size - y);
                    for (int x = 0; x < BlueNoise::Size; x++) {
                        int distanceX = std::min(x, BlueNoise::Size - x);
                        _kernel[y * BlueNoise::Size + x] = std::exp(-(distanceX * distanceX + distanceY * distanceY) / (2.0 * Sigma * Sigma));
                    }
                }
            }

            void setPoint(int index, bool value) {
                if ((points[index] != 0) == value) {
                    return;
                }

                points[index] = value ? 1 : 0;
                addKernel(index, value ? 1.0 : -1.0);
            }

            // Rebuilds the energy from the current points, clearing the rounding left by many incremental updates
            void recompute() {
                std::fill(energy.begin(), energy.end(), 0.0);
                for (int i = 0; i < TotalCells; i++) {
                    if (points[i] != 0) {
                        addKernel(i, 1.0);
                    }
                }
            }

            // Point with the most crowded neighbourhood
            int tightestCluster() const {
                int result = -1;
                for (int i = 0; i < TotalCells; i++) {
                    if (points[i] != 0 && (result < 0 || energy[i] > energy[result])) {
                        result = i;
                    }
                }
                return result;
            }

            // Empty cell with the emptiest neighbourhood
            int largestVoid() const {
                int result = -1;
                for (int i = 0; i < TotalCells; i++) {
                    if (points[i] == 0 && (result < 0 || energy[i] < energy[result])) {
                        result = i;
                    }
                }
                return result;
            }

        private:
            std::vector<double> _kernel = std::vector<double>();

            void addKernel(int index, double sign) {
                int centerX = index % BlueNoise::Size;
                int centerY = index / BlueNoise::Size;
                for (int y = 0; y < BlueNoise::Size; y++) {
                    int kernelRow = ((y - centerY + BlueNoise::Size) % BlueNoise::Size) * BlueNoise::Size;
                    for (int x = 0; x < BlueNoise::Size; x++) {
                        energy[y * BlueNoise::Size + x] += sign * _kernel[kernelRow + (x - centerX + BlueNoise::Size) % BlueNoise::Size];
                    }
                }
            }
    };
}

float BlueNoise::getThreshold(int64_t x, int64_t y) {
    int64_t wrappedX = ((x % Size) + Size) % Size;
    int64_t wrappedY = ((y % Size) + Size) % Size;
    return getThresholds()[wrappedY * Size + wrappedX];
}

const std::vector<float> &BlueNoise::getThresholds() {
    static const std::vector<float> thresholds = generateThresholds();
    return thresholds;
}

std::vector<float> BlueNoise::generateThresholds() {
    // Fixed seed: the map must be identical on every run and machine
    std::mt19937 random(1337);
    std::uniform_int_distribution<int> cellDistribution(0, TotalCells - 1);

    // Initial pattern: random points relaxed until the tightest cluster is also the largest void
    EnergyField field = EnergyField();
    int initialCount = TotalCells / 10;
    int placed = 0;
    while (placed < initialCount) {
        int cell = cellDistribution(random);
        if (field.points[cell] == 0) {
            field.setPoint(cell, true);
            placed++;
        }
    }

    while (true) {
        int cluster = field.tightestCluster();
        field.setPoint(cluster, false);
        int voidCell = field.largestVoid();
        field.setPoint(voidCell, true);
        if (voidCell == cluster) {
            break;
        }
    }
    field.recompute();

    std::vector<int> ranks = std::vector<int>(TotalCells, 0);

    // Phase 1: rank the initial points by removing the tightest cluster each time.
    // Energies shrink by orders of magnitude as points get sparse, so rebuild them each time the count halves.
    EnergyField removalField = field;
    int nextRecompute = initialCount / 2;
    for (int rank = initialCount - 1; rank >= 0; rank--) {
        if (rank < nextRecompute) {
            removalField.recompute();
            nextRecompute /= 2;
        }

        int cluster = removalField.tightestCluster();
        removalField.setPoint(cluster, false);
        ranks[cluster] = rank;
    }

    // Phase 2: fill the largest void each time, up to half the cells
    int rank = initialCount;
    for (; rank < TotalCells / 2; rank++) {
        int voidCell = field.largestVoid();
        field.setPoint(voidCell, true);
        ranks[voidCell] = rank;
    }

    // Phase 3: empty cells are now the minority, so fill the tightest cluster of empty cells each time
    EnergyField emptyField = EnergyField();
    for (int i = 0; i < TotalCells; i++) {
        if (field.points[i] == 0) {
            emptyField.points[i] = 1;
        }
    }
    emptyField.recompute();
    for (; rank < TotalCells; rank++) {
        int cluster = emptyField.tightestCluster();
        emptyField.setPoint(cluster, false);
        ranks[cluster] = rank;
    }

    std::vector<float> thresholds = std::vector<float>(TotalCells, 0.0f);
    for (int i = 0; i < TotalCells; i++) {
        thresholds[i] = (ranks[i] + 0.5f) / TotalCells;
    }

    return thresholds;
}
