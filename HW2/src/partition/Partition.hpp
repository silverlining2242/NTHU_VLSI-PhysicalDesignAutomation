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

    /*initial paratitoin methods*/
    void initial_partition1(); // each cell assigned to the set
    void initial_partition2();
    void initial_partition_reg();

    /*net*/
    int update_isCut(Net *net);
    void update_oneNets(Net *net); // update isCut, isCritical, pair_numCells{,}
    void update_allNets(Input *input);
    void update_cellNets(Cell *cell);
    void calc_totalCutsize(Input *input);

    /*cell*/
    void update_allCellsGain(Input *input);

    /*sets*/
    // check area
    int check_addArea(Cell *add_cell, int set_no); // for initial_P
    int check_moveArea(Cell *tomove_cell);         // for get_baseCall check
    // change setno and emplace to sets[0/1]
    void CellAddToSet(Cell *cell, int setno); // for initial_p
    // bucket manage
    void updateGain_remove(Cell *cell);
    void updateGain_add(Cell *cell);

    /*FM */
    Cell *get_baseCell(int setno = 1);
    void moveCell(Cell *cell);        // in update_Gain
    int update_Gain(Cell *base_cell); // update gain after select the base_cell

    // if FM need to traverse all cells
    std::vector<Cell *> move_seq; // use to track if cell in FM need swap out
    void revert_move(Cell *cell);
    
    /*destructor*/
    ~Partition()
    {
    }

    /*printcheck*/
    void printcheck_totalCut();
    void printcheck_sets();
    void printcheck_InitArea(int missing);
};
