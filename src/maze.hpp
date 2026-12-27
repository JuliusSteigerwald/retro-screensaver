#pragma once
#include <cstdint>
#include <vector>

enum class MazeAlgo { RecursiveBacktracker = 0, Prim, Kruskal, BinaryTree, Count };

const char* mazeAlgoName(MazeAlgo a);

// Grid maze. Each cell stores a bitmask of its walls (1 = wall present).
// World mapping: cell (x, y) spans X in [x*cs, (x+1)*cs], Z in [y*cs, (y+1)*cs].
// Direction indices: 0 = north (-Z), 1 = east (+X), 2 = south (+Z), 3 = west (-X).
struct Maze {
    static constexpr uint8_t N = 1, E = 2, S = 4, W = 8;
    static constexpr int DX[4] = {0, 1, 0, -1};
    static constexpr int DY[4] = {-1, 0, 1, 0};
    static constexpr uint8_t BIT[4] = {N, E, S, W};
    static constexpr uint8_t OPP[4] = {S, W, N, E};

    int w = 0, h = 0;
    std::vector<uint8_t> walls;
    MazeAlgo algo = MazeAlgo::RecursiveBacktracker;

    void generate(int width, int height, MazeAlgo a, uint32_t seed);

    bool wall(int x, int y, uint8_t dirBit) const {
        if (x < 0 || x >= w || y < 0 || y >= h) return true;
        return (walls[(size_t)y * w + x] & dirBit) != 0;
    }
};
