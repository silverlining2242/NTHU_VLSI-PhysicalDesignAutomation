#include "../db/Cell.hpp"
#include "../db/Net.hpp"
#include <vector>

class Input
{
public:
    std::vector<Cell *> cells;
    std::vector<Net *> nets;
    int die_w, die_h;
    int utilize_A, utilize_B; //ratio
    int num_TotalCells, num_TotalNets;

    // key: MC1  value: pair <pair, pair> { {7,10}, {7,15}}
    std::unordered_map<std::string, std::pair<std::pair<int, int>, 
    std::pair<int, int>> > libCellSizes;

    // keyL C1  value: a pointer to a Cell object, for Net storing cell*
    std::unordered_map<std::string, Cell *> cellMap;

    void parseInputFile(const std::string &filename);
    void printSummary();
    ~Input()
    {
        for (auto c : cells)
            delete c;
        for (auto n : nets)
            delete n;
    }
};
