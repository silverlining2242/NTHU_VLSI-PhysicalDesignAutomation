#pragma once
#include <memory>
#include <string>
#include <vector>
#include "Block.hpp"

class Node
{
public:
    using ptr = std::shared_ptr<Node>;

    struct Choice
    {
        int width, height, leftChoice, rightChoice;

        Choice();
        Choice(int width_, int height_, int leftChoice_, int rightChoice_);
    };

    enum Type
    {
        HORIZONTAL_CUT = -2,
        VERTICAL_CUT = -1,
        HARDBLOCK = 0
    };

    int type;
    Block *block;
    Node *lchild, *rchild;
    std::vector<Choice> choices;

    Node();
    Node(int type_, Block *block_ = nullptr);
    void updateChoice();
};
