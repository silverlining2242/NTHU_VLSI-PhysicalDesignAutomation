#pragma once
#include "Set.hpp"
#include "../partition/Partition.hpp"
#include <fstream>
#include <iostream>
#include <vector>
#include <unordered_set>

class Output
{
    Partition *partitionResult;

public:
    Output(Partition *partitionResult) : partitionResult(partitionResult)
    {
    }

    void WriteOutput(std::string const &filepath);
};