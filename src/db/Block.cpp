#include "Block.hpp"
#include <algorithm>
#include <limits>
Block::Block()
    : width(0), height(0), x(0), y(0), isRotated(false), pin(new Pin(name, x, y)) {}

Block::Block(const std::string &name_, int width_, int height_)
    : name(name_), width(width_), height(height_), x(0), y(0), isRotated(false), pin(new Pin(name, x, y)) {}

int Block::currWidth() const
{
    return (isRotated) ? height : width;
}

int Block::currHeight() const
{
    return (isRotated) ? width : height;
}

void Block::update(int width_, int height_, int x_, int y_)
{
    x = x_;
    y = y_;
    isRotated = (width != width_);
    pin->x = x_ + width_ / 2;
    pin->y = y_ + height_ / 2;
}

Pin::Pin() : x(0), y(0) {}

Pin::Pin(const std::string &name_, int x_, int y_) : name(name_), x(x_), y(y_) {}