#include "Node.hpp"
#include <algorithm>
#include <limits>

Node::Choice::Choice() : width(0), height(0), leftChoice(0), rightChoice(0) {}

Node::Choice::Choice(int width_, int height_, int leftChoice_ = 0, int rightChoice_ = 0)
    : width(width_), height(height_), leftChoice(leftChoice_), rightChoice(rightChoice_) {}

Node::Node() : type(HARDBLOCK), block(nullptr), lchild(nullptr), rchild(nullptr) {}

Node::Node(int type_, Block *block_) : type(type_), block(block_), lchild(nullptr), rchild(nullptr)
{
    if (block)
    {
        if (block->width <= block->height)
        {
            choices.emplace_back(block->width, block->height);
            choices.emplace_back(block->height, block->width);
        }
        else
        {
            choices.emplace_back(block->height, block->width);
            choices.emplace_back(block->width, block->height);
        }
    }
}

void Node::updateChoice()
{
    choices.clear();
    if (type == HORIZONTAL_CUT)
    {
        auto cmp = [](const Choice &a, const Choice &b) -> bool
        {
            return a.width < b.width;
        };
        std::sort(lchild->choices.begin(), lchild->choices.end(), cmp);
        std::sort(rchild->choices.begin(), rchild->choices.end(), cmp);

        int l = int(lchild->choices.size()) - 1, r = int(rchild->choices.size()) - 1;
        while (l >= 0 && r >= 0)
        {
            const Node::Choice &left = lchild->choices[l];
            const Node::Choice &right = rchild->choices[r];
            choices.emplace_back(std::max(left.width, right.width), left.height + right.height, l, r);
            if (left.width >= right.width)
                --l;
            if (left.width <= right.width)
                --r;
        }
    }
    else if (type == VERTICAL_CUT)
    {
        auto cmp = [](const Choice &a, const Choice &b) -> bool
        {
            return a.height > b.height;
        };
        std::sort(lchild->choices.begin(), lchild->choices.end(), cmp);
        std::sort(rchild->choices.begin(), rchild->choices.end(), cmp);

        size_t l = 0, r = 0;
        while (l < lchild->choices.size() && r < rchild->choices.size())
        {
            const Node::Choice &left = lchild->choices[l];
            const Node::Choice &right = rchild->choices[r];
            choices.emplace_back(left.width + right.width, std::max(left.height, right.height), l, r);
            if (left.height >= right.height)
                ++l;
            if (left.height <= right.height)
                ++r;
        }
    }
}
