#pragma once
#include "../data/Data.hpp"
#include <utility>

class Legalizer
{
    Data *data;
    std::vector<std::vector<Row::ptr>> rowGrid;
    /* deal with fixed blockage */
    void divideRow();
    void divide2();
    /* opt func for abacus  */
    void calcFitX(Row *subRow, Cell *cell);
    void addCellToCluster(Cluster *cl, Cell *cell);
    void placeCluster(const Row *subRow, Cluster *cl);
    void mergeToPrevCl(Cluster *prevCl, Cluster *cl, bool isFinal);
    int getSubRowIdx(const Row *row, const Cell *cell) const;
    /* abacus  */
    double placeRowTrial(Row *subRow, Cell *cell);
    void placeRowFinal(Row *subRow, Cell *cell);
    bool abacus(bool tryLessRow);
    void setFinalPosition(); // set all cells in the cluster of each row
    /* put result to data */
    void calcFinalDisps();
    long double startTime = 0;
    int timeLimit = 50; // in Second
public:
    Legalizer(Data *data) : data(data) {}
    bool run_Legalizer(bool tryLessRow);

    /* printcheck */
    void printcheck_masDisp();
    void printcheck_allRows();
};
