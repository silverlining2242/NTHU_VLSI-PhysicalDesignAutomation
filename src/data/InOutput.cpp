#include "InOutput.hpp"
#include <fstream>
#include <iostream>
#include <string>
#include <sstream>
#include <cmath>
#include <algorithm>

void InOutput::parseInputFile(const std::string &filename)
{
    std::ifstream infile(filename);
    if (!infile.is_open())
    {
        std::cerr << "cannot open inputfile\n";
        exit(EXIT_FAILURE);
    }

    std::string line;
    while (std::getline(infile, line))
    {
        std::istringstream iss(line);
        std::string word;
        iss >> word;
        if (word == "MaxDisplacementConstraint")
        {
            iss >> data->maxDis;
        }
        else if (word == "NumCells")
        {
            iss >> data->numCells;
        }
        else if (word == "Cell")
        {
            std::string cellName;
            double w, h, x, y;
            iss >> cellName >> w >> h >> x >> y;
            Cell *cell = new Cell(cellName, w, h, x, y);
            data->cells.push_back(Cell::ptr(cell));
            // cellMap[cellName] = cell; // no need to create Map, as no cell-net , net-cell relationship during parsing
        }
        else if (word == "NumBlockages")
        {
            iss >> data->numBlockages;
        }
        else if (word == "Blockage")
        {
            std::string nameB;
            double w, h, x, y;
            iss >> nameB >> w >> h >> x >> y;
            Blockage *blockage = new Blockage(nameB, w, h, x, y);
            data->blockages.push_back(Blockage::ptr(blockage));
        }
        else if (word == "Row")
        {
            std::string nameR;
            double siteW, siteNum, rowH, x, y;
            iss >> nameR >> siteW >> rowH >> x >> y >> siteNum;
            Row *row = new Row(nameR, siteW, siteNum, rowH, x, y);
            data->rows.push_back(Row::ptr(row));
        }
    }
    // sort the row by y
    std::sort(data->rows.begin(), data->rows.end(), [](const Row::ptr &a, const Row::ptr &b)
              { return a->coord.y < b->coord.y; });
    data->maxIdxOffset = static_cast<int>(ceil(data->maxDis / data->rows[0]->h));
    data->rowHeight = data->rows[0]->h;

    printcheck_input();
    /*delete the map to free memory space*/
    // freeInputMapHash();
}

// void InOutput::freeInputMapHash()
// {
//     // release hash table memory
//     cellMap.clear();
//     cellMap.rehash(0);
// }

void InOutput::WriteOutput(const std::string &filepath)
{
    std::ofstream fout(filepath);
    if (!fout.is_open())
    {
        std::cerr << "Error: cannot open output file path\n";
        exit(EXIT_FAILURE);
    }
    long long disp_total = static_cast<long long>(ceil(data->totalDis));
    fout << "TotalDisplacement " << disp_total << "\n\n";
    fout << "MaxDisplacement " << ceil(data->final_maxDis) << "\n\n";
    fout << "NumCells " << data->numCells << "\n\n";

    for (auto &cell : data->cells)
    {
        fout << cell->name << " " << cell->coord_opt.x << " " << cell->coord_opt.y << "\n";
    }
    std::cout << "======== writeoutput is done ========\n";
}

/* printcheck */
void InOutput::printcheck_input()
{
    std::cout << "after parse check numCells | numBlockages | numRows " << data->cells.size() << " " << data->blockages.size() << " " << data->rows.size() << "\n";
    std::cout << "======== parse is done ========\n";
}