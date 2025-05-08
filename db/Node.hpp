#pragma once
#include "../db/Block.hpp"
#include <memory> // for shared_ptr

/*for create tree structure
leaf: is block , internal nodes: H/V
*/
// class Node
// {
// public:
//     int type;
//     Block *node_block;
//     int w_Node, h_Node;
//     std::shared_ptr<Node> left;
//     std::shared_ptr<Node> right;
//     Node *parent = nullptr; // raw pointer to avoid cyclic ownership

//     Node(int type, Block *block)
//     {
//         this->type = type;
//         node_block = (type == 0) ? block : nullptr;
//         if (type == 0) // Block (leaf node)
//         {
//         }
//     }
// };
