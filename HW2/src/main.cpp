#include <iostream>
#include <filesystem>
#include <string>
#include <vector>
#include "data/Input.hpp"
#include "data/Output.hpp"
#include "data/Set.hpp"
#include "db/Cell.hpp"
#include "db/Net.hpp"
#include "partition/Partition.hpp"
#include "timer.hpp"
// #define PRINT
int main(int argc, char *argv[])
{
    if (argc != 3)
    {
        std::cout << "Usage: ./hw2 <input_file> <output_file>" << std::endl;
        exit(-1);
    }
    std::string inputFile = argv[1];
    std::string outputFile = argv[2];

    Timer timer(3 * 60 - 30);
    /* 1. parse data*/
    Input data;
    data.parseInputFile(inputFile);
    std::cout << "after parse check numCells: " << data.cells.size() << "\n";

    Partition p(&data);
    /* 2. Initial placement: 1->2->reg. cell has setno, sets has setsCell (not insert to bucket yet)*/
    p.initial_partition1(); // cells updated all its setno, bucket and set update

    /* 3. Init all Cell Gain: cell has gain -> insert to the bucket */
    // before update_allCellsGain, we need the # of cells on two side in the connected nets of the cell (net->pair_numCells)
    p.update_allNets(&data); // update isCritical, isCut, net->pair_numCells
    p.update_allCellsGain(&data);

    /* 4. FM process */
    int G = 0;
    bool timeOkay = true;
    while (G >= 0 && timeOkay) // TODO:revert back + record MaxGain
    {

        Cell *base_cell = p.get_baseCell(1);
        if (timer.overTime()) //TODO: fix the timer (not use timer.hpp) and the overTime is not stop
        {
            timeOkay = false;
            break;
        }

        if (!base_cell)
            break;
        G += p.update_Gain(base_cell);
    }
    while (G >= 0 && timeOkay)
    {
        Cell *base_cell = p.get_baseCell(0);
        if (timer.overTime())
        {
            timeOkay = false;
            break;
        }

        if (!base_cell)
            break;
        G += p.update_Gain(base_cell);
    }

    /*to the end*/
    // int maxG = 0;
    // int curG = 0;
    // int maxIndex = -1;

    // while (true)
    // {
    //     Cell *base_cell = p.get_baseCell(1);
    //     if (!base_cell)
    //         base_cell = p.get_baseCell(0);
    //     if (!base_cell)
    //         break;
    //     curG += p.update_Gain(base_cell);
    //     // if G is negative
    //     p.move_seq.push_back(base_cell);
    //     if (curG > maxG)
    //     {
    //         maxG = curG;
    //         maxIndex = p.move_seq.size() - 1;
    //     }
    //     if (curG < 0)
    //         break;
    // }
    // for (int i = p.move_seq.size() - 1; i > maxIndex; --i)
    //     p.revert_move(p.move_seq[i]);

    /* 5. Get totalCut: add isCut's netWt */
    p.calc_totalCutsize(&data);

    /* 6. Write output*/
    Output output_obj(&p);
    output_obj.WriteOutput(outputFile);

    /*print check*/
#ifdef PRINT
    p.printcheck_totalCut();
    std::cout << "----------after-------------- FM\n";
    std::cout << "FM count being swap: " << count << "\n";
    long long setAsize = 0;
    long long setBsize = 0;
    for (auto &cell : data.cells)
    {
        if (cell->set_no)
            setBsize += cell->sizes[1];
        else
            setAsize += cell->sizes[0];
    }
    std::cout << "setA/B acc size: " << setAsize << ", " << setBsize << "\n";
    std::cout << "setA/B left size: " << data.die_w * data.die_h * data.utilize_A / 100 - setAsize << ", " << data.die_w * data.die_h * data.utilize_B / 100 - setBsize << "\n";

    data.printcheckInput();
    p.printcheck_sets();
#endif

    return 0;
}
