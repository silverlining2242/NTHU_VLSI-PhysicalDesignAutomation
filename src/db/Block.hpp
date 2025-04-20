#pragma once
#include <iostream>
#include <vector>
#include <string>
#include <list>

class Net; // forward declare if Block only contain the Net * , not full definition of Net
class Block
{
public:
    std::string name;
    int w, h;
    int w_curr, h_curr;
    int type;                   // 1: hardblock , 0: pads
    int rotate;                 // 1: rotated
    std::pair<int, int> Bcoord; // left-bottom
    std::pair<int, int> Pcoord; // pin-location center(round down)
    std::vector<Net *> nets;
    int numNet;

    // Block() = default;
    //*reference &name to avoid copy!
    Block(const std::string &name, int type, int w, int h) : name(name), type(type)
    {
        if (!type) // pad
        {
            Bcoord = {-1, -1};
            Pcoord = {w, h}; // use w, h as X-coord, Y-coord
            rotate = -1;
            w = h = w_curr = h_curr = 0;
        }
        else // block
        {
            this->w = w;
            this->h = h;
            w_curr = w;
            h_curr = h;
            Bcoord = {0, 0}; // get value until E generated
            Pcoord = {0, 0};
            rotate = 0;
        }
    }
    //
    void rotateBlock();
    void updateBlock(int w, int h, int x, int y);
};

/*
Pad and Block All use Block DS,

Pad only use Pcoord


*/
