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

void Legalizer::divideRow()
{
    // ** must sort the blk by coord.x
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
            // must use iterator as there are delete operation affecting the vector range
            for (auto it = rowGrid[i].begin(); it != rowGrid[i].end();)
            {
                // 2-1. horizontal not overlap
                if ((*it)->maxX <= onLeftOfBlk || onRightofBlk <= (*it)->minX)
                {
                    ++it;
                    continue;
                }
                // 2-2-1. row on left of blk
                if ((*it)->minX < onLeftOfBlk)
                {
                    // 2-2-1-a. row_x_max < blk_x_max -> divide to two rows
                    if (onRightofBlk < (*it)->maxX)
                    {
                        it = rowGrid[i].emplace(it, new Row((*it)->minX, onLeftOfBlk, (*it)->siteW, (*it)->coord.y));
                        // insert at front of current it, and return value is at the newly inserted one
                        ++it;
                        (*it)->updateRow(onRightofBlk, (*it)->maxX);
                    }
                    else // 2-1-2-b. trim end
                        (*it)->updateRow((*it)->minX, onLeftOfBlk);
                }
                else // 2-2-2. row on right of blk
                {
                    if (onRightofBlk < (*it)->maxX) // 2-2-2-a. trim front
                        (*it)->updateRow(onRightofBlk, (*it)->maxX);
                    else // 2-2-2-b. fully overlap -> delete
                    {
                        it = rowGrid[i].erase(it);
                        --it;
                    }
                }
                ++it; // to next iteration
            }
        }
    }
    /* release blockage memory ahead */
    data->blockages.clear(); // delete the pointer itself, as we use shared_ptr, once ref count = 0, it will release memory like for(auto &ptr: vec) delete ptr;
}

void Legalizer::calcFitX(Row *row, Cell *cell)
{
    // if cell outside row-> adjust to fit in the row (not align to site yet, just fit in)
    cell->fitX = cell->coord.x; // **reset the cell->aligan(prev may use)
    if (cell->coord.x < row->minX)
        cell->fitX = row->minX;
    else if (cell->coord.x > row->maxX - cell->w)
        cell->fitX = row->maxX - cell->w;
}
void Legalizer::addCellToCluster(Cluster *cl, Cell *cell)
{
    // for PlaceRow Final it will append to valid cluster, if Trial it append to tempC which not affect anything
    cl->member.emplace_back(cell);

    cl->wgt += cell->wgt;
    cl->q += cell->wgt * (cell->fitX - cl->w);
    cl->w += cell->w;
}
void Legalizer::placeCluster(const Row *row, Cluster *cl)
{
    cl->x = cl->q / cl->wgt;
    if (cl->x < row->minX)
        cl->x = row->minX;
    if (cl->x > row->maxX - cl->w)
        cl->x = row->maxX - cl->w;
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

double Legalizer::placeRowTrial(Row *row, Cell *cell)
{
    Cluster::ptr tempC = Cluster::ptr(new Cluster());
    // tempC will represent cl value, only care about x, w, q, wgt

    calcFitX(row, cell); // cell make it into row
    Cluster::ptr cl = row->last;
    // [Trial stage]: never actually add cell to cl, but use tempC as simulated cl
    if (!cl || cl->x + cl->w <= cell->fitX)
    {
        // [Trial] 1. Not overlap : place at fitX (not align yet)
        cell->coord_opt.x = cell->fitX;
        cell->coord_opt.y = row->coord.y;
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
            placeCluster(row, tempC.get());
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
        cell->coord_opt.y = row->coord.y;

        // [Cost Penalty Apply]: check if violates the max disp constraint after adding a cell to the cl
        int alignX = row->getSiteX(tempC->x); // align cluster to rowSite
        while (!clusterStack.empty())
        {
            for (auto &cell : clusterStack.top()->member)
            {
                double copyX = cell->coord_opt.x;
                cell->coord_opt.x = alignX; // update to calc the Disp
                if (cell->calcDisp() > data->maxDis)
                {
                    cell->coord_opt.x = copyX; // revert back to prev value
                    return DBL_MAX;
                }
                cell->coord_opt.x = copyX; // revert back
                alignX += cell->w;
            }
            clusterStack.pop();
        }
    }
    return cell->calcDisp();
}

void Legalizer::placeRowFinal(Row *row, Cell *cell)
{
    // **actually place the row ,update row
    row->leftWidth -= cell->w;

    calcFitX(row, cell); // update fitX
    Cluster::ptr cl = row->last;
    // [Final stage]: actually add cell to cl
    if (!cl || cl->x + cl->w <= cell->fitX)
    {
        // [Final] 1. Not overlap: create new Cluster and add to cl
        row->last = Cluster::ptr(new Cluster(cell->fitX, cl));
        cl = row->last;
        addCellToCluster(cl.get(), cell);
        // when add, the cell in cluster still not align will adjust at setFinalPosition
    }
    else
    {
        // [Final] 2. Overlap: collapse cluster, place cl and check if overlap with prevCl -> keep merge to the prev
        addCellToCluster(cl.get(), cell);
        while (true)
        {
            placeCluster(row, cl.get());
            Cluster::ptr prevCl = cl->pre;
            if (prevCl && prevCl->x + prevCl->w > cl->x)
            {
                mergeToPrevCl(prevCl.get(), cl.get(), true);
                cl = prevCl;
            }
            else
                break;
        }
        row->last = cl;
    }
}

int Legalizer::getSubRowIdx(int rowId, const Cell *cell) const
{
    const std::vector<Row::ptr> &rows = rowGrid[rowId];
    // .first: bestSubIdx  .second: minDisp
    std::pair<int, double> best = {-1, DBL_MAX};
    for (size_t i = 0; i < rows.size(); ++i)
    {
        if (!rows[i]->hasLeftSpace(cell->w))
            continue;
        // adjust disp if cell is outsite the row
        double disp = 0;
        if (cell->coord.x < rows[i]->minX)
            disp = rows[i]->minX - cell->coord.x;
        else if (cell->coord.x + cell->w > rows[i]->maxX)
            disp = cell->coord.x + cell->w - rows[i]->maxX;
        if (disp < best.second)
            best = {static_cast<int>(i), disp};
    }
    return best.first;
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
        // Get the closest RowIdx
        int baseRowIdx = static_cast<int>(std::round((cell->coord.y - data->rows[0]->coord.y) / data->rowHeight));
        int lowerBound = std::max(0, baseRowIdx - data->maxIdxOffset);
        int upperBound = std::min(static_cast<int>(data->rows.size()) - 1, baseRowIdx + data->maxIdxOffset);

        // record best
        std::pair<int, int> bestIds = {-1, -1};
        double bestCost = DBL_MAX;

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
                // **each cell at rows with y, only try with closest subrow(row with the same coord.y)
                int subId = getSubRowIdx(rowIdx, cell.get());
                if (subId == -1)
                {
                    rowIdx += step;
                    continue;
                }
                double cost = placeRowTrial(rowGrid[rowIdx][subId].get(), cell.get());
                if (cost < bestCost)
                {
                    bestCost = cost;
                    bestIds = {rowIdx, subId};
                }
                // **if run all subrow -> worse
                // iterate update
                rowIdx += step;
            }
        }
        placeRowFinal(rowGrid[bestIds.first][bestIds.second].get(), cell.get());
    }

    return true;
}
void Legalizer::setFinalPosition()
{
    // in PlaceRowFinal we set at opt x (maynot align to site)
    for (auto &row : rowGrid)
    {
        for (auto &subRow : row)
        {
            Cluster::ptr cl = subRow->last;
            while (cl)
            {
                int x = subRow->getSiteX(cl->x);
                for (auto &cell : cl->member)
                {
                    cell->coord_opt.x = x;
                    cell->coord_opt.y = subRow->coord.y;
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
