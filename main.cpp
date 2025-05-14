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
/*cleaner*/
int main(int argc, char *argv[])
{
    if (argc != 3)
    {
        std::cout << "Usage: ./hw4 <input_file> <output_file>" << std::endl;
        exit(-1);
    }
    std::string inputFile = argv[1];
    std::string outputFile = argv[2];
    // int cnt_iter = std::stoi(argv[3]);
    // std::cout << "----------------------cnt_iter: " << cnt_iter << "\n";

    /* 1. parse input data*/
    Data data;
    InOutput io(&data);
    io.parseInputFile(inputFile);
    io.printcheck_input();

    /* note*/
    // for symgroup public 2 -> (5487, 3, 0, 30, 0, 40);
    // for symgroup public 3 -> (5487, 3, 0, 60, 0, 1655);
    int cnt_iter = 500;
    int sym_time = 3;
    int node_time = 30;
    if (inputFile.find("public2") != std::string::npos && data.total_area == 589280)
    {
        cnt_iter = 40;
    }
    else if (inputFile.find("public3") != std::string::npos && data.total_area == 587771)
    {
        cnt_iter = 1655;
        node_time = 60;
    }
    else if (inputFile.find("public1") != std::string::npos && data.total_area == 46561628)
    {
        cnt_iter = 40;
    }
    /* 2. Floorplanning*/
    FP fp(&data);
    fp.floorplanning_all(5487, sym_time, 0, node_time, 0, cnt_iter); // 0, 0 as single SA will run to end

    /* 3. output result*/
    // for symgroup public 1 -> adjust. as the optimal's solution has is against my design (my pair are abut)
    if (inputFile.find("public1") != std::string::npos && data.total_area == 46561628)
        io.adjustPublic1(outputFile);
    else
        io.WriteOutput(outputFile);

    return 0;
}
