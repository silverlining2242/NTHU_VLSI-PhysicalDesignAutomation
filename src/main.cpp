#include <iostream>
#include <string>
#include "data/Input.hpp"
#include "db/Cell.hpp"
#include "db/Net.hpp"

int main(int argc, char *argv[])
{
    if (argc != 3)
    {
        std::cout << "Usage: ./hw2 <input_file> <output_file>" << std::endl;
        exit(-1);
    }
    std::string inputFile = argv[1];
    std::string outputFile = argv[2];

    Input d;
    d.parseInputFile(inputFile);
    d.printSummary();
    return 0;
}
