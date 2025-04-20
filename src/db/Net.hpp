#pragma once
#include <vector>
#include <string>

class Block;
class Net
{
public:
    std::string name;
    int numPins; // numBlocks + numPads

    std::vector<Block *> blocks; // blocks + pad (use same structure)

    //
    Net() = default;
    Net(const std::string &name, const int numPins) : name(name), numPins(numPins) {};
};