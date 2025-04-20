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
// testtt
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

    //
    Solver solve(&data);

    // only initial
    // std::vector<int> expression = solve.getInitialExpression();
    // double cost = solve.getCost(expression, 1, 1, 1).second;
    // std::cout << "initial: " << "\n";
    // solve.printcheck_all(1, &expression);
    // bool result = false;

    // std::pair<int, double> final = solve.getCost(expression, 1, 0);
    // std::cout << "initial: " << "\n";
    // solve.printcheck_all(1, &expression);

    bool result = solve.Simulated_Annealing(false, 0.9, 1e-5, 0.7, 1000, 1, 0, 30);
    // int count = 1;
    // while (!result && count != 0)
    // {
    //     std::cout << "----next round of SA:  " << count << "\n";
    //     result = solve.Simulated_Annealing(true, 0.98, 1e-5, 0.95, 100, 1, 0, 30);
    //     count--;
    // }

    /* . output result*/
    io.WriteOutput(outputFile);

#ifdef PRINT
    io.printcheck_input();
#endif

    return 0;
}
// std::vector<int> expression = {6, 7, 3, 5, 4, -1, -2, -1, -2, 0, -1, 2, -1, 1, -1, 12, -1, 15, 22, -1, 16, -1, 21, -1, 13, -1, 23, -1, 19, -1, 10, -1, 17, -1, 18, -1, 26, -1, 9, -1, 30, -1, 8, -1, 11, -1, 14, -1, -2, 42, 36, -1, 34, -1, 38, -1, 27, -1, 24, -1, 37, -1, 28, -1, 47, -1, 33, -1, 29, -1, 20, -1, 40, -1, 32, -1, 49, -1, 25, -1, -2, 35, 43, 31, -2, -1, 39, -1, 44, -1, 58, -1, 48, -1, 55, -1, 46, -1, 45, -1, 41, -1, 63, -1, 53, -1, 52, -1, 61, -1, 51, -1, -2, 57, 59, 56, -2, 69, -2, -1, 54, -1, 66, -1, 67, -1, 64, -1, 62, -1, 73, -1, 76, -1, 68, -1, 50, -1, 60, -1, 65, -1, 71, -1, -2, 79, 72, -1, 77, -1, 92, -1, 80, -1, 78, -1, 81, -1, 82, -1, 96, -1, 70, -1, 87, -1, 97, -1, 86, -1, 84, -1, 74, -1, 104, -1, 83, -1, 94, -1, 111, -1, 89, -1, 75, -1, 99, -1, -2, 93, 109, -1, 103, -1, 90, -1, 100, -1, 85, -1, 91, -1, 106, -1, 102, -1, 110, -1, 101, -1, 112, -1, 108, -1, 115, -1, 88, -1, 95, -1, 114, -1, 113, -1, 105, -1, 125, -1, 98, -1, -2, 132, 129, -1, 118, -1, 107, -1, 116, -1, 126, -1, 117, -1, 123, -1, 119, -1, 120, -1, 128, -1, 122, -1, 127, -1, 138, -1, 144, -1, 130, -1, 121, -1, 131, -1, 142, -1, -2, 124, 134, -1, 135, -1, 145, -1, 154, -1, 152, -1, 155, -1, 143, -1, 137, -1, 133, -1, 141, -1, 146, -1, 150, -1, 153, -1, 157, -1, 147, -1, 171, -1, 139, -1, 149, -1, 148, -1, 159, -1, 156, -1, 136, -1, -2, 158, 174, -1, 160, -1, 165, -1, 166, -1, 140, -1, 161, -1, 169, -1, 180, -1, 167, -1, 195, -1, 168, -1, 151, -1, 172, -1, 164, -1, 163, -1, 170, -1, 179, -1, 181, -1, 175, -1, 194, -1, 177, -1, 191, -1, 199, -1, -2, 188, 186, -1, 183, -1, 197, -1, 176, -1, 182, -1, 162, -1, 173, -1, 193, -1, 178, -1, 189, -1, 196, -1, 184, -1, 190, -1, 192, -1, 187, -1, 198, -1, 185, -1, -2};