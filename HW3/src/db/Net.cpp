#include "Net.hpp"
#include "climits"

int Net::wirelength() const // single wirelength
{
    int minX = INT_MAX, minY = INT_MAX;
    int maxX = INT_MIN, maxY = INT_MIN;
    for (const Pin *pin : pins)
    {
        if (minX > pin->x)
            minX = pin->x;
        if (minY > pin->y)
            minY = pin->y;
        if (maxX < pin->x)
            maxX = pin->x;
        if (maxY < pin->y)
            maxY = pin->y;
    }
    return (maxX - minX) + (maxY - minY);
}
