#include "Node.hpp"
#include <algorithm>

Node::Node(int type, Block *block)
{
    this->type = type;
    node_block = (type == 0) ? block : nullptr;
    if (type == 0) // Block (leaf node)
    {
        areaChoices.emplace_back(node_block->w, node_block->h, 0, 0);
        areaChoices.emplace_back(node_block->h, node_block->w, 0, 0);
    }
}

void Node::updateNodeChoices()
{
    areaChoices.clear();
    if (type == -1) // V_CUT
    {
        auto cmp = [](const Choice &a, const Choice &b) 
        { return a.h_Node > b.h_Node; };
        std::sort(left->areaChoices.begin(), left->areaChoices.end(), cmp);
        std::sort(right->areaChoices.begin(), right->areaChoices.end(), cmp);

        size_t l = 0, r = 0;
        while (l < left->areaChoices.size() && r < right->areaChoices.size())
        {
            Node::Choice &l_choice = left->areaChoices[l];
            Node::Choice &r_choice = right->areaChoices[r];
            areaChoices.emplace_back(l_choice.w_Node + r_choice.w_Node, std::max(l_choice.h_Node, r_choice.h_Node), l, r);
            if (l_choice.h_Node >= r_choice.h_Node)
                ++l;
            if (l_choice.h_Node <= r_choice.h_Node)
                ++r;
        }
    }
    else if (type == -2) // H_CUT
    {
        auto cmp = [](const Choice &a, const Choice &b) 
        { return a.w_Node < b.w_Node; }; // descending
        std::sort(left->areaChoices.begin(), left->areaChoices.end(), cmp);
        std::sort(right->areaChoices.begin(), right->areaChoices.end(), cmp);

        int l = int(left->areaChoices.size()) - 1;
        int r = int(right->areaChoices.size()) - 1;
        while (l >= 0 && r >= 0)
        {
            Node::Choice &l_choice = left->areaChoices[l];
            Node::Choice &r_choice = right->areaChoices[r];
            areaChoices.emplace_back(std::max(l_choice.w_Node, r_choice.w_Node), l_choice.h_Node + r_choice.h_Node, l, r);
            if (l_choice.w_Node >= r_choice.w_Node)
                --l;
            if (l_choice.w_Node <= r_choice.w_Node)
                --r;
        }
    }
}