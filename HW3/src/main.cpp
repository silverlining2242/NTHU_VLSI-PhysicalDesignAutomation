#include "data/InOutput.hpp"
#include "data/Data.hpp"
#include "solver/Solver.hpp"
#include "timer.hpp"

/*HW3 Makeup : fix timer not running to the end */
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

    Timer timer(2 * 60 - 5);

    Input input(deadRatio);
    Parser io(&input);
    io.readInput(inputFile);

    timer.startTimer("SA process");
    Solver solver(&input, timer);
    solver.floorPlanning(5 * 60 + 30); // timeforWL
    timer.stopTimer("SA process");

    io.writeOutput(outputFile);
    timer.printTime("SA process");
    return 0;
}
