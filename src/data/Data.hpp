#pragma once
#include "../db/Block.hpp"
#include "../db/Net.hpp"
#include <vector>
#include <unordered_map>

class Data
{
public:
    std::vector<Block *> blocks;
    std::vector<Block *> pads;
    std::vector<Net *> nets;

    double deadRatio;
    int num_blocks;
    int num_pads;
    int num_nets;
    // calc:
    long long total_area;
    long long len_area;
    long long total_wirelen;

    // key:blk name  value: a pointer to a Block object, **for Net storing cell
    // std::unordered_map<std::string, Block *> blockMap;
    // void parseInputFile(const std::string &filename);
    // void freeInputMapHash();

    Data(double deadRatio)
    {
        this->deadRatio = deadRatio;
        total_area = len_area = total_wirelen = 0;
    }
    ~Data()
    {
        for (auto b : blocks)
            delete b;
        for (auto p : pads)
            delete p;
        for (auto n : nets)
            delete n;
    }
};

