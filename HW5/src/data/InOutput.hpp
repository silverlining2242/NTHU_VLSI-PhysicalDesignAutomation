#pragma once
#include "Data.hpp"
#include <fstream>
#include <iostream>
#include <vector>
#include <unordered_set>

class Data; // forward declare
class InOutput
{
    Data *data;

public:
    InOutput(Data *data) : data(data) {};
    /*input parse*/
    void parseInputFile(const std::string &filename);

    /*output write result*/
    void WriteOutput(std::string const &filepath);

    /*printcheck*/
    void printcheck_input();
};