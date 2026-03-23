#pragma once
#include <memory>
#include <string>
#include <vector>
#include "../db/Block.hpp"
#include "../db/Net.hpp"

class Input
{
public:
    std::vector<Block *> blocks; // = vector<Block *> blocks;
    std::vector<Pin *> fixedPins;
    std::vector<Net *> nets;
    double deadRatio;
    //
    int num_blocks = 0;
    int num_pads = 0;
    int num_nets = 0;
    long long total_area;
    int len_area = 0;
    // result:
    int WL_final = 0;

    Input(double deadRatio) : deadRatio(deadRatio) {}
    ~Input()
    {
        for (auto block : blocks)
            delete block;
        for (auto pin : fixedPins)
            delete pin;
        for (auto net : nets)
            delete net;
    }
};