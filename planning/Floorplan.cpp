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
#include <cmath>

void FP::preAllocateNodes()
{
    // ** pre allocate the Node's for speed optimize
    // 1. big node (two array of data->symgroups and sym_nodes[i] order is the same)
    for (int i = 0; i < data->num_symGroups; ++i)
    {
        const auto &symgroup = data->symgroups[i];
        Node *node = new Node(NodeType::SYMGROUP, nullptr, symgroup);
        node->setShape(symgroup->w_max, symgroup->h_max); // TODO: before assign real width
        node->w_origin = 0;
        node->h_origin = 0;
        nodes.emplace_back(node);
    }
    for (int i = 0; i < data->num_blocks; ++i)
    {
        const auto &block = data->blocks[i];
        Node *node = new Node(NodeType::BLOCK, block, nullptr);
        node->setShape(block->w, block->h);
        node->w_origin = block->w;
        node->h_origin = block->h;
        nodes.emplace_back(node);
    }
    // sort the nodes group at front, then by height
    // std::sort(nodes.begin(), nodes.end(), [](const Node *a, const Node *b)
    //           {
    //             if(a->type!=b->type)
    //                         return a->type > b->type;
    //             return a->height > b->height; });
    // //
    std::stable_sort(nodes.begin(), nodes.end(), [](const Node *a, const Node *b)
                     { return a->type > b->type; }); // as the Node::SYMGROUP > NODE::BLOCK (sort the symgroup at the front)

    std::sort(nodes.begin() + data->num_symGroups, nodes.end(), [](const Node *a, const Node *b)
              { return a->height > b->height; }); // only sort the block not symgroup

    for (size_t i = 0; i < nodes.size(); i++)
    {
        nodes[i]->idx = i;
    }

    // 2. blocks inside each symgroup
    for (auto &symgroup : data->symgroups)
    {
        // new array of <Node*>
        sym_nodes.emplace_back();
        int cnt_self = 0;
        for (auto &pair : symgroup->symblocks)
        {
            if (pair.first != pair.second) // symgroup-pair
            {
                const auto &block = pair.second;
                Node *node = new Node(NodeType::SYMG_PAIR, block, nullptr);
                node->block_N_mirror = pair.first; // will take right/ upper part to run and store it's mirrored pair
                node->setShape(block->w, block->h);
                sym_nodes.back().emplace_back(node); // .back() to get the last element
            }
            else // symgroup-self
            {
                cnt_self++;
                const auto &block = pair.second;
                Node *node = new Node(NodeType::SYMG_SELF, block, nullptr);
                if (node->block_N->h > node->block_N->w) // change the symSelf to wider shape
                    node->block_N->updateBlock(node->block_N->h, node->block_N->w, 0, 0);
                node->setShape(block->w, block->h / 2); // half the height of symgroup
                sym_nodes.back().emplace_back(node);
            }
            // sort the block within the sym_node (sort the self to the front)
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
/* symGroups*/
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
/* sym group operate*/
std::pair<int, int> FP::perturb_sym(int idx, std::vector<Node *> &preorder, std::vector<Node *> &inorder, int type, int mode, int id_1, int id_2, std::unordered_map<Node *, int> &idxPreMap_sym, std::unordered_map<Node *, int> &idxInMap_sym)
{
    int len_self = data->symgroups[idx]->num_self;
    int len_size = data->symgroups[idx]->num_blkspair;
    int test = sym_nodes[idx].size();
    assert(len_size == test && "symgroups and symnodes not aligned\n");
    // get the index
    if (mode == 0) // mode=0 get random / mode=1 use argument to revert
    {
        id_1 = rand() % (len_size - len_self) + len_self; // len_size not included, len_self is included
        id_2 = rand() % (len_size - len_self) + len_self;
        while (id_1 == id_2)
            id_2 = rand() % (len_size - len_self) + len_self;
    }

    // start perturb
    if (type == 0) // Opt1: rotate a none-self module  (twoArrys not change !)
    {
        sym_nodes[idx][id_1]->setShape(sym_nodes[idx][id_1]->height, sym_nodes[idx][id_1]->width); // swap w and h to rotate

        return {id_1, -1};
    }
    else if (type == 1) // Opt2: Swap two module
    {
        // perform swap of in and pre
        std::pair<Node *, Node *> temp_PreNode = {preorder[id_1], preorder[id_2]}; // two Node * being swap in pre_order
        std::swap(preorder[id_1], preorder[id_2]);
        std::pair<int, int> temp_Inidx = {idxInMap_sym[temp_PreNode.first], idxInMap_sym[temp_PreNode.second]}; // idx in InMap being swap
        std::swap(inorder[temp_Inidx.first], inorder[temp_Inidx.second]);
        // update Map
        idxPreMap_sym[temp_PreNode.first] = id_2;
        idxPreMap_sym[temp_PreNode.second] = id_1;
        idxInMap_sym[temp_PreNode.first] = temp_Inidx.second;
        idxInMap_sym[temp_PreNode.second] = temp_Inidx.first;

        return {id_1, id_2}; // return the index of preorder that changed .
    }
    else
        return {-1, -1};
}
int FP::getCost_sym(std::pair<std::vector<Node *>, std::vector<Node *>> &arrs) // build tree and set position and get area !
{
    treeSym.buildTree(arrs.first, arrs.second);
    treeSym.setPosition();
    int area = treeSym.getArea();

    int cost = area;
    return cost;
}

void FP::simulatedAnnealing_sym(int idx, std::pair<std::vector<Node *>, std::vector<Node *>> &arrs, std::pair<std::vector<Node *>, std::vector<Node *>> &bestArrs, int bestCost, std::unordered_map<Node *, int> &idxPreMap_sym, std::unordered_map<Node *, int> &idxInMap_sym, double T_init, double epsilon, double r, int k, double maxRejectRatio)
{
    /* arrs is the CurrArrs in the argument */
    int currCost = getCost_sym(arrs);
    bestArrs = arrs;
    bestCost = currCost;

    // if (bestCost == 0) // if finding the arbitrary best
    //     return {bestExpression, bestCost};

    double T = T_init;
    int MT = 0, uphill = 0, reject = 0;
    int N = k * sym_nodes[idx].size();
    // timer
    double startTime = clock();
    int timeLimit = 10; // s

    do // For many T
    {
        MT = uphill = reject = 0;
        do // For one T
        {
            double timeUse = (clock() - startTime) / (long double)CLOCKS_PER_SEC; // outoftime is in one T
            if (timeUse > timeLimit)
            {
                std::cout << "time up inside SA";
                return;
            }

            int type = rand() % 2;
            std::pair<int, int> idPair = perturb_sym(idx, arrs.first, arrs.second, type, 0, -1, -1, idxPreMap_sym, idxInMap_sym); // arrays perturb currArrays

            ++MT;
            int newCost = getCost_sym(arrs);
            // if () // the condition must to reject(not random accept), and change to next T
            // {
            //     // revert the change!
            //     std::pair<int, int> idPair = perturb(type, 1, idPair.first, idPair.second);
            //     ++reject;
            //     continue;
            // }

            int deltaCost = newCost - currCost;
            if (deltaCost < 0 || static_cast<double>(rand()) / RAND_MAX < exp(-deltaCost / T)) // to accept
            {
                // accept bad ans
                if (deltaCost > 0)
                    ++uphill;
                // update currCost
                currCost = newCost;
                // update the Best
                if (currCost < bestCost)
                {
                    bestArrs = arrs;
                    bestCost = currCost;
                    // if (bestCost == 0) // if finding the arbitrary best
                    //     return;
                }
            }
            else
            {
                // revert the change
                idPair = perturb_sym(idx, arrs.first, arrs.second, type, 1, idPair.first, idPair.second, idxPreMap_sym, idxInMap_sym);
                ++reject;
            }
        } while (uphill <= N && MT <= 2 * N);
        T *= r;
    } while (static_cast<double>(reject) / MT <= maxRejectRatio && T >= epsilon);
    return;
}
void FP::floorplanning_sym(int timeLimit)
{
    /*1. set seed and get initial's */
    int seed = 5487;
    srand(seed);

    for (size_t idx = 0; idx < sym_nodes.size(); idx++)
    {
        // prepare
        std::pair<std::vector<Node *>, std::vector<Node *>> arrs = getInitArrays_sym(idx); // arr is fur currArrs keep being update
        std::pair<std::vector<Node *>, std::vector<Node *>> bestArrs = arrs;
        int initCost = getCost_sym(arrs);
        int bestCost = INT_MAX;

        // create idxInMap, idxPreMap for each syn_nodes[idx] array
        std::unordered_map<Node *, int> idxPreMap_sym;
        std::unordered_map<Node *, int> idxInMap_sym;
        for (size_t i = 0; i < sym_nodes[idx].size(); i++)
        {
            idxPreMap_sym[arrs.first[i]] = i;
            idxInMap_sym[arrs.second[i]] = i;
        }
        /*get cost*/

        /*2. run for the symGroups SA inside*/
        // std::cout << "---------- SA : sym_nodes phase ----------\n";
        double startTime = clock(); // timer: all
        int cnt_SAiter = 0;
        while (true)
        {
            // std::cout << "Iteration " << cnt_SAiter << " for symNodes phase\n";
            cnt_SAiter++;
            simulatedAnnealing_sym(idx, arrs, bestArrs, bestCost, idxPreMap_sym, idxInMap_sym, 1000, 1, 0.95, 5, 1);

            double timeUse = (clock() - startTime) / (long double)CLOCKS_PER_SEC;
            if (timeUse > timeLimit)
            {
                std::cout << "time up for SA symNodes phase !!\n";
                break;
            }
        }
        /* 3. last step*/
        // TODO: get rotate (check each node's rotate status, and place all -> place symgroups)

        // after above is done we only place half of the symGroup (which is sym_nodes)
        // assume each sym_Group placed wider shape, and symSelf not being perturbed.
        // place the mirrored block inside sym_node and set the each sym_node is at (0,0),
        finalPlace_sym(idx, bestArrs); // place blocks inside one group
    }
}
void FP::finalPlace_sym(int idx, std::pair<std::vector<Node *>, std::vector<Node *>> &arrs) // will pass bestArr
{
    /* set for the nodes */
    treeSym.buildTree(arrs.first, arrs.second);
    treeSym.setPosition();
    // get the total w, h of a sym_node
    auto [w, h] = treeSym.getWH();
    std::cout << "treeSym.getWH is h in half. The " << idx << "-th's symNode arrys: area= " << w * h << " = (" << w << ", " << h << " )\n";
    assert(idx == nodes[idx]->idx && "the sym_nodes are not aligned\n");

    // BUG: the h is only in half !! although i update the node h*2 , but we calculate SA in half of the width height
    // so after set sym we need to update the node w, h !!

    /* set blocks within one sym_node array, assume each sym_node is at (0, 0)*/
    for (auto &node : sym_nodes[idx])
    {
        if (node->type == NodeType::SYMG_PAIR)
        {
            /*mirror pair at(0, 0) + adjust the symSelf to move it down , and then all shift up by node->h */
            // symSelf is half height, now assume place whole group at (0, 0)
            node->block_N->updateBlock(node->width, node->height, node->x, node->y + h); // finally shift up by h
            node->block_N->updateRotate();
            // update the mirrored part (mirrored horizontally)
            node->block_N_mirror->updateBlock(node->width, node->height, node->x, -node->y - node->height + h); // y_mirror = - y - its height
            node->block_N_mirror->updateRotate();
        }
        else if (node->type == NodeType::SYMG_SELF)
        {
            node->block_N->updateBlock(node->width, node->height, node->x, -node->height + h); // FIX: the height * 2 -> change back
            node->block_N->updateRotate();                                                     // as at pre allocate we may change to wider shape
        }
    }

    // update's SymNode-W node_h
    // as i sort SYMGROUP in front, so the idx in sym_nodes = the idx in nodes
    nodes[idx]->setShape(w, h * 2);
    nodes[idx]->w_origin = w; // update the original will need for rotate detect
    nodes[idx]->h_origin = h * 2;
    nodes[idx]->rotate_N = 0;

    std::cout << "nodes[idx] h is full. The " << idx << "-th's symNode arrys: area= " << nodes[idx]->width * nodes[idx]->height << " = (" << nodes[idx]->width << ", " << nodes[idx]->height << " )\n";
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
    // set the curr = Init
    currArrs.first = init_preorder;
    currArrs.second = init_inorder;

    // update the unordered Map for giving Nodes* get index
    for (size_t i = 0; i < init_preorder.size(); i++)
    {
        idxInMap[init_inorder[i]] = i;
        idxPreMap[init_preorder[i]] = i;
    }
}

std::pair<int, int> FP::perturb(int type, int mode, int id_1, int id_2)
{
    // get the index
    if (mode == 0) // mode=0 get random / mode=1 use argument to revert
    {
        id_1 = rand() % nodes.size();
        id_2 = rand() % nodes.size();
        while (id_1 == id_2)
            id_2 = rand() % nodes.size();
    }

    // start perturb
    if (type == 0) // Opt1: rotate a module  (twoArrys not change !)
    {
        // if (nodes[id_1]->type != NodeType::SYMGROUP)                        // DEBUG
        nodes[id_1]->setShape(nodes[id_1]->height, nodes[id_1]->width); // swap w and h to rotate

        return {id_1, -1};
    }
    else if (type == 1) // Opt2: Swap two module
    {

        // perform swap of in and pre
        std::pair<Node *, Node *> temp_PreNode = {currArrs.first[id_1], currArrs.first[id_2]}; // two Node * being swap in pre_order
        std::swap(currArrs.first[id_1], currArrs.first[id_2]);
        std::pair<int, int> temp_Inidx = {idxInMap[temp_PreNode.first], idxInMap[temp_PreNode.second]};
        std::swap(currArrs.second[temp_Inidx.first], currArrs.second[temp_Inidx.second]);
        // update Map
        idxPreMap[temp_PreNode.first] = id_2;
        idxPreMap[temp_PreNode.second] = id_1;
        idxInMap[temp_PreNode.first] = temp_Inidx.second;
        idxInMap[temp_PreNode.second] = temp_Inidx.first;

        return {id_1, id_2}; // return the index of preorder that changed .
    }
    else
        return {-1, -1};
}

int FP::getCost() // build tree and set position and get area !
{
    treeNode.buildTree(currArrs.first, currArrs.second);
    treeNode.setPosition();
    int area = treeNode.getArea();
    // assign non-square penalty
    // if (treeNode->root)
    int cost = area;
    return cost;
}

void FP::simulatedAnnealing(double T_init, double epsilon, double r, int k, double maxRejectRatio)
{
    /*GIVEN: init_arrays are initialized and currsArrs = init_arrays. SA: update the currArrs*/
    int currCost = getCost();
    bestArrs = currArrs;
    bestCost = currCost;

    // if (bestCost == 0) // if finding the arbitrary best
    //     return {bestExpression, bestCost};

    double T = T_init;
    int MT = 0, uphill = 0, reject = 0;
    int N = k * nodes.size();
    // timer
    double startTime = clock();
    int timeLimit = 10; // s

    do // For many T
    {
        MT = uphill = reject = 0;
        do // For one T
        {
            double timeUse = (clock() - startTime) / (long double)CLOCKS_PER_SEC; // outoftime is in one T
            if (timeUse > timeLimit)
            {
                std::cout << "time up inside SA";
                return;
            }

            int type = rand() % 2;
            std::pair<int, int> idPair = perturb(type, 0, -1, -1); // arrays perturb currArrays

            if (idPair == std::pair<int, int>{-1, -1}) // DEBUG
                continue;

            ++MT;
            int newCost = getCost();
            // if () // the condition must to reject(not random accept), and change to next T
            // {
            //     // revert the change!
            //     std::pair<int, int> idPair = perturb(type, 1, idPair.first, idPair.second);
            //     ++reject;
            //     continue;
            // }

            int deltaCost = newCost - currCost;
            if (deltaCost < 0 || static_cast<double>(rand()) / RAND_MAX < exp(-deltaCost / T)) // to accept
            {
                // accept bad ans
                if (deltaCost > 0)
                    ++uphill;
                // update currCost
                currCost = newCost;
                // update the Best
                if (currCost < bestCost)
                {
                    bestArrs = currArrs;
                    bestCost = currCost;
                    // if (bestCost == 0) // if finding the arbitrary best
                    //     return;
                }
            }
            else
            {
                // revert the change
                idPair = perturb(type, 1, idPair.first, idPair.second);
                ++reject;
            }
        } while (uphill <= N && MT <= 2 * N);
        T *= r;
    } while (static_cast<double>(reject) / MT <= maxRejectRatio && T >= epsilon);
    return;
}

void FP::floorplanning(int timeLimit)
{
    /*1. set seed and get initial's */
    int seed = 5487;
    srand(seed);

    getInitArrays();
    initCost = getCost();

    printcheck_NodesAll();

    /*2. run for the symGroups SA inside*/
    // std::cout << "---------- SA : symGroups phase ----------\n";
    // TODO: SA for sym
    std::cout << "------- SA : nodes phase -------\n";
    double startTime = clock(); // timer: all
    int cnt_SAiter = 0;
    while (true)
    {
        // std::cout << "Iteration " << cnt_SAiter << " for nodes phase\n";
        cnt_SAiter++;
        simulatedAnnealing(1000, 1, 0.95, 5, 1);
        // TODOL for printing the best to see the W,H
        double timeUse = (clock() - startTime) / (long double)CLOCKS_PER_SEC;
        if (timeUse > timeLimit)
        {
            std::cout << "time up for SA nodes phase !!\n";
            break;
        }
    }
    /* 3. last step*/
    // TODO: get rotate (check each node's rotate status, and place all -> place symgroups)
    finalPlace();
}

void FP::finalPlace()
{
    /* set for the nodes */
    treeNode.buildTree(bestArrs.first, bestArrs.second);
    treeNode.setPosition();
    data->calc_area = treeNode.getArea();
    // need to set the actual block via nodes!
    // set the block
    for (auto &node : nodes)
    {
        if (node->type == NodeType::BLOCK)
        {
            std::cout << "finalPlace the " << node->idx << "-th node in nodes - BLOCK \n";
            node->block_N->updateBlock(node->width, node->height, node->x, node->y);
            node->block_N->updateRotate();
        }
        else if (node->type == NodeType::SYMGROUP) // update what's inside the block
        {
            std::cout << "finalPlace the " << node->idx << "-th node in nodes - SYMGROUP\n";
            // decide if node are rotated
            node->updateRotate_N();
            std::cout << "the " << node->idx << " of SYMGROUP rotate status: " << node->rotate_N << "\n";

            // FIX: critical ! if position is at (0, 0) not  the node->width vector !! -> no need test

            if (node->rotate_N) // within the sym_node, perform each block's coordinate vector rotate(counterwise 90%) + shift -> plus the symGroup (x,y)
            {
                for (auto &node_B : sym_nodes[node->idx]) // in sym_node only store one of the pair
                {
                    std::cout << "node at (0, 0), " << node_B->block_N->name << " at ( " << node_B->block_N->Bcoord.first << ", " << node_B->block_N->Bcoord.second << " )\n";

                    std::cout << "node new (w, h), (x,y) " << node->width << " " << node->height << " | " << node->x << " " << node->y << "\n";
                    std::cout << "!!!block_N check: name, (block_N->w,h), (block_N->x,y) " << node_B->block_N->name << " , " << node_B->block_N->w << " " << node_B->block_N->h << " | " << node_B->block_N->Bcoord.first << " " << node_B->block_N->Bcoord.second << "\n";
                    node_B->block_N->updateBlock(node_B->block_N->h, node_B->block_N->w, // change w, h node_B->block_N->h
                                                 -node_B->block_N->Bcoord.second - node_B->block_N->h + node->width + node->x,
                                                 node_B->block_N->Bcoord.first + node->y);
                    node_B->block_N->updateRotate();

                    std::cout << "!!!block_N after: name, (block_N->w,h), (block_N->x,y) " << node_B->block_N->name << " , " << node_B->block_N->w << " " << node_B->block_N->h << " | " << node_B->block_N->Bcoord.first << " " << node_B->block_N->Bcoord.second << "\n";
                    // what about the self ?
                    if (node_B->block_N_mirror) // FIX: segfault // BUG: there is flipping result
                    {
                        std::cout << "!!!block_N_mirror check: name, (block_N->w,h), (block_N->x,y) " << node_B->block_N_mirror->name << " , " << node_B->block_N_mirror->w << " " << node_B->block_N_mirror->h << " | " << node_B->block_N_mirror->Bcoord.first << " " << node_B->block_N_mirror->Bcoord.second << "\n";
                        node_B->block_N_mirror->updateBlock(node_B->block_N_mirror->h, node_B->block_N_mirror->w,
                                                            -node_B->block_N_mirror->Bcoord.second - node_B->block_N_mirror->h + node->width + node->x,
                                                            node_B->block_N_mirror->Bcoord.first + node->y);
                        node_B->block_N_mirror->updateRotate();

                        std::cout << "!!!block_N_mirror after: name, (block_N->w,h), (block_N->x,y) " << node_B->block_N_mirror->name << " , " << node_B->block_N_mirror->w << " " << node_B->block_N_mirror->h << " | " << node_B->block_N_mirror->Bcoord.first << " " << node_B->block_N_mirror->Bcoord.second << "\n";
                    }
                }
            }
            else
            {
                for (auto &node_B : sym_nodes[node->idx]) // in sym_node only store one of the pair
                {
                    std::cout << "when the origin at (0, 0), " << node_B->block_N->name << " at ( " << node_B->block_N->Bcoord.first << ", " << node_B->block_N->Bcoord.second << " )\n";
                    node_B->block_N->updateBlockCoord(node_B->block_N->Bcoord.first + node->x,
                                                      node_B->block_N->Bcoord.second + node->y);
                    if (node_B->block_N_mirror) // FIX: segfault
                        node_B->block_N_mirror->updateBlockCoord(node_B->block_N_mirror->Bcoord.first + node->x,
                                                                 node_B->block_N_mirror->Bcoord.second + node->y);

                    std::cout << "after finalPlace origin at (" << node->x << " , " << node->y << " ), node_B " << node_B->block_N->name << " at(" << node_B->block_N->Bcoord.first << ", " << node_B->block_N->Bcoord.second << ")\n ";
                }
            }
            std::cout << "====finalPlace the " << node->idx << "-th node in nodes - SYMGROUP IS DONE\n";
        }
    }
}

/* printcheck */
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

void FP::printcheck_NodesAll()
{
    std::cout << "======== printcheck_Nodes() ========\n";
    std::cout << "\n[ The pre allocate nodes arrays : ]\n";
    printcheck_NodeArray(nodes);
    int cnt = 0;
    int cnt_arrSelf = 0;
    std::cout << "\n[ The pre allocate sym_nodes : ]\n";
    for (auto &arrs : sym_nodes)
    {
        std::cout << "The  " << cnt++ << " -th sym_nodes, has " << arr_self[cnt_arrSelf++] << " 's self sym block.  (Use upper block, self's height is in half)\n";
        printcheck_NodeArray(arrs);
    }
    //
    std::cout << "\n[ Initial init_preorder and init_inorder array: ]\n ";
    printcheck_NodeArray(init_preorder);
    printcheck_NodeArray(init_inorder);

    /* traverse */
    // std::cout << "\ntest the traverse tree: \n";
    // std::pair<std::vector<FP::Node *>, std::vector<FP::Node *>> result;
    // treeNode.buildTree(init_preorder, init_inorder);
    // result = traverseGetArrays(treeNode.root);
    // printcheck_NodeArray(result.first);
    // printcheck_NodeArray(result.second);
    std::cout << "\n======== printcheck_Nodes() DONE ========\n";
}