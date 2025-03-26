#include "Set.hpp"
#include <vector>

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