#pragma once
#include "../db/Block.hpp"
#include <vector>
#include <unordered_map>

class Data
{
public:
    std::vector<Block *> blocks;
    std::vector<SymGroup *> symgroups;

    int num_blocks = 0;      // # of blocks not within any group! (independent blocks)
    int num_symGroups = 0;   // # of groups
    int num_totalBlocks = 0; // # of total blocks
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
        {
            for (auto &pair : s->symblocks) // also need to delete inside
            {
                if (pair.first)
                    delete pair.first;
                if (pair.second && pair.second != pair.first)
                    delete pair.second;
            }
            delete s;
        }
    }
};
