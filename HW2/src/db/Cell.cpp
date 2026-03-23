#include "Cell.hpp"
Cell::Cell() = default;
Cell::Cell(const std::string &name, long long sizeA, long long sizeB) : name(name)
{
    sizes.resize(2);
    sizes[0] = sizeA;
    sizes[1] = sizeB;
    //
    set_no = -1;
    numNet = gain = 0;
    locked = 0;
    maxNetWt = 0;
    //
    if (sizeA <= sizeB)
    {
        min_area = sizeA;
        max_area = sizeB;
    }
    else
    {
        min_area = sizeB;
        max_area = sizeA;
    }
    gain_area = sizeA - sizeB; // first is all at zero
    //
    gain_c = 0;
}