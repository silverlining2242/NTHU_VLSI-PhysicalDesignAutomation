#include "InOutput.hpp"
#include <fstream>
#include <iostream>
#include <string>
#include <sstream>
#include <cmath>
#include <algorithm>
inline std::string strip(std::string input, std::string chars = " \t\r\n")
{
    input.erase(0, input.find_first_not_of(chars));
    input.erase(input.find_last_not_of(chars) + 1);
    return input;
}

void InOutput::parseInputFile(const std::string &filename)
{
    std::ifstream infile(filename);
    if (!infile.is_open())
    {
        std::cerr << "cannot open inputfile\n";
        exit(EXIT_FAILURE);
    }

    std::string line;
    std::string currentTech;

    while (std::getline(infile, line))
    {
        //
        // line = strip(line);
        // if (line.empty())
        //     continue;
        //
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
            std::string blockName;
            int w, h;
            iss >> blockName >> w >> h;
            data->total_area += w * h;
            Block *block = new Block(blockName, w, h);
            data->blocks.push_back(block);
            blockMap[blockName] = block;
        }
        /*read symGroups info*/
        else if (word == "NumSymGroups")
        {
            iss >> data->num_symGroups;
        }
        else if (word == "SymGroup")
        {
            std::string nameSG;
            int numSG;
            iss >> nameSG >> numSG;
            SymGroup *symgroup = new SymGroup(nameSG, numSG);
            for (int i = 0; i < numSG; i++)
            {
                std::getline(infile, line);
                std::stringstream blockiss(line);
                std::string temp, name_blk1, name_blk2;
                blockiss >> temp;
                if (temp == "SymPair")
                    blockiss >> name_blk1 >> name_blk2; // temp = SymPair or SymSelf
                else if (temp == "SymSelf")
                    blockiss >> name_blk1;
                // get pointer from unordered_map
                Block *block1 = blockMap[name_blk1];
                Block *block2 = nullptr;
                if (temp == "SymPair")
                {
                    block2 = blockMap[name_blk2];
                    block2->type = 1;
                }
                else
                {
                    block2 = blockMap[name_blk1];
                    block2->type = 2;
                }
                symgroup->symblocks.emplace_back(block1, block2);
                // remove the sym group's item from the data->blocks
                data->blocks.erase(std::remove(data->blocks.begin(), data->blocks.end(), block1), data->blocks.end());
                if (temp == "SymPair")
                    data->blocks.erase(std::remove(data->blocks.begin(), data->blocks.end(), block2), data->blocks.end());
            }
                
            data->symgroups.push_back(symgroup);
        }
        // num_blocks update to only store the blocks not in symgroup
        data->num_blocks = data->blocks.size();
    }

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
    std::ofstream fout(filepath);
    if (!fout.is_open())
    {
        std::cerr << "Error: cannot open output file path\n";
        exit(EXIT_FAILURE);
    }

    fout << "Area " << data->calc_area << "\n";
    fout << "\n";
    fout << "NumHardBlocks " << data->num_blocks << "\n";
    for (auto &block : data->blocks)
    {
        fout << block->name << " " << block->Bcoord.first << " " << block->Bcoord.second << " " << block->rotate << "\n";
    }
    for (auto &symgroup : data->symgroups)
    {
        for (auto &block_pair : symgroup->symblocks)
        {
            fout << block_pair.first->name << " " << block_pair.first->Bcoord.first << " " << block_pair.first->Bcoord.second << " " << block_pair.first->rotate << "\n";
            if (block_pair.first != block_pair.second)
                fout << block_pair.second->name << " " << block_pair.second->Bcoord.first << " " << block_pair.second->Bcoord.second << " " << block_pair.second->rotate << "\n";
        }
    }
}

void InOutput::printcheck_input()
{
    std::cout << "after parse check numBlocks/ symgroups: " << data->blocks.size() << " " << data->symgroups.size() << "\n";
    for (int i = 0; i < data->num_symGroups; i++)
    {
        std::cout << data->symgroups[i]->name << "\n";
        int size = data->symgroups[i]->symblocks.size();
        int sympair = 0, symself = 0;
        for (int j = 0; j < size; j++)
        {
            std::cout << data->symgroups[i]->symblocks[j].first->name << " " << data->symgroups[i]->symblocks[j].second->name << "\n";
            if (data->symgroups[i]->symblocks[j].first == data->symgroups[i]->symblocks[j].second)
                symself++;
            else
                sympair++;
        }
        std::cout << "---above is the " << i << "-th symgroups : " << data->symgroups[i]->num_blkspair << "   (# pair , # self): ( " << sympair << ", " << symself << " )\n";
    }
}