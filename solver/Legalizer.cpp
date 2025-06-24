#include "Legalizer.hpp"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <limits>
#include <stack>
#include <vector>
#include <cassert>
#include <climits>
#include <cfloat>

int Legalizer::getSubRowIdx(const Row *row, const Cell *cell) const
{
    const std::vector<Row::ptr> &subRows = row->subRows;
    // .first: bestSubIdx  .second: minDisp
    std::pair<int, double> best = {-1, DBL_MAX};
    for (size_t i = 0; i < subRows.size(); ++i)
    {
        if (!subRows[i]->hasLeftSpace(cell->w))
            continue;
        // adjust disp if cell is outsite the subrow
        double disp = 0;
        if (cell->coord.x < subRows[i]->minX)
            disp = subRows[i]->minX - cell->coord.x;
        else if (cell->coord.x + cell->w > subRows[i]->maxX)
            disp = cell->coord.x + cell->w - subRows[i]->maxX;
        if (disp < best.second)
            best = {static_cast<int>(i), disp};
    }
    return best.first;
}

void Legalizer::divide2()
{
    std::sort(data->blockages.begin(), data->blockages.end(), [](const Blockage::ptr &a, const Blockage::ptr &b)
              { return a->coord.x < b->coord.x; });
    rowGrid.resize(data->rows.size());

    for (size_t i = 0; i < data->rows.size(); ++i) // unique y, have already sort coord.y in parser
        rowGrid[i].emplace_back(data->rows[i]);

    for (const auto &blk : data->blockages)
    {
        for (size_t i = 0; i < data->rows.size(); ++i)
        {
            // 1. check vertical overlap
            if (data->rows[i]->coord.y + data->rows[i]->h <= blk->coord.y || (blk->coord.y + blk->h) <= data->rows[i]->coord.y)
                continue;

            int onLeftOfBlk = data->rows[i]->getSiteX(blk->coord.x, std::floor);
            int onRightofBlk = data->rows[i]->getSiteX((blk->coord.x + blk->w), std::ceil);

            // 2. check horizontal overlap
            for (auto it = rowGrid[i].begin(); it != rowGrid[i].end();)
            // for (size_t j = 0; j < rowGrid[i].size(); ++j)
            {
                // 2-1. horizontal not overlap
                if ((*it)->maxX <= onLeftOfBlk || onRightofBlk <= (*it)->minX)
                {
                    ++it;
                    continue;
                }
                // 2-2. row_x < blk_x
                if ((*it)->minX < onLeftOfBlk)
                {
                    // 2-2-1. row_x_max < blk_x_max -> divide one to two
                    if (onRightofBlk < (*it)->maxX)
                    {
                        it = rowGrid[i].emplace(it, new Row((*it)->minX, onLeftOfBlk, (*it)->siteW, (*it)->coord.y)); // return value is at the newly inserted one
                        ++it;
                        (*it)->updateRow(onRightofBlk, (*it)->maxX);
                    }
                    else // 2-1-2. row_x_max > blk_x_max -> trim end
                        (*it)->updateRow((*it)->minX, onLeftOfBlk);
                }
                else // 2-3. row_x between blk_x_min and blk_x_max -> trim front
                {
                    if (onRightofBlk < (*it)->maxX)
                        (*it)->updateRow(onRightofBlk, (*it)->maxX);
                    else // complete inside the block
                    {
                        // (*it)->updateRow((*it)->minX, (*it)->minX); // set width = 0
                        it = rowGrid[i].erase(it);
                        --it;
                    }
                }
                ++it; // to next iteration
            }
        }
    }
}

void Legalizer::divideRow()
{
    std::sort(data->blockages.begin(), data->blockages.end(), [](const Blockage::ptr &a, const Blockage::ptr &b)
              { return a->coord.x < b->coord.x; });

    for (const auto &blk : data->blockages)
    {
        for (Row::ptr &row : data->rows)
        {
            // 1. check vertical overlap
            if (row->coord.y + row->h <= blk->coord.y || (blk->coord.y + blk->h) <= row->coord.y)
                continue;

            int alignBlk_onL = row->getSiteX(blk->coord.x, std::floor);
            int alignBlk_onR = row->getSiteX((blk->coord.x + blk->w), std::ceil);
            std::vector<Row::ptr> &subRows = row->subRows;
            // 2. check horizontal overlap
            for (auto it = subRows.begin(); it != subRows.end();)
            {
                // 2-1. horizontal not overlap
                if ((*it)->maxX <= alignBlk_onL || alignBlk_onR <= (*it)->minX)
                {
                    ++it;
                    continue;
                }
                // 2-2-1. row on left of blk
                if ((*it)->minX < alignBlk_onL)
                {
                    // 2-2-1-a. row_x_max > blk_x_max -> divide to two rows
                    if ((*it)->maxX > alignBlk_onR)
                    {
                        it = subRows.emplace(it, new Row((*it)->minX, alignBlk_onL, row->siteW, row->coord.y));
                        ++it;
                        (*it)->updateRow(alignBlk_onR, (*it)->maxX);
                        ++it;
                    }
                    else // 2-1-1-b. trim end
                    {
                        (*it)->updateRow((*it)->minX, alignBlk_onL);
                        ++it;
                    }
                }
                else // 2-2-2. row on right of blk
                {
                    if ((*it)->maxX > alignBlk_onR) // 2-2-2-a. trim front
                    {
                        (*it)->updateRow(alignBlk_onR, (*it)->maxX);
                        ++it;
                    }
                    else // 2-2-2-b. fully overlap, delete
                    {
                        it = subRows.erase(it);
                    }
                }
            }
        }
    }
    // sort each subrow
    for (auto &row : data->rows)
    {
        if (!row->subRows.empty())
        {
            std::sort(row->subRows.begin(), row->subRows.end(), [](const Row::ptr &a, const Row::ptr &b)
                      { return a->minX < b->minX; });
        }
    }
    // Optimize: append 2D row* -> easier to access and calc Euc disp
}
void Legalizer::calcFitX(Row *subRow, Cell *cell)
{
    // if cell outside subRow-> adjust to fit in the subrow (not align to site yet, just fit in)
    cell->fitX = cell->coord.x; // **reset the cell->aligan(prev may use)
    if (cell->coord.x < subRow->minX)
        cell->fitX = subRow->minX;
    else if (cell->coord.x > subRow->maxX - cell->w)
        cell->fitX = subRow->maxX - cell->w;
}
void Legalizer::addCellToCluster(Cluster *cl, Cell *cell)
{
    // for PlaceRow Final it will append to valid cluster, if Trial it append to tempC which not affect anything
    cl->member.emplace_back(cell);

    cl->wgt += cell->wgt;
    cl->q += cell->wgt * (cell->fitX - cl->w);
    cl->w += cell->w;
}
void Legalizer::placeCluster(const Row *subRow, Cluster *cl)
{
    cl->x = cl->q / cl->wgt;
    if (cl->x < subRow->minX)
        cl->x = subRow->minX;
    if (cl->x > subRow->maxX - cl->w)
        cl->x = subRow->maxX - cl->w;
}
void Legalizer::mergeToPrevCl(Cluster *prevCl, Cluster *cl, bool isFinal)
{
    if (isFinal)
    {
        prevCl->member.insert(prevCl->member.end(), cl->member.begin(), cl->member.end());
        // during argment pass: prevCl = prevCl, cl = cl (normal case)
        prevCl->q += cl->q - cl->wgt * prevCl->w;
        prevCl->wgt += cl->wgt;
        prevCl->w += cl->w;
    }
    else
    {
        // during argment pass: prevCl = tempC, cl = prevCl (logic diff)
        prevCl->q += cl->q - prevCl->wgt * cl->w;
        prevCl->wgt += cl->wgt;
        prevCl->w += cl->w;
    }
    // Trial: logic is diff from final!
    // [placeFinal]: can accumulate from back to front by propogate from right to left cluster(use cl= prevCl, so prevCl has most accumulated members)
    // [placeTrial]: but in tempC we don't actually update all prevC, but here in trial, tempC seems like place at left most cluster that will have the ultimate calculated result
}

double Legalizer::placeRowTrial(Row *subRow, Cell *cell)
{
    Cluster::ptr tempC = Cluster::ptr(new Cluster());
    // tempC will represetn cl value, only care about x, w, q, wgt

    calcFitX(subRow, cell); // cell make it into subRow
    Cluster::ptr cl = subRow->last;
    // [Trial stage]: never actually add cell to cl, but use tempC as simulated cl
    if (!cl || cl->x + cl->w <= cell->fitX)
    {
        // [Trial] 1. Not overlap : place at fitX (not align yet)
        cell->coord_opt.x = cell->fitX;
        cell->coord_opt.y = subRow->coord.y;
    }
    else
    {
        // [Trial] 2. Overlap: accumulate into tempC (final merged cluster of the cell), get x_opt of tempC to have x_opt for cell
        tempC->updateCluster(cl->wgt, cl->q, cl->w);
        std::stack<Cluster::ptr> clusterStack; // use for penalty
        // tempC simulate cl, so update as cl's value
        addCellToCluster(tempC.get(), cell);
        while (true)
        {
            clusterStack.push(cl);
            placeCluster(subRow, tempC.get());
            const Cluster::ptr prevCl = cl->pre;
            if (prevCl && prevCl->x + prevCl->w > tempC->x)
            {
                mergeToPrevCl(tempC.get(), prevCl.get(), false);
                cl = prevCl;
            }
            else
                break;
        }
        // have cell opt_x based on tempC (final merged cluster)
        cell->coord_opt.x = tempC->x + tempC->w - cell->w;
        cell->coord_opt.y = subRow->coord.y;

        // [Cost Penalty Apply]: check if violates the max disp constraint after adding a cell to the cl
        int alignX = subRow->getSiteX(tempC->x); // align cluster to rowSite //**FIX??
        while (!clusterStack.empty())
        {
            for (auto &cell : clusterStack.top()->member)
            {
                double copyX = cell->coord_opt.x;
                cell->coord_opt.x = alignX;
                if (cell->calcDisp() > data->maxDis)
                {
                    cell->coord_opt.x = copyX;
                    return DBL_MAX;
                }
                // if avalid, update cell x with alignX
                cell->coord_opt.x = copyX;
                alignX += cell->w;
            }
            clusterStack.pop();
        }
    }
    return cell->calcDisp();
}

void Legalizer::placeRowFinal(Row *subRow, Cell *cell)
{
    // **actually place the row ,update row
    subRow->leftWidth -= cell->w;

    calcFitX(subRow, cell); // update fitX
    Cluster::ptr cl = subRow->last;
    // [Final stage]: actually add cell to cl
    if (!cl || cl->x + cl->w <= cell->fitX)
    {
        // [Final] 1. Not overlap: create new Cluster and add to cl
        subRow->last = Cluster::ptr(new Cluster(cell->fitX, cl));
        cl = subRow->last;
        addCellToCluster(cl.get(), cell);
        // when add, the cell in cluster still not align will adjust at setFinalPosition
    }
    else
    {
        // [Final] 2. Overlap: collapse cluster, place cl and check if overlap with prevCl -> keep merge to the prev
        addCellToCluster(cl.get(), cell);
        while (true)
        {
            placeCluster(subRow, cl.get());
            Cluster::ptr prevCl = cl->pre;
            if (prevCl && prevCl->x + prevCl->w > cl->x)
            {
                mergeToPrevCl(prevCl.get(), cl.get(), true);
                cl = prevCl;
            }
            else
                break;
        }
        subRow->last = cl;
    }
}

bool Legalizer::abacus(bool tryLessRow)
{
    std::sort(data->cells.begin(), data->cells.end(), [](const Cell::ptr &a, const Cell::ptr &b)
              { return a->coord.x < b->coord.x; });

    for (const Cell::ptr &cell : data->cells)
    {
        if (!tryLessRow)
        {
            long double timeUse = (clock() - startTime) / (long double)CLOCKS_PER_SEC;
            if (timeUse > timeLimit)
            {
                std::cout << "TLE for legalizer_opt run, use the result of legalizer_safe result\n";
                return false;
            }
        }
        //
        int baseRowIdx = static_cast<int>(std::round((cell->coord.y - data->rows[0]->coord.y) / data->rowHeight)); // row must be sort
        int lowerBound = std::max(0, baseRowIdx - data->maxIdxOffset);
        int upperBound = std::min(static_cast<int>(data->rows.size()) - 1, baseRowIdx + data->maxIdxOffset);

        // record base
        std::pair<int, int> bestIds = {-1, -1};
        double bestCost = DBL_MAX; // FIX

        for (int phase = 0; phase < 2; ++phase) // phase 0: go down to lowerBound, phase1: go up to upperBound
        {
            int rowIdx = (phase == 0) ? baseRowIdx : baseRowIdx + 1;
            int step = (phase == 0) ? -1 : 1;
            int bound = (phase == 0) ? lowerBound : upperBound;

            while ((step == -1 && rowIdx >= bound) || (step == 1 && rowIdx < bound))
            {
                // Early break when rowId larger than best (we run false to inspect more rows, unless testcase is big, we activate that)
                if (tryLessRow)
                {
                    if (std::abs(cell->coord.y - data->rows[rowIdx]->coord.y) >= bestCost)
                        break;
                }
                // **Greedy:  each cell at rows with y, only try with closest subRow
                int subId = getSubRowIdx(data->rows[rowIdx].get(), cell.get());
                if (subId == -1)
                {
                    rowIdx += step;
                    continue;
                }
                // Coord<double> coord_backup = cell->coord_opt;
                // must have the valid subID
                double cost = placeRowTrial(data->rows[rowIdx]->subRows[subId].get(), cell.get());
                if (cost < bestCost)
                {
                    bestCost = cost;
                    bestIds = {rowIdx, subId};
                }
                // **if run all subrow
                // cell->coord_opt = coord_backup;
                // for (int id = 0; id < static_cast<int>(data->rows[rowIdx]->subRows.size()); ++id)
                // {
                //     if (!data->rows[rowIdx]->subRows[id]->hasLeftSpace(cell->w))
                //         continue;
                //     double cost = placeRowTrial(data->rows[rowIdx]->subRows[subId].get(), cell.get());
                //     if (cost < bestCost)
                //     {
                //         bestCost = cost;
                //         bestIds = {rowIdx, id};
                //     }
                //     // cell->coord_opt = coord_backup; //segFault? but if not don't refresh, we change the x so iteration not affect anything
                // }

                // iterate update
                rowIdx += step;
            }
        }
        placeRowFinal(data->rows[bestIds.first]->subRows[bestIds.second].get(), cell.get());
    }

    return true;
}

void Legalizer::setFinalPosition()
{
    // in PlaceRowFinal we set at opt x (maynot align to site)
    for (auto &row : data->rows)
    {
        for (auto &subRow : row->subRows)
        {
            Cluster::ptr cl = subRow->last;
            while (cl)
            {
                int x = row->getSiteX(cl->x);
                for (auto &cell : cl->member)
                {
                    cell->coord_opt.x = x;
                    cell->coord_opt.y = row->coord.y;
                    x += cell->w;
                }
                cl = cl->pre;
            }
        }
    }
}

void Legalizer::calcFinalDisps()
{
    double totalDisp = 0, maxDisp = 0;
    for (auto &cell : data->cells)
    {
        double disp = cell->calcDisp();
        totalDisp += disp;
        if (maxDisp < disp)
            maxDisp = disp;
    }
    data->totalDis = totalDisp;
    data->final_maxDis = maxDisp;

    std::cout << "RESULT - total disp: " << static_cast<int>(ceil(data->totalDis)) << " max disp: " << static_cast<int>(ceil(data->final_maxDis)) << "\n";
}

bool Legalizer::run_Legalizer(bool tryLessRow)
{
    startTime = clock();
    divideRow();
    divide2(); // TEST
    printcheck_allRows();

    bool isFinish = abacus(tryLessRow);
    if (!isFinish)
        return false;

    setFinalPosition();
    calcFinalDisps();

    // printcheck_masDisp();

    return true;
}

void Legalizer::printcheck_masDisp()
{
    for (auto &cell : data->cells)
    {
        double disp = cell->calcDisp();
        if (disp - data->maxDis > 0)
            std::cout << "violate cell, x_coord " << cell->name << "\n";
    }
}

void Legalizer::printcheck_allRows()
{
    std::vector<std::vector<Row::ptr>> rowTemp;
    std::vector<std::vector<Row::ptr>> rowTemp2;
    /* print grid -> rowTemp */
    for (size_t i = 0; i < rowGrid.size(); ++i)
    {
        // std::cout << rowGrid[i][0]->coord.y << " : ";
        std::vector<Row::ptr> tempVec;
        for (size_t j = 0; j < rowGrid[i].size(); ++j)
        {
            tempVec.emplace_back(rowGrid[i][j]);
            // std::cout << rowGrid[i][j]->minX << " " << rowGrid[i][j]->maxX << " | ";
        }
        rowTemp.emplace_back(std::move(tempVec));
        // std::cout << "\n";
    }
    /* print subRows -> rowTemp2 */
    for (auto &row : data->rows)
    {
        // std::cout << row->coord.y << " : ";
        std::vector<Row::ptr> tempVec2;
        for (auto &subrow : row->subRows)
        {
            tempVec2.emplace_back(subrow);
            // std::cout << subrow->minX << " " << subrow->maxX << " | ";
        }
        rowTemp2.emplace_back(std::move(tempVec2));
        // std::cout << "\n";
    }
    /**/
    assert(rowTemp.size() == rowTemp2.size() && "vecsize diff\n");
    for (size_t i = 0; i < rowTemp.size(); ++i)
    {
        // std::cout << "size of them : " << rowTemp[i].size() << " " << rowTemp2[i].size() << "\n";
        assert(rowTemp[i].size() == rowTemp2[i].size() && "size diff\n");

        for (size_t j = 0; j < rowTemp[i].size(); ++j)
        {
            assert(rowTemp[i][j]->minX == rowTemp2[i][j]->minX && "min different\n");
            assert(rowTemp[i][j]->maxX == rowTemp2[i][j]->maxX && "min different\n");
        }
    }
}