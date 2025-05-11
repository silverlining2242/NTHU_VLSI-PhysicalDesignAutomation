#include "Block.hpp"

void Block::updateRotate()
{
    rotate = (this->w == w_origin) ? 0 : 1;
}

void Block::updateBlock(int w_, int h_, int x, int y)
{
    this->w = w_;
    this->h = h_;
    Bcoord = {x, y};
}

void Block::updateBlockCoord(int x_, int y_)
{
    Bcoord = {x_, y_};
}