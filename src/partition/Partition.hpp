#pragma once
#include "../data/Input.hpp"
#include "../data/Set.hpp"
#include "../data/Output.hpp"
#include <vector>

class Partition
{
    Input *input;          // use pointer to get the all data
    std::vector<Set> sets; // create the sets inside the p class

public:
    // std::vector<Set> sets;
    int totalCutsize;
    // func

    Partition(Input *input) : input(input)
    {
        sets.resize(2);
        for (int i = 0; i < 2; i++)
            sets[i].setNo = i;
    }

    void initial_partition(); // each cell assigned to the set

    /*net*/
    int update_isCut(Net *net);
    void update_allNets(Input *input); // update isCritical and <pair>

    void calc_totalCutsize(Input *input);
    /*cell*/
    void update_allCellsGain(Input *input);

    /*sets*/
    void update_setsCells();

    /*destructor*/
    ~Partition()
    {

    }

    // 
    int get_maxGainCell();
    int get_maxGainValue();

    bool check_setArea();

    void printcheck_P();
    void printcheck_sets();
};
