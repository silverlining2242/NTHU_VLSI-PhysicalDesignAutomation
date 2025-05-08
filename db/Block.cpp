#include "Block.hpp"

void Block::rotateBlock()
{
    std::swap(w, h);
    rotate = (this->w == w_origin) ? 0 : 1;
}

void Block::updateBlock(int w_, int h_, int x, int y)
{
    this->w = w_;
    this->h= h_;
    rotate = (this->w == w_origin) ? 0 : 1;
    Bcoord = {x, y};
}
