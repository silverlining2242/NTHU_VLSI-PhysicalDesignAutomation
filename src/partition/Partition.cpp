#include "Partition.hpp"
#include <vector>
#include <algorithm>

#define num_sets 2

void Partition::initial_partition()
{
    std::sort(input->cells.begin(), input->cells.end(),
              [](Cell *a, Cell *b)
              { return a->sizes[0] > b->sizes[0]; });
    int toggle = 0;
    for (auto it : input->cells)
    {
        it->set_no = toggle;
        toggle ^= 1;
    }
}
/*net*/
int Partition::update_isCut(Net *net)
{
    // int orval = 0, andval = 1;
    // // can be auto-vectorizecd by compiler, as no branching
    // for (auto cell : net->cells) // 1 1 1 -> or is 1 and is 1, 0 0 0 or=0 and = 0/ 0 1 0 or is 1 and is 0
    // {
    //     orval |= cell->set_no;
    //     andval &= cell->set_no;
    // }
    // int val = (orval != andval) ? 1 : 0;
    // net->iscut = val;
    // return val;
    return 0;
}

void Partition::update_allNets(Input *input)
{
    for (auto net : input->nets)
    {
        // net update: pair # cells <set0, set1>
        int len_cells = net->cells.size();
        int count = 0;
        for (auto cell : net->cells)
        {
            if (cell->set_no) // use set one to calc
                count += cell->set_no;
        }
        net->pair_numCells = {len_cells - count, count};
        // net update: isCut , is Critical
        if (count == 0 || count == len_cells)
        {
            net->iscut = 0;
            net->isCritical = 1;
        }
        else if (count == 1 || count == len_cells - 1)
        {
            net->iscut = 1;
            net->isCritical = 1;
        }
    }
}

void Partition::calc_totalCutsize(Input *input) // O(N*C)
{
    for (auto net : input->nets)
    {
        if (net->iscut)
            totalCutsize += net->netWt;
    }
}

/*cell*/

void Partition::update_allCellsGain(Input *input)
{
    for (auto cell : input->cells) // for all cells
    {
        for (auto net : cell->nets) // each net in all cells
        {
            // if net's set0 has one cell
            // F(n) = 1, then g(i)++
            if (net->pair_numCells.first == 1 && cell->set_no == 0) //*two way?
                cell->gain++;
            else if (net->pair_numCells.second == 1 && cell->set_no == 1)
                cell->gain++;
            // T(n) = 0, then g(i) --
            if (net->pair_numCells.second == 0 && cell->set_no == 0)
                cell->gain--;
            else if (net->pair_numCells.first == 0 && cell->set_no == 1)
                cell->gain--;
        }
    }
}

void Partition::update_setsCells()
{
    for (auto cell : input->cells)
    {
        for (int i = 0; i < num_sets; i++) // for each buckt
        {
            if (cell->set_no == i)
            {
                // push cell* to the set
                sets[i].setCells.emplace_back(cell);
                // update sets' pMax and maxGain
                if (cell->numNet > sets[i].pMax)
                    sets[i].pMax = cell->numNet;
                if (cell->gain > sets[i].maxGain)
                    sets[i].maxGain = cell->gain;
                // update set's accumulated area
                sets[i].setArea += cell->sizes[i];
                // maintain bucket
                if (!sets[i].bucketlist[cell->gain])
                {
                    sets[i].bucketlist[cell->gain] = new std::list<Cell *>();
                }
                sets[i].bucketlist[cell->gain]->push_front(cell);
            }
        }
    }
    // std::cout << sets[0].pMax << ' ' << sets[1].pMax << std::endl;
}
int Partition::check_setArea(Cell *tomove_cell)
{
    // check if move to the other set has space
    int add_area = tomove_cell->sizes[tomove_cell->set_no];
    return (sets[tomove_cell->set_no ^ 1].setArea + add_area <= sets[tomove_cell->set_no ^ 1].totalArea) ? 1 : 0;
    // get the base cell from the bucket
}

Cell *Partition::get_baseCell()
{
    Cell *base_cell;
    int bothPmax, big_setno = 0;
    if (sets[0].pMax >= sets[1].pMax)
    {
        bothPmax = sets[0].pMax;
        big_setno = 0;
    }
    else
    {
        bothPmax = sets[1].pMax;
        big_setno = 1;
    }
    for (int i = bothPmax; i >= -bothPmax; i--)
    {
        auto &set = sets[big_setno];
        auto list = set.bucketlist.find(i); // find() return unordermap pair key + value
        // check pair exist in bucketlist -> check list<cell*> exist -> check what the list point is not empty
        if (list != set.bucketlist.end() && list->second && !list->second->empty())
        {
            for (Cell *cell : *list->second)
            {
                if (check_setArea(cell))
                    return cell;
            }
            continue;
        }

        // Try the other set
        int alt_setno = big_setno ^ 1;
        auto &alt_set = sets[alt_setno];
        auto list_op = alt_set.bucketlist.find(i);

        if (list_op != alt_set.bucketlist.end() && list_op->second && !list_op->second->empty())
        {
            big_setno = alt_setno; // flip
            i++;                   // stay at same gain level
            continue;
        }
    }
    return nullptr;
}

void Partition::update_Gain(Cell *base_cell)
{
}

/*printcheck*/
void Partition::printcheck_P()
{
    std::cout << "---print the partition--- \n";
    std::cout << "  Total Cutsizes: " << totalCutsize << "\n";
}

void Partition::printcheck_sets()
{
    std::cout << "---- Set info ----\n";
    for (int i = 0; i < 2; i++)
    {
        // the cells*
        std::cout << "\n set no: " << sets[i].setNo << "\n";
        for (auto cell : sets[i].setCells)
        {
            std::cout << cell->name << ' ';
        }
        std::cout << "\n";
        // print the bucket
        std::cout << "pMax: " << sets[i].pMax << "\n";
        std::cout << "total Area/ set usedArea: " << sets[i].totalArea << ' ' << sets[i].setArea << "\n";
        std::cout << "Bucketlist:\n";

        for (int gain = sets[i].pMax; gain >= -sets[i].pMax; gain--)
        {
            auto it = sets[i].bucketlist.find(gain);
            if (it != sets[i].bucketlist.end() && it->second)
            {
                std::cout << "  gain = " << gain << " { ";
                for (auto cell : *(it->second))
                {
                    std::cout << cell->name << ' ';
                }
                std::cout << "}\n";
            }
            else
            {
                std::cout << "  gain = " << gain << " { }\n";
            }
        }
    }
}
