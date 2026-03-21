#pragma once
#include "Input.hpp"
#include <unordered_map>
#include <unordered_set>
#include <map>
#include <vector>
#include <list>
class Cell;

/* each set has its own bucket to order the cells */
class Set
{
    Input *input; // when need to operate on the element from the other class, declare pointer to that class
public:
    int setNo;
    long long numCells;
    long long totalArea;
    long long setArea;
    std::unordered_set<Cell *> setCells;
    std::map<int, std::list<Cell *>> bucketlist;
    // std::unordered_map<int, std::list<Cell *>> bucketlist;    // use unordered_map for bucket

    // For opts: pMax; maxGain, minGain(max netnum of the cells)
    Set() = default;
    Set(Input *input, int setNo);

    ~Set() //** release memory
    {
        bucketlist.clear();
    }
};
