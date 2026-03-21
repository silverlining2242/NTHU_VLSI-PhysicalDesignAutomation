#pragma once
#include <iostream>
#include <vector>
#include <string>
#include <list>

class Net; // forward declare if Cell only contain the Net * , not full definition of Net
class Cell
{
public:
    std::string name;
    std::vector<Net *> nets;
    int set_no;
    std::vector<long long> sizes;
    int numNet;
    int gain;
    int locked;
    int gain_area;
    int maxNetWt;
    // for bucket management
    std::list<Cell *>::iterator it_c; // use it to delete the cell in bucket
    // bool it_c_valid = true;
    // For opt variable
    int gain_c;
    int min_area;
    int max_area;

    Cell();
    Cell(const std::string &name, long long sizeA, long long sizeB); //*reference &name to avoid copy!
};
