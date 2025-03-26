#pragma once
#include <iostream>
#include <vector>
#include <string>

class Net; // forward declare if Cell only contain the Net * , not full definition of Net
class Cell
{
public:
    std::string name;
    std::vector<Net *> nets;
    int set_no;
    std::vector<int> sizes;
    // int sizeA, sizeB;
    int numNet = 0;
    int gain = 0;
    bool locked;

    Cell *prev, *next;

    Cell();
    Cell(const std::string &name, int sizeA, int sizeB); //*reference &name to avoid copy!
};
