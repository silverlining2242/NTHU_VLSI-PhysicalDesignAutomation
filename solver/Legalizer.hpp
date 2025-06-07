#pragma once
#include "../data/Data.hpp"
#include <utility>

class Legalizer
{
    Data *data;
    /* deal with fixed blockage */
    int getSubRowIdx(const Row *row, const Cell *cell) const;
    void divideRow();
    /* opt func for abacus  */
    void calcFitX(SubRow *subRow, Cell *cell); // TODO: pass by ref?
    void addCellToCluster(Cluster *cl, Cell *cell);
    void placeCluster(const SubRow *subRow, Cluster *cl);
    void mergeToPrevCl(Cluster *prevCl, Cluster *cl, bool isFinal);

    /* abacus  */
    std::pair<int, double> placeRowTrial(const Row *row, Cell *cell, bool addPenalty);
    void placeRowFinal(SubRow *subRow, Cell *cell);
    void abacus();
    void setFinalPosition(); // set all cells in the cluster of each row
    /* put result to data */
    void calcFinalDisps();

public:
    Legalizer(Data *data) : data(data) {}
    void run_Legalizer();
    void printcheck_masDisp();
};
