#pragma once
#include <vector>
#include <string>

class Cell;
class Net
{
public:
    std::string name;
    int numCell;
    int netWt;
    std::vector<Cell *> cells;


    Net();
    Net(const std::string &name, const int numCell, const int netWt);
};