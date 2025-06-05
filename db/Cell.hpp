#pragma once
#include <iostream>
#include <vector>
#include <string>
#include <list>
#include <cmath>
#include <memory>

template <typename T>
struct Coord
{
    T x, y;
};
class Cell
{
public:
    using ptr = std::shared_ptr<Cell>;
    std::string name;
    double w, h;
    double wgt = 1;          // fix at 1 , no cell weight (only care about displacement)
    Coord<double> coord;     // original coord
    Coord<double> coord_opt; // optimize (with aligned)
    double alignX;

    Cell(const std::string &name, double w_, double h_, double x_, double y_) : name(name), w(w_), h(h_)
    {
        coord = {x_, y_};
        alignX = 0;
    }
    // void updateCellCoord(double x_, double y_)
    // {
    //     coord = {x_, y_};
    // }
    double calcDisp() const
    {
        return std::sqrt((coord_opt.x - coord.x) * (coord_opt.x - coord.x) + (coord_opt.y - coord.y) * (coord_opt.y - coord.y));
    }
};

class Blockage
{
public:
    using ptr = std::shared_ptr<Blockage>;
    std::string name;
    double w, h;
    Coord<double> coord; // ogriginal coord(fixed, not changed)

    Blockage(const std::string &name, double w_, double h_, double x_, double y_) : name(name), w(w_), h(h_)
    {
        coord = {x_, y_};
    }
};