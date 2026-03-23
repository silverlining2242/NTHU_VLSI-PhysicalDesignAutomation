#include "Input.hpp"
#include <fstream>
#include <string>
#include <iostream>
#include <sstream>

void Input::parseInputFile(const std::string &filename)
{
    std::ifstream infile(filename); // infile a object= ifstream infile;  (it auto manage open and close)
    if (!infile.is_open())
    {
        std::cerr << "cannot open inputfile\n";
        exit(EXIT_FAILURE);
    }

    enum Section
    {
        CELLS,
        NETS,
        NONE
    } currentSection = NONE;

    std::string line;
    std::string currentTech;

    while (std::getline(infile, line))
    {
        std::istringstream iss(line); // i/ iiss
        std::string word;
        iss >> word;
        if (word == "NumTechs")
        {
            iss >> num_TotalTechs;
        }
        else if (word == "Tech")
        {
            int numLibs;
            iss >> currentTech >> numLibs;
        }
        else if (word == "LibCell")
        {
            std::string libName;
            int width, height;
            iss >> libName >> width >> height;
            if (currentTech == "TA")
            {
                libCellSizes[libName].first = {width, height};
            }
            else if (currentTech == "TB")
            {
                libCellSizes[libName].second = {width, height};
            }
        }
        else if (word == "DieSize")
        {
            iss >> die_w >> die_h;
        }
        else if (word == "DieA" || word == "DieB")
        {
            iss >> currentTech;
            if (word == "DieA")
                iss >> utilize_A;
            else
                iss >> utilize_B;
        }
        /*read cells info*/
        else if (word == "NumCells")
        {
            currentSection = CELLS;
            iss >> num_TotalCells;
        }
        else if (word == "Cell" && currentSection == CELLS)
        {
            std::string cellName, libName;
            iss >> cellName >> libName;
            auto [wA, hA] = libCellSizes[libName].first;  // TA
            auto [wB, hB] = libCellSizes[libName].second; // TB
            long long sizeA = wA * hA;
            long long sizeB = wB * hB;
            Cell *cell = new Cell(cellName, sizeA, sizeB);
            cells.push_back(cell);
            cellMap[cellName] = cell;
        }
        /*read nets info*/
        else if (word == "NumNets")
        {
            currentSection = NETS;
            iss >> num_TotalNets;
        }
        else if (word == "Net")
        {
            std::string name;
            int numCell, netWt;
            iss >> name >> numCell >> netWt;
            Net *net = new Net(name, numCell, netWt);

            for (int i = 0; i < numCell; i++)
            {
                std::getline(infile, line);
                std::stringstream cellss(line);
                std::string temp, cellName;
                cellss >> temp >> cellName;
                // Cell* cell = cellMap[cellName];
                Cell *cell = cellMap[cellName];
                net->cells.push_back(cell);
                cell->nets.push_back(net);
                cell->numNet++;
                //
                net->area_acc.first += cell->sizes[0];
                net->area_acc.second += cell->sizes[1];
                net->area_bound.first += cell->min_area;
                net->area_bound.second += cell->max_area;
            }

            nets.emplace_back(net);
        }
    }

    // store the # of nets for each cell

    for (int i = 0; i < num_TotalCells; i++)
    {
        cells[i]->numNet = cells[i]->nets.size();
    }
    /*delete the two map to free memory space*/
    freeInputMapHash();
}

void Input::freeInputMapHash()
{
    libCellSizes.clear();
    libCellSizes.rehash(0); // release hash table memory
    cellMap.clear();
    cellMap.rehash(0);
}

void Input::printcheckInput()
{
    std::cout << "Parsed " << cells.size() << " cells and " << nets.size() << " nets.\n\n";

    std::cout << "\n---- Cell info ----\n";
    for (auto c : cells)
    {
        std::cout << "Cell " << c->name
                  << ": sizeA=" << c->sizes[0]
                  << ", sizeB=" << c->sizes[1]
                  << ", numNets=" << c->numNet
                  << ", setNo=" << c->set_no
                  << ", gain=" << c->gain
                  << ", nets={ ";

        for (auto net : c->nets)
        {
            std::cout << net->name << " ";
        }
        std::cout << "}\n";
    }

    std::cout << "\n---- Net info ----\n";
    for (auto n : nets)
    {
        std::cout << "Net " << n->name
                  << ": numCells=" << n->cells.size()
                  << ": netWt=" << n->netWt
                  << ": iscut=" << n->iscut
                  << ": isCritical=" << n->isCritical
                  << ": pair=" << n->pair_numCells[0] << ' ' << n->pair_numCells[1]
                  << ", cells={ ";

        for (auto cell : n->cells)
        {
            std::cout << cell->name << '(' << cell->set_no << ')' << " ";
        }
        std::cout << "}\n";
    }

    std::cout << "\n---- Die info ----\n";
    std::cout << "  Die size: " << die_w << " x " << die_h << "\n";
    std::cout << "  DieA utilization: " << utilize_A << "\n";
    std::cout << "  DieB utilization: " << utilize_B << "\n";
    std::cout << "  Total cells: " << num_TotalCells << "\n";
    std::cout << "  Total nets: " << num_TotalNets << "\n";
    std::cout << "  Total techs: " << num_TotalTechs << "\n";
}

void Input::printcheckInput_cell()
{
    std::cout << "\n---- Cell info ----\n";
    for (auto c : cells)
    {
        std::cout << "Cell " << c->name
                  << ": sizeA=" << c->sizes[0]
                  << ", sizeB=" << c->sizes[1]
                  << ", numNets=" << c->numNet
                  << ", setNo=" << c->set_no
                  << ", gain=" << c->gain
                  << ", nets={ ";

        for (auto net : c->nets)
        {
            std::cout << net->name << " ";
        }
        std::cout << "}\n";
    }
}