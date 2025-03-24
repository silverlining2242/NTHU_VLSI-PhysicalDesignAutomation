#pragma once
#include <iostream>

class Net; // forward declare
class Cell
{
public:
    std::string name;
    std::vector<Net *> nets;
    int set_no;
    int sizeA, sizeB;
    int numNet;
    int gain;
    bool locked;

    Cell();
    Cell(const std::string &name, int sizeA, int sizeB); //*reference &name to avoid copy!
};
