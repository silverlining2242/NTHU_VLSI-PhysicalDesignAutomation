#pragma once
#include "../db/Block.hpp"
#include <memory> // for shared_ptr

/*for create tree structure
leaf: is block , internal nodes: H/V
*/
class Node
{
public:
    int type;
    Block *node_block;
    // int w_Node, h_Node;
    // Node *left, *right, *parent;
    std::shared_ptr<Node> left;
    std::shared_ptr<Node> right;
    Node * parent = nullptr; //raw pointer to avoid cyclic ownership

    class Choice // area Choices
    {
    public:
        int w_Node, h_Node, fromL_id, fromR_id;
        Choice(int w_Node, int h_Node, int fromL_id, int fromR_id) : w_Node(w_Node), h_Node(h_Node), fromL_id(fromL_id), fromR_id(fromR_id) {}
    };

    std::vector<Choice> areaChoices;
    std::vector<int> valid_Choices_id;
    Node(int type, Block *block);
    void updateNodeChoices();
};
