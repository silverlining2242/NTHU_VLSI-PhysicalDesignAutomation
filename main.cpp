#include <iostream>
#include <filesystem>
#include <string>
#include <vector>
#include "data/Data.hpp"
#include "data/InOutput.hpp"
#include "db/Cell.hpp"
#include "db/Row.hpp"
#include "solver/Legalizer.hpp"

int main(int argc, char *argv[])
{
    if (argc != 3)
    {
        std::cout << "Usage: ./hw5 <input_file> <output_file>" << std::endl;
        exit(-1);
    }
    std::string inputFile = argv[1];
    std::string outputFile = argv[2];

    /* 1. parse input data*/
    Data data;
    InOutput io(&data);
    io.parseInputFile(inputFile);
    io.printcheck_input();

    /* 2. placement*/
    Legalizer legal(&data);
    legal.run_Legalizer();

    /* 3. output result*/
    io.WriteOutput(outputFile);

    return 0;
}