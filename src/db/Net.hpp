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
    std::vector<int> pair_numCells{0, 0};
    int isCritical = 0;
    std::vector<Cell *> cells; // always the same

    // For opt: variable
    std::pair<long long, long long> area_acc = {0, 0};   // if all cell on set 0/ 1
    std::pair<long long, long long> area_bound = {0, 0}; // min(each cell place in less area)/ max (each cell place in bigger area)
    //
    Net();
    Net(const std::string &name, const int numCell, const int netWt);
};