#include <iostream>
#include <string>
#include <vector>
#include "data/Input.hpp"
#include "data/Set.hpp"
#include "db/Cell.hpp"
#include "db/Net.hpp"
#include "partition/Partition.hpp"

int main(int argc, char *argv[])
{
    if (argc != 3)
    {
        std::cout << "Usage: ./hw2 <input_file> <output_file>" << std::endl;
        exit(-1);
    }
    std::string inputFile = argv[1];
    std::string outputFile = argv[2];
    // init input with cells , nets vector
    Input data;
    data.parseInputFile(inputFile);

    // 1. init partition, and init sets

    Partition p(&data);
    p.initial_partition(); // cells updated all its setno

    // 2. after init partition
    // update net's iscritical, iscut,  <pair> <no.cell in set0, no.cell in set1>
    p.update_allNets(&data);

    // 3. init gain
    // update all cells's gain
    p.update_allCellsGain(&data);

    // with gain, put cell in sets, and update set's bucket
    p.update_setsCells();

    // 4. get the base cell (also check area size)
    Cell *base_cell = p.get_baseCell();
    std::cout << base_cell->name << "<-base cell\n";
    // 5. update_gain
    


    // 3.final get the total cut
    p.calc_totalCutsize(&data);

    data.printcheckInput();
    p.printcheck_sets();
    p.printcheck_P();
    int G = 0;
    // while (>=)
    // {
    // p.get_maxGainCell() from the sets vector [0] [1], find the biggest gain of cell
    // p.checkArea(set) check if meet requirment
    // p.get_maxGainValue(); -> to accumulated the G
    // G += get_maxGainValue();

    // p.move_maxGainCell() move from one set to another

    // p.update_Gain on both sets
    // }
    //

    return 0;
}
