#include "Legalizer.hpp"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <limits>
#include <stack>
#include <vector>
#include <cassert>

int Legalizer::getRowIdx(const Cell *cell) const
{
    int rowIdx = -1;
    double minDisp = std::numeric_limits<double>::max();
    for (size_t i = 0; i < data->rows.size(); ++i)
    {
        double disp = std::abs(cell->coord.y - data->rows[i]->coord.y);
        if (minDisp > disp)
        {
            minDisp = disp;
            rowIdx = i;
        }
        else
            break;
    }
    return rowIdx;
}

int Legalizer::getSubRowIdx(const Row *row, const Cell *cell) const
{
    const std::vector<SubRow::ptr> &subRows = row->subRows;
    std::vector<size_t> legalsubRowIdx;
    for (size_t i = 0; i < subRows.size(); ++i)
        if (cell->w <= subRows[i]->leftWidth)
            legalsubRowIdx.emplace_back(i);

    auto getMinDisp = [&](size_t idx) -> double
    {
        double disp = 0;
        if (cell->coord.x < subRows[idx]->minX)
            disp = subRows[idx]->minX - cell->coord.x;
        else if (cell->coord.x + cell->w > subRows[idx]->maxX)
            disp = cell->coord.x + cell->w - subRows[idx]->maxX;
        return disp;
    };

    int subRowIdx = -1;
    double minDisp = std::numeric_limits<double>::max();
    for (size_t idx : legalsubRowIdx)
    {
        double disp = getMinDisp(idx);
        if (minDisp > disp)
        {
            minDisp = disp;
            subRowIdx = idx;
        }
        else
        {
            break;
        }
    }
    return subRowIdx;
}

void Legalizer::divideRow()
{
    std::sort(data->blockages.begin(), data->blockages.end(), [](const Blockage::ptr &a, const Blockage::ptr &b)
              { return a->coord.x < b->coord.x; });

    for (const Blockage::ptr &blk : data->blockages)
    {
        for (Row::ptr &row : data->rows)
        {
            if (row->coord.y + row->h <= blk->coord.y || (blk->coord.y + blk->h) <= row->coord.y)
                continue;

            int alignMinX = row->getSiteX(blk->coord.x, std::floor);
            int alignMaxX = row->getSiteX((blk->coord.x + blk->w), std::ceil);
            std::vector<SubRow::ptr> &subRows = row->subRows;
            for (auto it = subRows.begin(); it != subRows.end();)
            {
                if ((*it)->maxX <= alignMinX || alignMaxX <= (*it)->minX)
                {
                    ++it;
                    continue;
                }

                if ((*it)->minX < alignMinX)
                {
                    if (alignMaxX < (*it)->maxX)
                    {
                        it = subRows.emplace(it, new SubRow((*it)->minX, alignMinX));
                        ++it;
                        (*it)->updateSubrow(alignMaxX, (*it)->maxX);
                        ++it;
                    }
                    else
                    {
                        (*it)->updateSubrow((*it)->minX, alignMinX);
                        ++it;
                    }
                }
                else
                {
                    if (alignMaxX < (*it)->maxX)
                    {
                        (*it)->updateSubrow(alignMaxX, (*it)->maxX);
                        ++it;
                    }
                    else
                    {
                        it = subRows.erase(it);
                    }
                }
            }
        }
    }
}

std::pair<int, double> Legalizer::placeRowTrial(const Row *row, Cell *cell, bool addPenalty)
{
    int subRowIdx = getSubRowIdx(row, cell);
    if (subRowIdx == -1)
        return {-1, std::numeric_limits<double>::max()};

    const SubRow::ptr &subRow = row->subRows[subRowIdx];

    // double cellX = cell->coord.x;
    // if (cell->coord.x < subRow->minX)
    //     cellX = subRow->minX;
    // else if (cell->coord.x > subRow->maxX - cell->w)
    //     cellX = subRow->maxX - cell->w;
    calcAlignX(subRow.get(), cell);

    Cluster::ptr cl = subRow->last;
    if (!cl || cl->x + cl->w <= cell->alignX)
    {
        cell->coord_opt.x = cell->alignX;
        cell->coord_opt.y = row->coord.y;

        // not add to cluster! just update the cell opt 
    }
    else
    {
        // add cell to a tempC (just evaluate, not actually add to a existing cl)
        Cluster::ptr tempC = Cluster::ptr(new Cluster());
        tempC->updateCluster(cl->wgt, cl->q, cl->w); // assign cl's value to temp
        addToCluster(tempC.get(), cell, false);

        std::stack<Cluster::ptr> clusterStack;
        double cl_x = 0;
        // collapse cl
        while (true)
        {
            clusterStack.push(cl);
            cl_x = tempC->q / tempC->wgt;
            if (cl_x < subRow->minX)
                cl_x = subRow->minX;
            if (cl_x > subRow->maxX - tempC->w)
                cl_x = subRow->maxX - tempC->w;

            const Cluster::ptr prevCl = cl->pre;
            if (prevCl && prevCl->x + prevCl->w > cl_x)
            {
                // add cl
                // (Update "q" then update "wgt" since "wgt" is used in both calculations.)
                tempC->q = prevCl->q + tempC->q - tempC->wgt * prevCl->w;
                tempC->wgt = prevCl->wgt + tempC->wgt;
                tempC->w = prevCl->w + tempC->w;

                cl = prevCl;
            }
            else
            {
                break;
            }
        }
        cell->coord_opt.x = cl_x + tempC->w - cell->w;
        cell->coord_opt.y = row->coord.y;

        if (addPenalty)
        {
            // check if violates the max disp constraint after adding a cell to the cl
            int x = row->getSiteX(cl_x);
            while (!clusterStack.empty())
            {
                for (Cell *cell : clusterStack.top()->member)
                {
                    double copyX = cell->coord_opt.x;
                    cell->coord_opt.x = x;
                    if (cell->calcDisp() > data->maxDis)
                    {
                        cell->coord_opt.x = copyX;
                        return {-1, std::numeric_limits<double>::max()};
                    }
                    cell->coord_opt.x = copyX;
                    x += cell->w;
                }
                clusterStack.pop();
            }
        }
    }
    return {subRowIdx, cell->calcDisp()};
}
void Legalizer::calcAlignX(SubRow *subRow, Cell *cell)
{
    cell->alignX = cell->coord.x; // **reset the cell->aligan(prev may use)
    if (cell->coord.x < subRow->minX)
        cell->alignX = subRow->minX;
    else if (cell->coord.x > subRow->maxX - cell->w)
        cell->alignX = subRow->maxX - cell->w;
}
void Legalizer::addToCluster(Cluster *cl, Cell *cell, bool isFinal)
{
    if(isFinal)
        cl->member.emplace_back(cell);
    cl->wgt += cell->wgt;
    cl->q += cell->wgt * (cell->alignX - cl->w);
    cl->w += cell->w;
}
void Legalizer::placeRowFinal(SubRow *subRow, Cell *cell)
{
    subRow->leftWidth -= cell->w;

    calcAlignX(subRow, cell); // update AlignX

    Cluster::ptr cl = subRow->last;
    if (!cl || cl->x + cl->w <= cell->alignX)
    {
        subRow->last = Cluster::ptr(new Cluster(cell->alignX, cl));
        cl = subRow->last;

        // add cell
        addToCluster(cl.get(), cell, true); //TODO: rename update cluster?
    }
    else
    {
        // add cell
        addToCluster(cl.get(), cell,true);

        // collapse cl
        while (true)
        {
            cl->x = cl->q / cl->wgt;
            if (cl->x < subRow->minX)
                cl->x = subRow->minX;
            if (cl->x > subRow->maxX - cl->w)
                cl->x = subRow->maxX - cl->w;

            Cluster::ptr prevCl = cl->pre;
            if (prevCl && prevCl->x + prevCl->w > cl->x)
            {
                // add cl
                prevCl->member.insert(prevCl->member.end(), cl->member.begin(), cl->member.end());
                prevCl->wgt += cl->wgt;
                prevCl->q += cl->q - cl->wgt * prevCl->w;
                prevCl->w += cl->w;

                cl = prevCl;
            }
            else
            {
                break;
            }
        }
        subRow->last = cl;
    }
}

void Legalizer::abacus()
{
    std::sort(data->cells.begin(), data->cells.end(), [](const Cell::ptr &a, const Cell::ptr &b)
              { return a->coord.x < b->coord.x; });

    for (const Cell::ptr &cell : data->cells)
    {
        int baseRowIdx = getRowIdx(cell.get());
        int bestRowIdx = -1, bestSubRowIdx = -1;
        for (int addPenalty = 1; addPenalty >= 0; --addPenalty)
        {
            double bestCost = std::numeric_limits<double>::max();
            for (int rowIdx = baseRowIdx; rowIdx >= 0; --rowIdx)
            {
                if (std::abs(cell->coord.y - data->rows[rowIdx]->coord.y) >= bestCost)
                    break;

                auto [subRowIdx, cost] = placeRowTrial(data->rows[rowIdx].get(), cell.get(), addPenalty);
                if (cost < bestCost)
                {
                    bestCost = cost;
                    bestRowIdx = rowIdx;
                    bestSubRowIdx = subRowIdx;
                }
            }

            for (int rowIdx = baseRowIdx + 1; rowIdx < static_cast<int>(data->rows.size()); ++rowIdx)
            {
                if (std::abs(cell->coord.y - data->rows[rowIdx]->coord.y) >= bestCost)
                    break;

                auto [subRowIdx, cost] = placeRowTrial(data->rows[rowIdx].get(), cell.get(), addPenalty);
                if (cost < bestCost)
                {
                    bestCost = cost;
                    bestRowIdx = rowIdx;
                    bestSubRowIdx = subRowIdx;
                }
            }

            if (bestSubRowIdx != -1)
                break;
        }

        placeRowFinal(data->rows[bestRowIdx]->subRows[bestSubRowIdx].get(), cell.get());
    }
}

void Legalizer::setFinalPosition()
{
    for (const Row::ptr &row : data->rows)
    {
        for (const SubRow::ptr &subRow : row->subRows)
        {
            Cluster::ptr cl = subRow->last;
            while (cl)
            {
                int x = row->getSiteX(cl->x);
                for (Cell *cell : cl->member)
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
    for (const Cell::ptr &cell : data->cells)
    {
        double disp = cell->calcDisp();
        totalDisp += disp;
        if (maxDisp < disp)
            maxDisp = disp;
    }
    data->totalDis = totalDisp;
    data->final_maxDis = maxDisp;
}

void Legalizer::run_Legalizer()
{
    divideRow();
    abacus();
    setFinalPosition();
    calcFinalDisps();
}
