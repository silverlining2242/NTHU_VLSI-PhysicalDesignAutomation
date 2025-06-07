#pragma once
#include <iostream>
#include <vector>
#include <string>
#include <cmath>
#include <memory>
#include "Cell.hpp" // to use Coord struct

class Cluster
{
public:
    using ptr = std::shared_ptr<Cluster>;

    double x;
    int wgt;
    double q;
    int w;
    Cluster::ptr pre;
    std::vector<Cell *> member;

    Cluster() : x(0), wgt(0), q(0), w(0), pre(nullptr) {}
    Cluster(double x, Cluster::ptr pre) : x(x), wgt(0), q(0), w(0), pre(pre) {}

    void updateCluster(int wgt_, double q_, int w_)
    {
        wgt = wgt_;
        q = q_;
        w = w_;
    }
};
class Row
{
public:
    using ptr = std::shared_ptr<Row>;
    std::string name;
    int siteW, numSite, h, rowW;
    Coord<int> coord;
    Cluster::ptr last;
    int leftWidth;
    int minX, maxX;
    std::vector<Row::ptr> subRows;

    Row() : siteW(0), numSite(0), h(0), rowW(0), coord(0, 0), last(nullptr), leftWidth(0), minX(0), maxX(0) {}
    // intial:
    Row(const std::string &name, int siteW_, int numSite_, int rowH_, int x_, int y_) : name(name), siteW(siteW_), numSite(numSite_), h(rowH_), last(nullptr)
    {
        coord = {x_, y_};
        rowW = siteW_ * numSite_;
        leftWidth = rowW;
        subRows.emplace_back(new Row(x_, x_ + siteW_ * numSite_)); // subRow's first item is itself-> to be cut
    }
    Row(int minX, int maxX) : minX(minX), maxX(maxX) // for subRow
    {
        leftWidth = maxX - minX;
    }
    //
    int getSiteX(double nonalignX, double (*func)(double) = std::round) const
    {
        double shiftX = nonalignX - coord.x;
        return coord.x + func(shiftX / siteW) * siteW;
    }
    void updateRow(int minX_, int maxX_)
    {
        minX = minX_;
        maxX = maxX_;
    }
    bool hasLeftSpace(double cell_w)
    {
        return cell_w <= leftWidth;
    }
    // ~Row(){} // use shared_ptr so no destructor needed
};
