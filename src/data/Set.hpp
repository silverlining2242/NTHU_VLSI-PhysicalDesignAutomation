#pragma once
#include "Input.hpp"
#include <unordered_map>
#include <vector>
#include <list>
class Cell;

/* each set has its own bucket to order the cells */
class Set
{
    Input *input; // when need to operate on the element from the other class, declare pointer to that class
public:
    int setNo;
    int numCells;
    float totalArea;
    float setArea;
    std::vector<Cell *> setCells;
    int pMax; // = max netnum of the cells
    int maxGain;                                            
    std::unordered_map<int, std::list<Cell *> *> bucketlist; // as len and idx of vector might change

    Set() = default;
    Set(Input *input, int setNo);

    // for bucket operate
    Cell *get_MaxGainCell();
    // void init_bucket();
    // void insertNode();
    // void insertNode(Cell *cell);
    // void removeNode(Cell *cell);

    ~Set() //** release memory
    {
        for (auto &[gain, listPtr] : bucketlist)
        {
            delete listPtr;
        }
        bucketlist.clear();
    }
};
