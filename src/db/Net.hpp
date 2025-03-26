#pragma once
#include <vector>
#include <string>

class Cell;
class Net
{
public:
    std::string name;
    int numCell;
    int netWt = 0;
    int iscut = 0;
    std::pair<int, int> pair_numCells = {0, 0};
    int isCritical = 0;
    std::vector<Cell *> cells;

    Net();
    Net(const std::string &name, const int numCell, const int netWt);
};