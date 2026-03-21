#include "Partition.hpp"
#include <vector>
#include <algorithm>
#include <random>
#include <cassert>
#include <iomanip> // <-- required for setprecision

#define num_sets 2

void Partition::initial_partition1()
{
    // 1. Sort nets by descending net weight
    std::sort(input->nets.begin(), input->nets.end(), [](Net *a, Net *b)
              { return a->netWt > b->netWt; });

    // 2. Try to assign all unplaced cells of each net together
    for (auto net : input->nets)
    {
        std::vector<Cell *> unplaced;
        for (auto cell : net->cells)
        {
            if (cell->set_no == -1) //*avoid duplicate as 2 nd net can connect the same net as net 1
                unplaced.push_back(cell);
        }

        if (unplaced.empty())
            continue;

        long long area0 = 0, area1 = 0;
        for (auto cell : unplaced)
        {
            area0 += cell->sizes[0];
            area1 += cell->sizes[1];
        }

        int target = -1;
        if (sets[0].setArea >= area0)
            target = 0;
        else if (sets[1].setArea >= area1)
            target = 1;

        if (target != -1)
        {
            for (auto cell : unplaced)
                CellAddToSet(cell, target);
        }
        else
        {
            // no room to place in group together — leave to 3.
        }
    }

    // 3. Assign remaining unassigned cells one by one
    for (auto cell : input->cells)
    {
        if (cell->set_no != -1)
            continue;

        int a_fit = check_addArea(cell, 0);
        int b_fit = check_addArea(cell, 1);

        if (a_fit && b_fit)
        {
            int prefer = (double(cell->sizes[0]) / double(sets[0].setArea) < double(cell->sizes[1]) / double(sets[1].setArea)) ? 0 : 1;
            CellAddToSet(cell, prefer);
        }
        else if (a_fit)
            CellAddToSet(cell, 0);
        else if (b_fit)
            CellAddToSet(cell, 1);
        else
        {
            // std::cerr << "[ERROR] Could not place cell " << cell->name << "\n";
        }
    }

    // 4. Verify
    int missing = 0;
    for (auto cell : input->cells)
    {
        if (cell->set_no == -1)
            ++missing;
    }

    if (missing)
    {
        std::cout << "[init_1 fail -> Undo init_1 -> use init_2 ]\n";

        // Reset everything
        for (auto cell : input->cells)
        {
            cell->set_no = -1;
        }
        sets[0].setCells.clear();
        sets[1].setCells.clear();
        sets[0].setArea = sets[0].totalArea;
        sets[1].setArea = sets[1].totalArea;
        // call the other
        initial_partition2();
    }
    printcheck_InitArea(missing);
}
bool compare(Cell *a, Cell *b) // for partition2
{
    if (a->maxNetWt != b->maxNetWt)
        return a->maxNetWt > b->maxNetWt;
    return a->gain_area < b->gain_area; // gain smaller means it should stay at set 0
}
void Partition::initial_partition2()
{
    /*consider cell->wT*/
    for (auto cell : input->cells)
    {
        for (auto net : cell->nets)
        {
            if (net->netWt > cell->maxNetWt)
                cell->maxNetWt = net->netWt;
        }
    }
    std::sort(input->cells.begin(), input->cells.end(), compare);
    std::vector<Cell *> temp; // unplaced cells

    for (auto cell : input->cells)
    {
        int a_fit = check_addArea(cell, 0);
        int b_fit = check_addArea(cell, 1);
        // don't consider the relative area, as need to stay (if not meet then call regular)
        if (a_fit)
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
        // unplaced cell -> check set 0 then set 1, inside each set cell , if removal the set create space than the added space -> then remove it

        for (int target = 0; target <= 1 && !placed; ++target) // check the sets first
        {
            /**/
            auto &cellList = sets[target].setCells;                      // as we need to remove it so create one outside
            for (auto it = cellList.begin(); it != cellList.end(); ++it) // it is the set's cand to be removed
            {
                Cell *cand = *it;
                double gain_space = cand->sizes[target];
                double need_space = cell->sizes[target];

                if (gain_space >= need_space && check_addArea(cand, !target))
                {
                    // remove cand
                    sets[target].setArea += cand->sizes[target];
                    cellList.erase(it);
                    cand->set_no = -1;
                    // add cand to the other
                    CellAddToSet(cand, !target);
                    // add the unplaced cell
                    CellAddToSet(cell, target);
                    placed = true;
                    break;
                }
            }
        }
    }
    // after done

    // 5. Verify
    int missing = 0;
    for (auto cell : input->cells)
    {
        if (cell->set_no == -1)
            missing++;
    }
    // check if missing use the regu
    if (missing)
    {
        std::cout << "[init_2 fail -> Undo init_2 -> use init_reg ]\n";

        // Reset everything
        for (auto cell : input->cells)
        {
            cell->set_no = -1;
        }
        sets[0].setCells.clear();
        sets[1].setCells.clear();
        sets[0].setArea = sets[0].totalArea;
        sets[1].setArea = sets[1].totalArea;
        // call the other
        initial_partition_reg();
    }

    printcheck_InitArea(missing);
}

void Partition::initial_partition_reg()
{
    // Shuffle cells for fairness and only consider the favorable area
    int seed = 0;
    std::shuffle(input->cells.begin(), input->cells.end(), std::default_random_engine(seed));

    std::vector<Cell *> temp; // unplaced cells

    for (auto cell : input->cells)
    {
        int a_fit = check_addArea(cell, 0);
        int b_fit = check_addArea(cell, 1);

        if (a_fit && b_fit) // Prefer smaller relative size of the set
        {
            int prefer = (double(cell->sizes[0]) / sets[0].setArea < double(cell->sizes[1]) / sets[1].setArea) ? 0 : 1;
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
        // unplaced cell -> check set 0 then set 1, inside each set cell , if removal the set create space than the added space -> then remove it

        for (int target = 0; target <= 1 && !placed; ++target) // check the sets first
        {
            /**/
            auto &cellList = sets[target].setCells;                      // as we need to remove it so create one outside
            for (auto it = cellList.begin(); it != cellList.end(); ++it) // it is the set's cand to be removed
            {
                Cell *cand = *it;
                double gain_space = cand->sizes[target];
                double need_space = cell->sizes[target];

                if (gain_space >= need_space && check_addArea(cand, !target))
                {
                    // remove cand
                    sets[target].setArea += cand->sizes[target];
                    cellList.erase(it);
                    cand->set_no = -1;
                    // add cand to the other
                    CellAddToSet(cand, !target);
                    // add the unplaced cell
                    CellAddToSet(cell, target);
                    placed = true;
                    break;
                }
            }
        }
    }
    // after done

    // 5. Verify
    int missing = 0;
    for (auto cell : input->cells)
    {
        if (cell->set_no == -1)
            missing++;
    }
    printcheck_InitArea(missing);
}

/*net*/
void Partition::update_allNets(Input *input) // for all net
{
    for (auto net : input->nets) // *net
    {
        update_oneNets(net);
    }
}
void Partition::update_cellNets(Cell *cell) // for the nets in one cell
{
    for (auto net : cell->nets) // *net
    {
        update_oneNets(net);
    }
}

void Partition::update_oneNets(Net *net)
{
    int len_cells = net->cells.size();
    int count = 0;
    for (auto cell : net->cells)
    {
        if (cell->set_no) // use set one to calc
            count += cell->set_no;
    }
    // net->pair_numCells = {len_cells - count, count};
    net->pair_numCells[0] = len_cells - count;
    net->pair_numCells[1] = count;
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
void Partition::calc_totalCutsize(Input *input)
{
    for (auto net : input->nets)
    {
        if (net->iscut)
            totalCutsize += net->netWt;
    }
}

/*cell*/
void Partition::CellAddToSet(Cell *cell, int setno) // only used for initial
{
    // update cell's set.no
    cell->set_no = setno;
    // update set's accumulated area -> **update while adding in init_part
    sets[setno].setArea -= cell->sizes[setno];
    // push to sets cell
    sets[setno].setCells.emplace(cell);
    // not yet to bucket
}

int Partition::check_addArea(Cell *add_cell, int set_no) // if add to set_no has space
{
    return (sets[set_no].setArea - add_cell->sizes[set_no] >= 0);
}

void Partition::update_allCellsGain(Input *input) // only call once in after initP
{
    for (auto cell : input->cells) // for all cells
    {
        int setno = cell->set_no;
        assert(setno == 0 || setno == 1);

        for (auto net : cell->nets) // each net in all cells
        {

            int F_n = (setno) ? net->pair_numCells[1] : net->pair_numCells[0];
            int T_n = (setno) ? net->pair_numCells[0] : net->pair_numCells[1];
            if (F_n == 1)
                cell->gain += net->netWt;
            if (T_n == 0)
                cell->gain -= net->netWt;
        }
        // use the map, not unordermap , no need to update pMax, maxGain, minGain
        // bucket manage
        sets[setno].bucketlist[cell->gain].push_front(cell);
        cell->it_c = sets[setno].bucketlist[cell->gain].begin();
    }
}
int Partition::check_moveArea(Cell *tomove_cell) // if move to the other side has space
{
    int to = !tomove_cell->set_no;
    return sets[to].setArea - tomove_cell->sizes[to] >= 0;
}

Cell *Partition::get_baseCell(int setno)
{
    Cell *base_cell = nullptr;
    auto &bucklist = sets[setno].bucketlist;
    for (auto it = bucklist.rbegin(); it != bucklist.rend(); ++it)
    {
        for (Cell *cell : it->second)
        {
            if(cell->locked)
            std::cout <<"cell should not in bucket \n"; //TODO-fix: basecell lock should be deleted in bucket
            if (!cell->locked && check_moveArea(cell))
            {
                base_cell = cell;
                break;
            }
        }
        if (base_cell)
            break;
    }
    return base_cell;
}

int Partition::update_Gain(Cell *base_cell)
{
    updateGain_remove(base_cell); //TODO-fix
    std::vector<Net *> &nets = base_cell->nets; // cell's nets
    int F_setno = base_cell->set_no;
    int T_setno = !F_setno;
    /*actual move the cell and lock it*/
    base_cell->locked = 1;

    for (auto net : nets)
    {
        if (net->isCritical) // only check critical net
        {
            // get the F_n, T_n
            int F_n, T_n = 0;
            if (F_setno)
            {
                F_n = net->pair_numCells[1];
                T_n = net->pair_numCells[0];
            }
            else
            {
                F_n = net->pair_numCells[0];
                T_n = net->pair_numCells[1];
            }
            /*before move-> update gain */
            if (T_n == 0)
            {
                // increment gains of all free cells on n
                for (auto cell : net->cells)
                {
                    if (!cell->locked)
                    {
                        updateGain_remove(cell);
                        cell->gain += net->netWt;
                        updateGain_add(cell);
                    }
                }
            }
            else if (T_n == 1)
            {
                // decrement gain of the only T cell on n, if it is free
                for (auto cell : net->cells)
                {
                    if (cell->set_no == T_setno && !cell->locked)
                    {
                        updateGain_remove(cell);
                        cell->gain -= net->netWt;
                        updateGain_add(cell);
                    }
                }
            }
            /*actually move the base_cell*/
            F_n--;
            T_n++;
            // update the net info:  area_arcc, area_bound
            if (!F_setno)
            {
                net->pair_numCells[0]--;
                net->pair_numCells[1]++;
                net->area_acc.first -= base_cell->sizes[0];
                net->area_acc.second += base_cell->sizes[1];
                net->area_bound.first -= base_cell->min_area;
                net->area_bound.second += base_cell->max_area;
            }
            else
            {
                net->pair_numCells[0]++;
                net->pair_numCells[1]--;
                net->area_acc.second -= base_cell->sizes[1];
                net->area_acc.first += base_cell->sizes[0];
                net->area_bound.second -= base_cell->min_area;
                net->area_bound.first += base_cell->max_area;
            }
            // net update: pair # cells <set0, set1>
            moveCell(base_cell);
            update_cellNets(base_cell); // update critical, iscut

            // base_cell->set_no = !base_cell->set_no;
            /*after move-> update gain */
            if (F_n == 0)
            {
                // decrement gains of all free cells on n
                for (auto cell : net->cells)
                {
                    if (!cell->locked)
                    {
                        updateGain_remove(cell);
                        cell->gain -= net->netWt;
                        updateGain_add(cell);
                    }
                }
            }
            else if (F_n == 1)
            {
                // increment gain of the only F cell on n, if it is free
                for (auto cell : net->cells)
                {
                    if (cell->set_no == F_setno && !cell->locked)
                    {
                        updateGain_remove(cell);
                        cell->gain += net->netWt;
                        updateGain_add(cell);
                    }
                }
            }
        }
    }
    return base_cell->gain;
}

void Partition::updateGain_remove(Cell *cell)
{
    // if (cell->it_c_valid)
    {
        auto &b_list = sets[cell->set_no].bucketlist[cell->gain];
        auto it = std::find(b_list.begin(), b_list.end(), cell);
        // if (it == b_list.end())
        //     std::cout << "not found " << cell->name << "\n";
        assert(it != b_list.end());
        assert(it == cell->it_c);
        b_list.erase(cell->it_c);
        cell->it_c = {};
        // cell->it_c_valid = false;
    }
}
void Partition::updateGain_add(Cell *cell)
{
    auto &b_list = sets[cell->set_no].bucketlist[cell->gain]; //**opt */
    b_list.push_front(cell);
    cell->it_c = b_list.begin();
}

void Partition::moveCell(Cell *cell) // move to the other side(disappear)
{
    // remove cell
    // updateGain_remove(cell);
    sets[cell->set_no].setCells.erase(cell);
    sets[cell->set_no].setArea += cell->sizes[cell->set_no];

    // cell infp(don't care)
    cell->gain_area = cell->sizes[!cell->set_no] - cell->sizes[cell->set_no];

    // Update set_no
    cell->set_no = !cell->set_no;

    // add cell
    // updateGain_add(cell); // (fix)TODO:  after adding if (cell->it_c_valid) in updateGain_remove
    sets[cell->set_no].setArea -= cell->sizes[cell->set_no];
    sets[cell->set_no].setCells.emplace(cell);
}
void Partition::revert_move(Cell *cell)
{
    sets[cell->set_no].setCells.erase(cell);
    sets[cell->set_no].setArea += cell->sizes[cell->set_no];

    // Update set_no
    cell->set_no = !cell->set_no;
    sets[cell->set_no].setArea -= cell->sizes[cell->set_no];
    sets[cell->set_no].setCells.emplace(cell);
}
/*printcheck*/
void Partition::printcheck_totalCut()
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
        // std::cout << "pMax: " << sets[i].pMax << "\n";
        std::cout << "total Area/ set usedArea: " << sets[i].totalArea << ' ' << sets[i].setArea << "\n";
        std::cout << "utilize left %: " << double(sets[i].setArea) / double(sets[i].totalArea) << "\n";
        std::cout << "Bucketlist:\n";
        // need rewrite the bucketlist version in map not unordered map
    }
}

void Partition::printcheck_InitArea(int missing)
{
    std::cout << "[!!missing ]" << missing << " cells\n";
    std::cout << "setA/B total space: " << sets[0].totalArea << ' ' << sets[1].totalArea << "\n";
    std::cout << "setA/B left size: " << sets[0].setArea << ", " << sets[1].setArea << "\n";
    std::cout << std::fixed << std::setprecision(6);
    std::cout << "setA/B left space ratio: "
              << (static_cast<double>(sets[0].setArea) / sets[0].totalArea * 100.0) << "%, "
              << (static_cast<double>(sets[1].setArea) / sets[1].totalArea * 100.0) << "%\n";
}