#include "InOutput.hpp"
#include <fstream>
#include <iostream>
#include <string>
#include <sstream>
#include <cmath>

void InOutput::parseInputFile(const std::string &filename)
{
    std::ifstream infile(filename); // infile a object= ifstream infile;  (it auto manage open and close)
    if (!infile.is_open())
    {
        std::cerr << "cannot open inputfile\n";
        exit(EXIT_FAILURE);
    }

    std::string line;
    std::string currentTech;

    while (std::getline(infile, line))
    {
        std::istringstream iss(line); // i/ iiss
        std::string word;
        iss >> word;
        /*read hardblocks info*/
        if (word == "NumHardBlocks")
        {
            iss >> data->num_blocks;
        }

        else if (word == "HardBlock")
        {
            std::string blockName, libName;
            int w, h;
            iss >> blockName >> w >> h;
            data->total_area += w * h;
            Block *block = new Block(blockName, 1, w, h);
            data->blocks.push_back(block);
            blockMap[blockName] = block;
        }
        else if (word == "NumPads")
        {
            iss >> data->num_pads;
        }
        /*read pads info: treat as block! use w, h to input x, y*/
        else if (word == "Pad")
        {
            std::string padName, libName;
            int x, y;
            iss >> padName >> x >> y;
            Block *pad = new Block(padName, 0, x, y);
            data->pads.push_back(pad);
            blockMap[padName] = pad;
        }
        /*read nets info*/
        else if (word == "NumNets")
        {
            iss >> data->num_nets;
        }
        else if (word == "Net")
        {
            std::string Nname;
            int numPins;
            iss >> Nname >> numPins;
            Net *net = new Net(Nname, numPins);

            for (int i = 0; i < numPins; i++)
            {
                std::getline(infile, line);
                std::stringstream blockiss(line);
                std::string temp, h_pName; // temp = Pin
                blockiss >> temp >> h_pName;
                // get pointer from unordered_map
                //  block = pad or hblock
                Block *block = blockMap[h_pName];
                net->blocks.push_back(block);
                block->nets.push_back(net);
                block->numNet++;
            }

            data->nets.emplace_back(net);
        }
    }
    // get the len
    data->len_area = floor(sqrt(data->total_area * (1 + data->deadRatio)));
    // static_cast<long long>(std::sqrt(data->total_area * (1 + data->deadRatio)));

    /*delete the map to free memory space*/
    freeInputMapHash();
}

void InOutput::freeInputMapHash()
{
    // release hash table memory
    blockMap.clear();
    blockMap.rehash(0);
}

void InOutput::WriteOutput(const std::string &filepath)
{
    long long totalWL = data->total_wirelen;

    std::ofstream fout(filepath);
    if (!fout.is_open())
    {
        std::cerr << "Error: cannot open output file path\n";
        exit(EXIT_FAILURE);
    }

    fout << "Wirelength " << totalWL << "\n";
    fout << "\n";
    fout << "NumHardBlocks " << data->num_blocks << "\n";
    for (auto &block : data->blocks)
    {
        fout << block->name << " " << block->Bcoord.first << " " << block->Bcoord.second << " " << block->rotate << "\n";
    }
}

void InOutput::printcheck_input()
{
    std::cout << "after parse check numHBlocks/ pads/ nets/ dead ratio: " << data->blocks.size() << " " << data->pads.size() << " " << data->nets.size() << " " << data->deadRatio << "\n";
    std::cout << "total area/ len area: " << data->total_area << " " << data->len_area << "\n";
}