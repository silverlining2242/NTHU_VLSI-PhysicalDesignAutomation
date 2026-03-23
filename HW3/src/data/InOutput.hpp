#pragma once
#include "Data.hpp"
#include "../db/Node.hpp"
#include "../db/Block.hpp"
#include "../db/Net.hpp"
#include <string>
#include <unordered_set>

class Parser
{
    Input *input;

public:
    Parser(Input *input) : input(input) {}
    void readInput(const std::string &filepath);
    void writeOutput(const std::string &filepath);
    //
    void printcheck_input();
};
