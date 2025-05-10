#pragma once
#include "../db/Block.hpp"
#include <vector>
#include <unordered_map>

class Data
{
public:
    std::vector<Block *> blocks;
    std::vector<SymGroup *> symgroups;

    int num_blocks = 0;
    int num_symGroups = 0;
    // calc:
    int total_area = 0;
    int calc_area = 0;
    int total_w = 0;
    int total_h = 0;

    Data()
    {
    }
    ~Data()
    {
        for (auto b : blocks)
            delete b;
        for (auto s : symgroups)
            delete s;
    }
};
