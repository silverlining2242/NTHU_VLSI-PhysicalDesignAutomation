#include "Partition.hpp"
#include <vector>
#include <algorithm>
#include <random>

#define num_sets 2

void Partition::initial_partition()
{
    // 1. Shuffle cells for fairness
    std::random_device rd;
    std::mt19937 g(rd());
    std::shuffle(input->cells.begin(), input->cells.end(), g);

    std::vector<Cell *> temp; // unplaced cells

    // 2. Try direct placement based on area ratio
    for (auto cell : input->cells)
    {
        int a_fit = check_addArea(cell, 0);
        int b_fit = check_addArea(cell, 1);

        if (a_fit && b_fit)
        {
            // Prefer smaller relative size
            int prefer = (float(cell->sizes[0]) / sets[0].setArea <
                          float(cell->sizes[1]) / sets[1].setArea)
                             ? 0
                             : 1;
            CellAddToSet(cell, prefer);
        }
        else if (a_fit)
            CellAddToSet(cell, 0);
        else if (b_fit)
            CellAddToSet(cell, 1);
        else
            temp.push_back(cell); // deal with later
    }

    // 3. Try to place remaining cells by swapping
    for (auto cell : temp)
    {
        bool placed = false;

        for (int target = 0; target <= 1 && !placed; ++target)
        {
            for (int i = 0; i < sets[target].setCells.size(); ++i)
            {
                Cell *cand = sets[target].setCells[i];
                int gain_space = cand->sizes[target];
                int need_space = cell->sizes[target];

                if (gain_space >= need_space)
                {
                    int other = !target;
                    if (check_addArea(cand, other))
                    {
                        // swap
                        // sets[target].setArea -= cand->sizes[target]; //* change - to +
                        sets[target].setArea += cand->sizes[target];
                        sets[target].setCells.erase(sets[target].setCells.begin() + i);
                        cand->set_no = -1; // mark unplaced
                        CellAddToSet(cand, other);
                        CellAddToSet(cell, target);
                        placed = true;
                        break;
                    }
                }
            }
        }

        // 4. Fallback: force assign to least used
        if (!placed)
        {
            int fallback = (sets[0].setArea <= sets[1].setArea) ? 0 : 1;
            CellAddToSet(cell, fallback);
        }
    }

    // 5. Verify
    int missing = 0;
    for (auto cell : input->cells)
    {
        if (cell->set_no == -1)
            missing++;
    }
    std::cout << "missing " << missing << " cells.\n";
    // std::cout << temp.size() << "this is check missing size\n";
    std::cout << "set left space : " << sets[0].setArea << ' ' << sets[1].setArea << "\n";
    std::cout << "total left space: " << sets[0].totalArea << ' ' << sets[1].totalArea << "\n";
}
/*net*/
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
        else
        {
            net->iscut = 1;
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
        // bucket manage
        int setno = cell->set_no;
        if (!sets[setno].bucketlist[cell->gain])
        {
            sets[setno].bucketlist[cell->gain] = new std::list<Cell *>();
        }
        sets[setno].bucketlist[cell->gain]->push_front(cell);
    }

}

void Partition::CellAddToSet(Cell *cell, int setno) // after check area valid //void Partition::update_setsCells()
{
    // update cell's set.no
    cell->set_no = setno;
    // update sets' pMax and maxGain
    if (cell->numNet > sets[setno].pMax)
        sets[setno].pMax = cell->numNet;
    if (cell->gain > sets[setno].maxGain)
        sets[setno].maxGain = cell->gain;
    // update set's accumulated area -> **update while adding in init_part
    sets[setno].setArea -= cell->sizes[setno];
    // push toe sets cell
    sets[setno].setCells.emplace_back(cell); // push to the sets
    // if (!sets[setno].bucketlist[cell->gain])
    // {
    //     sets[setno].bucketlist[cell->gain] = new std::list<Cell *>();
    // }
    // sets[setno].bucketlist[cell->gain]->push_front(cell);
}

int Partition::check_addArea(Cell *add_cell, int set_no) // new add to "set_no"
{
    return (sets[set_no].setArea - add_cell->sizes[set_no] >= 0);
    // return (add_cell->sizes[set_no] + sets[set_no].setArea <= sets[set_no].totalArea);
}
int Partition::check_moveArea(Cell *tomove_cell)
{
    // check if move to the other set has space
    int add_area = tomove_cell->sizes[tomove_cell->set_no];
    return (sets[!tomove_cell->set_no].setArea + add_area <= sets[!tomove_cell->set_no].totalArea) ? 1 : 0;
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
                if (check_moveArea(cell))
                    return cell;
            }
            continue;
        }

        // Try the other set
        int alt_setno = !big_setno;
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
    std::vector<Net *> &nets = base_cell->nets;
    int F_setno = base_cell->set_no;
    int T_setno = !F_setno;
    /*actual move the cell and lock it*/
    base_cell->locked = 1;

    for (auto net : nets)
    {
        if (net->isCritical) // only check critical net
        {
            int F_n, T_n = 0;
            if (F_setno)
            {
                F_n = net->pair_numCells.second;
                T_n = net->pair_numCells.first;
            }
            else
            {
                F_n = net->pair_numCells.first;
                T_n = net->pair_numCells.second;
            }
            /*before move-> update gain */
            if (T_n == 0)
            {
                // increment gains of all free cells on n
                for (auto cell : net->cells)
                {
                    if (!cell->locked)
                    {
                        cell->gain++;
                        // update the bucket
                    }
                }
            }
            else if (T_n == 1)
            {
                // decrement gain of the only T cell on n, if it is free
                if (!net->cells[0]->locked)
                    net->cells[0]->gain--;
            }
            /*actually move the base_cell*/
            F_n--;
            T_n++;
            net->pair_numCells = {F_n, T_n};
            base_cell->set_no = !base_cell->set_no;

            /*after move-> update gain */
            if (F_n == 0)
            {
                // decrement gains of all free cells on n
                // if (!net->cells)
            }
            else if (F_n == 1)
            {
                // increment gain of the only F cell on n, if it is free
            }
        }
    }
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
