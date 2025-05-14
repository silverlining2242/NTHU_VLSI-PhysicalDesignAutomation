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
    // key:blk name  value: a pointer to a Block object, **for symGroup storing  use name to get the Block *
    std::unordered_map<std::string, Block *> blockMap;
    void parseInputFile(const std::string &filename);
    void freeInputMapHash(); // free the blockMap
    
    /*output write result*/
    void WriteOutput(std::string const &filepath);

    /*printcheck*/
    void printcheck_input();

    /* for testcase public1 adjust*/
    void adjustPublic1(std::string const &filepath);
};