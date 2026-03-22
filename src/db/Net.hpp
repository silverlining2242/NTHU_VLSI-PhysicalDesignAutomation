#pragma once
#include <memory>
#include <vector>
#include "Block.hpp"

class Net
{
public:
    // using ptr = std::shared_ptr<Net>;
    std::string name;
    int numPins = 0;
    std::vector<Pin *> pins;

    // Net() {};
    Net(const std::string &name_, int numPins_) : name(name_), numPins(numPins_) {}
    int wirelength() const;
};