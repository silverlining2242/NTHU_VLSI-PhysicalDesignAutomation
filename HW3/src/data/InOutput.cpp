#include "InOutput.hpp"
#include <algorithm>
#include <fstream>
#include <iostream>
#include <sstream>
#include <cmath>
#include <unordered_map>

inline std::string strip(std::string input, std::string chars = " \t\r\n")
{
    input.erase(0, input.find_first_not_of(chars));
    input.erase(input.find_last_not_of(chars) + 1);
    return input;
}

std::unordered_map<std::string, Pin *> pinMap;

void Parser::readInput(const std::string &filepath)
{
    std::ifstream infile(filepath); // infile a object= ifstream infile;  (it auto manage open and close)
    if (!infile.is_open())
    {
        std::cerr << "[Error] Cannot open \"" << filepath << "\".\n";
        exit(EXIT_FAILURE);
    }

    std::string line;
    while (std::getline(infile, line))
    {
        // eliminate redundant row
        line = strip(line);
        if (line.empty())
            continue;
        // start parsing
        std::istringstream iss(line);
        std::string word;
        iss >> word;
        if (word == "NumHardBlocks")
        {
            iss >> input->num_blocks;
            input->blocks.reserve(input->num_blocks); // for optimize
        }
        else if (word == "HardBlock")
        {
            std::string name;
            int width = 0, height = 0;
            iss >> name >> width >> height;
            Block *block = new Block(name, width, height);
            input->total_area += block->width * block->height;
            input->blocks.emplace_back(block);
            pinMap.emplace(name, block->pin);
        }
        else if (word == "NumPads")
        {
            iss >> input->num_nets;
            input->fixedPins.reserve(input->num_nets);
        }
        else if (word == "Pad")
        {
            std::string name;
            int x = 0, y = 0;
            iss >> name >> x >> y;
            Pin *pin = new Pin(name, x, y);
            input->fixedPins.emplace_back(pin);
            pinMap.emplace(name, pin);
        }
        else if (word == "NumNets")
        {
            iss >> input->num_nets;
            input->nets.reserve(input->num_nets);
        }
        else if (word == "Net")
        {
            std::string name;
            int numPins;
            iss >> name >> numPins;
            Net *net = new Net(name, numPins);
            //
            for (int i = 0; i < numPins; i++)
            {
                std::getline(infile, line);
                std::stringstream blockiss(line);
                std::string temp, pName; // temp = Pin
                blockiss >> temp >> pName;
                Pin *pin = pinMap[pName];
                net->pins.push_back(pin);
            }
            input->nets.emplace_back(net);
        }
        else
            return;
        // calc len_area
        input->len_area = sqrt(input->total_area * (1 + input->deadRatio));
    }
}

void Parser::writeOutput(const std::string &filepath)
{
    std::ofstream fout(filepath);
    if (!fout.is_open())
    {
        std::cerr << "Error: cannot open output file path\n";
        exit(EXIT_FAILURE);
    }

    fout << "Wirelength " << input->WL_final << "\n";
    fout << "\n";
    fout << "NumHardBlocks " << input->blocks.size() << "\n";
    for (auto &block : input->blocks)
    {
        fout << block->name << " " << block->x << " " << block->y << " " << block->isRotated << "\n";
    }
}
//
void Parser::printcheck_input()
{
    std::cout << "------ DESIGN INFORMATION -------\n"
              << "#block:               " << input->blocks.size() << "\n"
              << "#fixed-pin:               " << input->fixedPins.size() << "\n"
              << "#net:                     " << input->nets.size() << "\n"
              << "Deadspace ratio:          " << input->deadRatio << "\n"
              << "Floorplan width(height):  " << input->len_area << "\n"
              << "\n";
}