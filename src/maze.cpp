#include "maze.hpp"
#include <algorithm>
#include <numeric>
#include <random>

const char* mazeAlgoName(MazeAlgo a) {
    switch (a) {
        case MazeAlgo::RecursiveBacktracker: return "recursive backtracker";
        case MazeAlgo::Prim:                 return "Prim's";
        case MazeAlgo::Kruskal:              return "Kruskal's";
        case MazeAlgo::BinaryTree:           return "binary tree";
        default:                             return "?";
    }
}

void Maze::generate(int width, int height, MazeAlgo a, uint32_t seed) {
    w = width;
    h = height;
    algo = a;
    walls.assign((size_t)w * h, (uint8_t)(N | E | S | W));
    std::mt19937 rng(seed);

    switch (a) {
    case MazeAlgo::RecursiveBacktracker: {
        std::vector<uint8_t> visited((size_t)w * h, 0);
        std::vector<int> stack;
        int start = (int)(rng() % (uint32_t)(w * h));
        visited[start] = 1;
        stack.push_back(start);
        while (!stack.empty()) {
            int cur = stack.back();
            int cx = cur % w, cy = cur / w;
            int dirs[4], n = 0;
            for (int d = 0; d < 4; d++) {
                int nx = cx + DX[d], ny = cy + DY[d];
                if (nx >= 0 && nx < w && ny >= 0 && ny < h && !visited[(size_t)ny * w + nx])
                    dirs[n++] = d;
            }
            if (n == 0) {
                stack.pop_back();
                continue;
            }
            int d = dirs[rng() % (uint32_t)n];
            int nx = cx + DX[d], ny = cy + DY[d];
            walls[cur] &= (uint8_t)~BIT[d];
            walls[(size_t)ny * w + nx] &= (uint8_t)~OPP[d];
            visited[(size_t)ny * w + nx] = 1;
            stack.push_back(ny * w + nx);
        }
        break;
    }
    case MazeAlgo::Prim: {
        std::vector<uint8_t> inMaze((size_t)w * h, 0);
        struct Edge { int cell; int dir; };
        std::vector<Edge> frontier;
        auto addFrontier = [&](int cell) {
            int cx = cell % w, cy = cell / w;
            for (int d = 0; d < 4; d++) {
                int nx = cx + DX[d], ny = cy + DY[d];
                if (nx >= 0 && nx < w && ny >= 0 && ny < h && !inMaze[(size_t)ny * w + nx])
                    frontier.push_back({cell, d});
            }
        };
        int start = (int)(rng() % (uint32_t)(w * h));
        inMaze[start] = 1;
        addFrontier(start);
        while (!frontier.empty()) {
            int i = (int)(rng() % (uint32_t)frontier.size());
            Edge e = frontier[i];
            frontier[i] = frontier.back();
            frontier.pop_back();
            int cx = e.cell % w, cy = e.cell / w;
            int nx = cx + DX[e.dir], ny = cy + DY[e.dir];
            int ni = ny * w + nx;
            if (inMaze[ni]) continue;
            walls[e.cell] &= (uint8_t)~BIT[e.dir];
            walls[ni] &= (uint8_t)~OPP[e.dir];
            inMaze[ni] = 1;
            addFrontier(ni);
        }
        break;
    }
    case MazeAlgo::Kruskal: {
        std::vector<int> parent((size_t)w * h);
        std::iota(parent.begin(), parent.end(), 0);
        auto find = [&](int x) {
            while (parent[x] != x) {
                parent[x] = parent[parent[x]];
                x = parent[x];
            }
            return x;
        };
        struct E2 { int a, b; uint8_t ba, bb; };
        std::vector<E2> edges;
        for (int y = 0; y < h; y++)
            for (int x = 0; x < w; x++) {
                if (x + 1 < w) edges.push_back({y * w + x, y * w + x + 1, E, W});
                if (y + 1 < h) edges.push_back({y * w + x, (y + 1) * w + x, S, N});
            }
        std::shuffle(edges.begin(), edges.end(), rng);
        int components = w * h;
        for (const E2& e : edges) {
            int ra = find(e.a), rb = find(e.b);
            if (ra == rb) continue;
            parent[ra] = rb;
            walls[e.a] &= (uint8_t)~e.ba;
            walls[e.b] &= (uint8_t)~e.bb;
            if (--components == 1) break;
        }
        break;
    }
    case MazeAlgo::BinaryTree: {
        for (int y = 0; y < h; y++)
            for (int x = 0; x < w; x++) {
                int opts[2], n = 0;
                if (y > 0) opts[n++] = 0;     // north
                if (x + 1 < w) opts[n++] = 1; // east
                if (n == 0) {                 // top-right corner: connect it anyway
                    if (x > 0) opts[n++] = 3;     // west
                    if (y + 1 < h) opts[n++] = 2; // south
                    if (n == 0) continue;
                }
                int d = opts[rng() % (uint32_t)n];
                int i = y * w + x;
                int nx = x + DX[d], ny = y + DY[d];
                walls[i] &= (uint8_t)~BIT[d];
                walls[(size_t)ny * w + nx] &= (uint8_t)~OPP[d];
            }
        break;
    }
    default:
        break;
    }
}
