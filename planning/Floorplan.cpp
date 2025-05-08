#include "Floorplan.hpp"
#include "../db/Block.hpp"
#include "../BStarTree/BStarTree.hpp"
#include "../timer.hpp"
#include <vector>
#include <algorithm>
#include <climits>
#include <random>
#include <chrono>
#include <cassert>
#include <memory>

void FP::preAllocateNodes()
{
    // ** pre allocate the Node's for speed optimize
    // 1. big node (block and symgroup is the same)
    for (int i = 0; i < data->num_symGroups; ++i)
    {
        const auto &symgroup = data->symgroups[i];
        Node *node = new Node(1, nullptr, symgroup);
        node->setShape(0, 0); // TODO: before assign real width
        nodes.emplace_back(node);
    }
    for (int i = 0; i < data->num_blocks; ++i)
    {
        const auto &block = data->blocks[i];
        Node *node = new Node(0, block, nullptr);
        node->setShape(block->w, block->h);
        nodes.emplace_back(node);
    }
    // sort the nodes
    std::sort(nodes.begin(), nodes.end(), [](const Node *a, const Node *b)
              { 
                if(a->type!=b->type)
                            return a->type > b->type;
                return a->height > b->height; });

    // 2. blocks inside each symgroup
    for (auto &symgroup : data->symgroups)
    {
        // new array of <Node*>
        sym_nodes.emplace_back();
        int cnt_self = 0;
        for (auto &pair : symgroup->symblocks)
        {
            if (pair.first != pair.second)
            {
                const auto &block = pair.second;
                Node *node = new Node(2, block, nullptr); // symgroup-pair
                node->setShape(block->w, block->h);
                sym_nodes.back().emplace_back(node); // .back() to get the last element
            }
            else
            {
                cnt_self++;
                const auto &block = pair.second;
                Node *node = new Node(3, block, nullptr); // symgroup-self
                node->setShape(block->w, block->h / 2);   // half the height of symgroup
                sym_nodes.back().emplace_back(node);
            }
            // sort the self to the front
            std::sort(sym_nodes.back().begin(), sym_nodes.back().end(), [](const Node *a, const Node *b)
                      { if(a->type!=b->type)
                            return a->type > b->type;
                        return a->width > b->width; });
        }
        arr_self.emplace_back(cnt_self);
    }
}
// tree
std::pair<std::vector<FP::Node *>, std::vector<FP::Node *>> FP::traverseGetArrays(Node *root)
{
    std::pair<std::vector<Node *>, std::vector<Node *>> result;

    getPreorder(root, result.first);
    getInorder(root, result.second);

    return result;
}

void FP::getPreorder(Node *node, std::vector<Node *> &out)
{
    if (!node)
        return;
    out.push_back(node);
    getPreorder(node->lchild, out);
    getPreorder(node->rchild, out);
}
void FP::getInorder(Node *node, std::vector<Node *> &out)
{
    if (!node)
        return;
    getInorder(node->lchild, out);
    out.push_back(node);
    getInorder(node->rchild, out);
}
// deal within Symgroup
void FP::reshapeSymGroups()
{
    int idx = 0;
    for (auto &symgroup : data->symgroups)
    {
        std::pair<std::vector<Node *>, std::vector<Node *>> arrs = getInitArrays_sym(idx++);
        tree.buildTree(arrs.first, arrs.second); // assign the l, r pointer to each node
        int area = tree.getArea();
    }
}

std::pair<std::vector<FP::Node *>, std::vector<FP::Node *>> FP::getInitArrays_sym(int idx) // i_th index of symgroups also sym_nodes
{
    std::pair<std::vector<Node *>, std::vector<Node *>> arrs;
    int len_symgroup = sym_nodes[idx].size();
    int len_self = arr_self[idx];
    // e.g pre 012456 in: (210)(6543)
    // pre order (in sequence, as it's sort by self/ width)
    for (auto &node : sym_nodes[idx])
        arrs.first.emplace_back(node);
    // in order
    for (int i = len_self - 1; i >= 0; --i)
        arrs.second.emplace_back(sym_nodes[idx][i]);
    for (int i = len_symgroup - 1; i >= len_self; --i)
        arrs.second.emplace_back(sym_nodes[idx][i]);

    return arrs;
}

/* All nodes */
void FP::getInitArrays() // complete binary tree
{
    init_preorder.clear();
    init_inorder.clear();

    std::function<void(int)> preorder = [&](size_t i)
    {
        if (i >= nodes.size() || !nodes[i])
            return;
        init_preorder.push_back(nodes[i]);
        preorder(2 * i + 1); // left child
        preorder(2 * i + 2); // right child
    };

    std::function<void(int)> inorder = [&](size_t i)
    {
        if (i >= nodes.size() || !nodes[i])
            return;
        inorder(2 * i + 1); // left
        init_inorder.push_back(nodes[i]);
        inorder(2 * i + 2); // right
    };

    preorder(0);
    inorder(0);
}


void FP::perturbPreorder(std::vector<Node *> &preorder, const std::vector<Node *> &inorder, int optType, std::mt19937 &rng)
{
    std::uniform_int_distribution<int> dist(0, preorder.size() - 1);

    if (optType == 1)
    {
        // Opt1: Rotate a module
        int idx = dist(rng);
        Node *node = preorder[idx];
        std::swap(node->width, node->height); // or node->rotate() if you have one
    }
    else if (optType == 2)
    {
        // Opt2: Move a module
        int idx_from = dist(rng);
        int idx_to = dist(rng);
        if (idx_from == idx_to)
            return;

        Node *n = preorder[idx_from];
        Node *target = preorder[idx_to];

        std::iter_swap(preorder.begin() + idx_from, preorder.begin() + idx_to);
    }
    else if (optType == 3)
    {
        // Opt3: Swap two modules
        int idx1 = dist(rng);
        int idx2 = dist(rng);
        if (idx1 == idx2)
            return;

        Node *n1 = preorder[idx1];
        Node *n2 = preorder[idx2];

        std::swap(n1->block_N, n2->block_N);
        std::swap(n1->symGroup_N, n2->symGroup_N);
        std::swap(n1->type, n2->type);
        std::swap(n1->width, n2->width);
        std::swap(n1->height, n2->height);
    }
}

//
void FP::floorplanning()
{
    getInitArrays();
    //
    std::cout << "the pre allocate arrays are: \n";
    printcheck_NodeArray(nodes);
    int cnt = 0;
    int cnt_arrSelf = 0;
    for (auto &arrs : sym_nodes)
    {
        std::cout << "this is  " << cnt++ << " -th sym_nodes, has " << arr_self[cnt_arrSelf++] << " 's self sym block.  (Use upper block, self's height is in half)\n";
        printcheck_NodeArray(arrs);
    }
    //
    std::cout << "initial pre order and inorder array: \n ";
    printcheck_NodeArray(init_preorder);
    printcheck_NodeArray(init_inorder);

    finalPlace();
}

void FP::finalPlace()
{
    tree.buildTree(init_preorder, init_inorder);
    tree.setPosition();
}

//
void FP::printcheck_NodeArray(std::vector<Node *> &arr)
{
    std::cout << "size of arr: " << arr.size() << "\n";
    for (auto &node : arr)
    {
        if (node->type == 0 || node->type == 2 || node->type == 3)
            std::cout << node->block_N->name << " ";
        else if (node->type == 1)
            std::cout << node->symGroup_N->name << " ";
    }
    std::cout << "\n";
}
