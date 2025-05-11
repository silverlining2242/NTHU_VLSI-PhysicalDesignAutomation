#pragma once
#include <iostream>
#include <vector>
#include <string>
#include <list>

class Block
{
public:
    std::string name;
    int w, h;
    int w_origin, h_origin;
    int type;                   // 0: normal, 1: symPair 2: symSelf
    int rotate;                 // 1: rotated
    std::pair<int, int> Bcoord; // left-bottom
    std::pair<int, int> Pcoord; // center of block

    //*reference &name to avoid copy!
    Block(const std::string &name, int w, int h) : name(name)
    {
        type = 0;
        this->w = w;
        this->h = h;
        w_origin = w;
        h_origin = h;
        Bcoord = {0, 0};
        Pcoord = {0, 0};
        rotate = 0;
    }
    //
    void updateRotate();
    void updateBlock(int w, int h, int x, int y);
    void updateBlockCoord(int x_, int y_);
};

class SymGroup
{
public:
    std::string name;
    int w, h; // final part
    int w_max, h_max;
    int num_blkspair;
    int rotate;
    int num_self;
    std::pair<int, int> Bcoord; // left-bottom

    std::vector<std::pair<Block *, Block *>> symblocks; // if self sym store the same

    // **TODO need vertical/ horozontal sym line
    SymGroup(const std::string &name, int num_blkspair) : name(name)
    {
        this->num_blkspair = num_blkspair;
        Bcoord = {0, 0};
        //
    }
};