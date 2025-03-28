#pragma once
#include "../data/Input.hpp"
#include "../data/Set.hpp"
#include <vector>

class Partition
{
    Input *input; // use pointer to get the all data

public:
    std::vector<Set> sets; // create the sets inside the p class
    int totalCutsize;
    int curr_setsMaxGain;
    // func

    Partition(Input *input) : input(input)
    {
        totalCutsize = curr_setsMaxGain = 0;
        // sets.resize(2);
        for (int i = 0; i < 2; i++)
            //     sets[i].setNo = i;
            sets.emplace_back(input, i);

        sets[0].totalArea = input->die_h * input->die_w * input->utilize_A / 100;
        sets[1].totalArea = input->die_h * input->die_w * input->utilize_B / 100;

        sets[0].setArea = sets[0].totalArea;
        sets[1].setArea = sets[1].totalArea;
    }

    void initial_partition(); // each cell assigned to the set

    /*net*/
    int update_isCut(Net *net);
    void update_allNets(Input *input); // update isCritical and <pair>

    void calc_totalCutsize(Input *input);
    /*cell*/
    void update_allCellsGain(Input *input);

    /*sets*/
    // void update_setsCells();

    /*partition operate*/
    void CellAddToSet(Cell *cell, int setno);
    int check_addArea(Cell *add_cell, int set_no);
    int check_moveArea(Cell *tomove_cell);
    Cell *get_baseCell();

    void update_Gain(Cell *base_cell); // update gain after select the base_cell

    /*destructor*/
    ~Partition()
    {
    }

    /*printcheck*/

    void printcheck_P();
    void printcheck_sets();
};
