#include <iostream>
#include <filesystem>
#include <string>
#include <vector>
#include "data/Data.hpp"
#include "data/InOutput.hpp"
#include "db/Block.hpp"
#include "db/Net.hpp"
#include "db/Node.hpp"
#include "solver/Solver.hpp"
#include "timer.hpp"
#define PRINT
// this Bench New5- swap + add remedy but not execute -> 8 origin

int main(int argc, char *argv[])
{
    if (argc != 4)
    {
        std::cout << "Usage: ./hw3 <input_file> <output_file> <dead_ratio>" << std::endl;
        exit(-1);
    }
    std::string inputFile = argv[1];
    std::string outputFile = argv[2];
    double deadRatio = std::stod(argv[3]);

    /* 1. parse input data*/
    Data data(deadRatio);
    InOutput io(&data); // for I/O operate
    io.parseInputFile(inputFile);

    /* 2. Run floorplanning*/
    Solver solve(&data);
    bool result = false;
    solve.SA_Find(0.9, 1e-5, 0.9, 100, 1, 1, 30, 1e-6, 120); // SA param setting
    std::cout << data.total_wirelen << "\n";

    /* 3. output result*/
    io.WriteOutput(outputFile);

#ifdef PRINT
    io.printcheck_input();
#endif

    return 0;
}
// only initial
// std::vector<int> expression = solve.getInitialExpression();
// double cost = solve.getCost(expression, 1, 1);
// std::cout << "initial: " << "\n";
// solve.printcheck_all(1, &expression);
