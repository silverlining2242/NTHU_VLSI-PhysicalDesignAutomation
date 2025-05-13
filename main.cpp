#include <iostream>
#include <filesystem>
#include <string>
#include <vector>
#include "data/Data.hpp"
#include "data/InOutput.hpp"
#include "db/Block.hpp"
#include "db/Node.hpp"
#include "planning/Floorplan.hpp"
#include "BStarTree/BStarTree.hpp"
#include "timer.hpp"
#define PRINT

int main(int argc, char *argv[])
{
    if (argc != 3)
    {
        std::cout << "Usage: ./hw4 <input_file> <output_file>" << std::endl;
        exit(-1);
    }
    std::string inputFile = argv[1];
    std::string outputFile = argv[2];

    /* 1. parse input data*/
    Data data;
    InOutput io(&data);
    io.parseInputFile(inputFile);
    io.printcheck_input();

    /* 2. Floorplanning*/
    FP fp(&data);
    // fp.seed = 5487;
    // fp.floorplanning_sym(5, 1);
    // fp.floorplanning(30, 10); // 30s is better than 250s !
    fp.floorplanning_all(5487, 3, 10, 30, 10);

    /* 3. output result*/
    io.WriteOutput(outputFile);

    return 0;
}
