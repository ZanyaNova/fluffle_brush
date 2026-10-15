#define _CRT_SECURE_NO_WARNINGS
// Generates src/misc/blue_noise_table.h, the void-and-cluster rank map used by BlueNoise.
// Not part of the SCons build. Rebuild the table with (from a VS developer prompt, at the repo root):
//   cl /nologo /O2 /EHsc /std:c++17 tools/blue_noise/generate_blue_noise.cpp /Fe:generate_blue_noise.exe
//   generate_blue_noise.exe src/misc/blue_noise_table.h
// Size must match BlueNoise::Size.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <random>
#include <vector>

constexpr int Size = 128;

namespace {
    constexpr int TotalCells = Size * Size;
    constexpr double Sigma = 1.9;

    // Energy field of a set of points, using a toroidal gaussian kernel over the whole tile (void-and-cluster, Ulichney 1993).
    // The kernel isn't truncated and uses doubles, so sparse points (low densities) still see their far neighbours.
    class EnergyField {
        public:
            std::vector<double> energy = std::vector<double>(TotalCells, 0.0);
            std::vector<uint8_t> points = std::vector<uint8_t>(TotalCells, 0);

            EnergyField() {
                _kernel = std::vector<double>(TotalCells, 0.0);
                for (int y = 0; y < Size; y++) {
                    int distanceY = std::min(y, Size - y);
                    for (int x = 0; x < Size; x++) {
                        int distanceX = std::min(x, Size - x);
                        _kernel[y * Size + x] = std::exp(-(distanceX * distanceX + distanceY * distanceY) / (2.0 * Sigma * Sigma));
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
                int centerX = index % Size;
                int centerY = index / Size;
                for (int y = 0; y < Size; y++) {
                    int kernelRow = ((y - centerY + Size) % Size) * Size;
                    for (int x = 0; x < Size; x++) {
                        energy[y * Size + x] += sign * _kernel[kernelRow + (x - centerX + Size) % Size];
                    }
                }
            }
    };
}

static std::vector<int> generateRanks() {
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

    return ranks;
}

int main(int argc, char **argv) {
    if (argc != 2) {
        std::fprintf(stderr, "usage: generate_blue_noise <output header>\n");
        return 1;
    }

    std::vector<int> ranks = generateRanks();

    FILE *file = std::fopen(argv[1], "w");
    if (file == nullptr) {
        std::fprintf(stderr, "cannot write %s\n", argv[1]);
        return 1;
    }

    std::fprintf(file, "// Generated by tools/blue_noise/generate_blue_noise.cpp. Do not edit.\n");
    std::fprintf(file, "#ifndef BLUE_NOISE_TABLE_H\n#define BLUE_NOISE_TABLE_H\n\n#include <cstdint>\n\n");
    std::fprintf(file, "// Void-and-cluster rank of each cell of the %dx%d tile, row by row\n", Size, Size);
    std::fprintf(file, "static const uint16_t BlueNoiseRanks[%d] = {\n", Size * Size);
    for (int i = 0; i < Size * Size; i++) {
        std::fprintf(file, "%s%d,%s", i % 16 == 0 ? "    " : "", ranks[i], i % 16 == 15 ? "\n" : " ");
    }
    std::fprintf(file, "};\n\n#endif\n");
    std::fclose(file);
    return 0;
}
