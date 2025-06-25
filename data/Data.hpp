#pragma once
#include "../db/Cell.hpp"
#include "../db/Row.hpp"
#include <vector>
#include <unordered_map>
#include <map>

class Data
{
public:
    // input
    double maxDis = 0;
    int numCells = 0;
    int numRows = 0;
    int numBlockages = 0;

    std::vector<Cell::ptr> cells;
    std::vector<Blockage::ptr> blockages;
    std::vector<Row::ptr> rows;
    // pre calc: **assumption: all row height are the same
    int maxIdxOffset = 0; // max allowable rowIdx offset
    int rowHeight = 0;
    // result for output
    double totalDis = 0;
    double final_maxDis = 0;

    Data() {}
    // ~Data() // use shared_ptr for each element so not need below
    // {
    //     for (auto c : cells)
    //         delete c;
    //     for (auto blk : blockages)
    //         delete blk;
    //     for (auto r : rows)
    //         delete r;
    // }
};
