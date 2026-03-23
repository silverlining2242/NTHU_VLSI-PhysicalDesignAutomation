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

    /* 1. parse input data -> two set of data*/
    Data data;
    InOutput io(&data);
    io.parseInputFile(inputFile);

    Data data_opt;
    InOutput io_opt(&data_opt);
    io_opt.parseInputFile(inputFile);

    /* 2. Run legalizer  */
    Legalizer legalizer_safe(&data);
    (void)legalizer_safe.run_Legalizer(true);
    // run for opt result
    Legalizer legalizer_opt(&data_opt);
    bool isFinish_opt = legalizer_opt.run_Legalizer(false);

    /* 3. output result*/
    if (isFinish_opt)
        io_opt.WriteOutput(outputFile);
    else
        io.WriteOutput(outputFile);

    return 0;
}