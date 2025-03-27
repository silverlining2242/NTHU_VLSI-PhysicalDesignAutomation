#include "Output.hpp"
#include <fstream>
#include <iostream>

void Output::WriteOutput(const std::string &filepath)
{
    std::ofstream fout(filepath);
    if (!fout.is_open())
    {
        std::cerr << "Error: cannot open output file path\n";
        exit(EXIT_FAILURE);
    }

    fout << "CutSize " << cutSize << "\n";
    fout << "DieA " << numSetA << "\n";
    for (auto cell : *setCells_A)
    {
        fout << cell->name << "\n";
    }
    fout << "DieB " << numSetB << "\n";
    for (auto cell : *setCells_B)
    {
        fout << cell->name << "\n";
    }
}