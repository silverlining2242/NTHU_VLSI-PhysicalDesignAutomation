#include "Set.hpp"
#include <vector>

Set::Set(Input *input, int setNo) : input(input), setNo(setNo)
{
    totalArea = setArea = 0;
    pMax = maxGain = numCells = 0;
} // get the input data

Cell *Set::get_MaxGainCell()
{
    for (int gain = pMax; gain >= -pMax; --gain)
    {
        auto it = bucketlist.find(gain);
        if (it != bucketlist.end() && it->second && !it->second->empty())
        {
            return it->second->front(); 
        }
    }
    return nullptr; 
}