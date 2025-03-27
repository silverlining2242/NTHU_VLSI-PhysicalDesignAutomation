#pragma once
#include "Set.hpp"
#include "../partition/Partition.hpp"
#include <fstream>
#include <iostream>
#include <vector>

class Output
{
    Partition *partitionResult;

public:
    int cutSize;
    int numSetA, numSetB;
    std::vector<Cell *> *setCells_A, *setCells_B;

    Output(Partition *partitionResult) : partitionResult(partitionResult)
    {
        numSetA = partitionResult->sets[0].setCells.size();
        numSetB = partitionResult->sets[1].setCells.size();
        setCells_A = &partitionResult->sets[0].setCells;
        setCells_B = &partitionResult->sets[1].setCells;

        cutSize = partitionResult->totalCutsize;
    }

    void WriteOutput(std::string const &filepath);
};