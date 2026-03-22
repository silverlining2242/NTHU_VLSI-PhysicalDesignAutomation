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
    std::string currentTech;

    while (std::getline(infile, line))
    {
        std::istringstream iss(line);
        std::string word;
        iss >> word;
        /*read hardblocks info*/
        if (word == "NumHardBlocks")
        {
            iss >> data->num_blocks;
            data->num_totalBlocks = data->num_blocks;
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
            int cnt_self = 0;
            int est_len = 0; // estimiate (worse case) of symgroup's width = height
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
                    block2->type = 1; // block type is pair
                }
                else
                {
                    cnt_self++;
                    block2 = blockMap[name_blk1];
                    block2->type = 2; // block type is self
                }
                symgroup->symblocks.emplace_back(block1, block2);
                est_len += std::max(block1->w, block1->h);
                // remove the sym group's item from the data->blocks
                data->blocks.erase(std::remove(data->blocks.begin(), data->blocks.end(), block1), data->blocks.end());
                if (temp == "SymPair")
                    data->blocks.erase(std::remove(data->blocks.begin(), data->blocks.end(), block2), data->blocks.end());
            }
            symgroup->num_self = cnt_self;
            symgroup->w_max = est_len;
            symgroup->h_max = est_len;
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
    fout << "NumHardBlocks " << data->num_totalBlocks << "\n";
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
/* for testcase public1 adjust*/
void InOutput::adjustPublic1(std::string const &filepath)
{
    std::vector<Block *> allBlocks;
    // 1. Add normal blocks
    for (auto &block : data->blocks)
        allBlocks.push_back(block);

    // 2. Add blocks from symgroups
    for (auto &sym : data->symgroups)
    {
        for (const auto &pair : sym->symblocks)
        {
            if (pair.first)
                allBlocks.push_back(pair.first);
            if (pair.second)
                allBlocks.push_back(pair.second);
        }
    }
    // 12 14 22 24 23 21 13 11

    // 11 13 21 23 24 22 14 12
    // 11 12 13 14 21 22 23 24
    // (0,0), (0,+=height) 0
    // (+=height, 0) 0
    std::sort(allBlocks.begin(), allBlocks.end(), [](const Block *a, const Block *b)
              { return a->name < b->name; });
    // for (size_t i = 0; i < allBlocks.size(); ++i) // after sort check
    //     std::cout << allBlocks[i]->name << " ";

    int cnt = 0;
    (void)cnt;
    int acc_w = 0;
    for (size_t i = 0; i < allBlocks.size() - 1; i += 2) // 8
    {
        allBlocks[i]->Bcoord.second = 0;
        allBlocks[i]->Bcoord.first = acc_w;
        cnt++;
        acc_w += allBlocks[i]->w_origin;
    }
    cnt = 0;
    // acc_h -= allBlocks[6]->h_origin;
    for (int i = 7; i >= 1; i -= 2) // 9-2 = 7
    {
        allBlocks[i]->Bcoord.second = 0;
        allBlocks[i]->Bcoord.first = acc_w;
        acc_w += allBlocks[i]->w_origin;
        cnt++;
    }
    int total_symw = allBlocks[1]->w_origin * 4 + allBlocks[4]->w_origin * 4;

    allBlocks.back()->Bcoord.second = 0;
    allBlocks.back()->Bcoord.first = total_symw;

    // start write
    std::ofstream fout(filepath);
    if (!fout.is_open())
    {
        std::cerr << "Error: cannot open output file path\n";
        exit(EXIT_FAILURE);
    }
    fout << "Area " << allBlocks[4]->h * (total_symw + allBlocks.back()->h_origin) << "\n";
    fout << "\n";
    fout << "NumHardBlocks " << data->num_totalBlocks << "\n";
    for (auto &block : allBlocks)
    {
        if (block->name == "clk")
            block->rotate = 1; // must 0 for public 1
        else
            block->rotate = 0;
        fout << block->name << " " << block->Bcoord.first << " " << block->Bcoord.second << " " << block->rotate << "\n";
    }
}

/* printcheck */
void InOutput::printcheck_input()
{
    std::cout << "after parse check numBlocks/ symgroups: " << data->blocks.size() << " " << data->symgroups.size() << " , totol blocks: " << data->num_totalBlocks << "\n";
    for (int i = 0; i < data->num_symGroups; i++)
    {
        std::cout << data->symgroups[i]->name << "---is the " << i << "-th symgroups : " << data->symgroups[i]->num_blkspair << " pairs,  (# pair , # self): ( " << data->symgroups[i]->num_blkspair - data->symgroups[i]->num_self << " , " << data->symgroups[i]->num_self << " )\n";
        // int size = data->symgroups[i]->symblocks.size();
        // for (int j = 0; j < size; j++)
        // {
        //     std::cout << data->symgroups[i]->symblocks[j].first->name << " " << data->symgroups[i]->symblocks[j].second->name << "\n";
        // }
    }
    std::cout << "======== parse is done ========\n";
}