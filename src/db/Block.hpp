#pragma once
#include <memory>
#include <string>
#include <vector>

class Pin
{
public:
    // using ptr = std::shared_ptr<Pin>;

    std::string name;
    int x, y;

    Pin();
    Pin(const std::string &name_, int x_, int y_);
};

class Block
{
public:
    // using ptr = std::shared_ptr<Block>;

    std::string name;
    int width, height;

    int x, y;
    bool isRotated;
    // Pin::ptr pin;
    Pin *pin;

    Block();
    Block(const std::string &name_, int width_, int height_);
    int currWidth() const;
    int currHeight() const;
    void update(int width_, int height_, int x_, int const y_);
};
