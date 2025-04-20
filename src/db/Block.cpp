#include "Block.hpp"

void Block::rotateBlock()
{
    std::swap(w_curr, h_curr);
    rotate = (this->w == w_curr) ? 0 : 1;
}

void Block::updateBlock(int w_, int h_, int x, int y)
{
    w_curr = w_;
    h_curr = h_;
    rotate = (this->w == w_curr) ? 0 : 1;
    Bcoord = {x, y};
    Pcoord = {x + w_curr / 2, y + h_curr / 2};
}
