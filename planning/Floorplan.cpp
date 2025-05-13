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
    // as the Node::SYMGROUP > NODE::BLOCK (sort the symgroup at the front)
    std::stable_sort(nodes.begin(), nodes.end(), [](const Node *a, const Node *b)
                     { return a->type > b->type; });

    // only sort the block not symgroup
    std::sort(nodes.begin() + data->num_symGroups, nodes.end(), [](const Node *a, const Node *b)
              { return a->height > b->height; });
    // the idx of the init nodes
    for (size_t i = 0; i < nodes.size(); i++)
        nodes[i]->idx = i;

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
                node->w_best = block->w; // FIX:
                node->h_best = block->h;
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
                node->w_best = block->w;                // FIX:
                node->h_best = block->h;
                sym_nodes.back().emplace_back(node);
            }
            // sort the block within the sym_node
            //** SYMG_SELF must be at the front (self is at left most node in the tree to be on horizontal sym line)
            std::sort(sym_nodes.back().begin(), sym_nodes.back().end(), [](const Node *a, const Node *b)
                      { if(a->type!=b->type)
                            return a->type > b->type;
                        return a->width > b->width; });
        }
        arr_self.emplace_back(cnt_self);
    }
    // //create blank brand new node for bestArrs (not just pointer poit to the same place of nodes[idx])
    // for (int i = 0; i < data->num_blocks + data->num_symGroups; ++i)
    // {
    //     Node *temp = new Node(-1, nullptr, nullptr); // create a brand new not pointer points to same nodes_arr
    //     bestArrs.first.push_back(temp);
    //     bestArrs.second.push_back(temp);
    // }

    //
    printcheck_NodesAll();
}
/* tree operation*/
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
    // e.g pre 0123456 in: (210)(6543) with 012 is self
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
    // get the index -> //** NOT select the SYMG_SELF
    if (mode == 0) // mode=0 get random / mode=1 use argument to revert
    {
        id_1 = rand() % (len_size - len_self) + len_self; // index in [len_self, len_size)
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
    else if (type == 1) // Opt2: Swap two module (in pre all swap)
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
    else if (type == 2) // Opt3: only swap (inorder, preorder fixed)
    {
        std::pair<Node *, Node *> temp_InNode = {inorder[id_1], inorder[id_2]};
        std::swap(inorder[id_1], inorder[id_2]);
        idxInMap_sym[temp_InNode.first] = id_2;
        idxInMap_sym[temp_InNode.second] = id_1;
        return {id_1, id_2};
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

void FP::simulatedAnnealing_sym(int idx, std::pair<std::vector<Node *>, std::vector<Node *>> &arrs, std::pair<std::vector<Node *>, std::vector<Node *>> &bestArrs, int bestCost, std::unordered_map<Node *, int> &idxPreMap_sym, std::unordered_map<Node *, int> &idxInMap_sym, double T_init, double epsilon, double r, int k, double maxRejectRatio, int time_oneSA)
{
    /* arrs is the CurrArrs in the argument */
    int currCost = getCost_sym(arrs);
    // bestArrs = arrs;
    // bestCost = currCost;

    // if (bestCost == 0) // if finding the arbitrary best
    //     return {bestExpression, bestCost};

    double T = T_init;
    int MT = 0, uphill = 0, reject = 0;
    int N = k * sym_nodes[idx].size();
    // timer
    double startTime = clock();

    do // For many T
    {
        MT = uphill = reject = 0;
        do // For one T
        {
            double timeUse = (clock() - startTime) / (long double)CLOCKS_PER_SEC; // outoftime is in one T
            // if (timeUse > time_oneSA)
            // {
            //     std::cout << "time up inside SA";
            //     return;
            // }

            int type = rand() % 3;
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
                    updateArrsWH(bestArrs); ////FIX: save w. h
                }
            }
            else
            {
                // revert the change -> swap same thing again
                idPair = perturb_sym(idx, arrs.first, arrs.second, type, 1, idPair.first, idPair.second, idxPreMap_sym, idxInMap_sym);
                ++reject;
            }
        } while (uphill <= N && MT <= 2 * N);
        T *= r;
    } while (static_cast<double>(reject) / MT <= maxRejectRatio && T >= epsilon);

    arrs = bestArrs; // FIX: critical
    // currCost = bestCost;

    return;
}
void FP::floorplanning_sym(int timeLimit, int time_oneSA)
{
    // srand(seed);
    std::cout << "---------- SA : symGroups phase ----------\n";
    for (size_t idx = 0; idx < sym_nodes.size(); idx++)
    {
        /* run each symGroup(sym_nodes arr) */

        /* 1. get init, and prepare in/pre Map for perturb */
        std::pair<std::vector<Node *>, std::vector<Node *>> arrs = getInitArrays_sym(idx); // arrs: as currArrs keep being update
        std::pair<std::vector<Node *>, std::vector<Node *>> bestArrs = arrs;
        int initCost = getCost_sym(arrs); // getCost init is for building the tree from the initArrs(pre, in)
        int bestCost = initCost;
        std::cout << "\n!!DEBUG: the initCost in symNode: " << initCost << "\n";
        std::cout << "SA: " << idx << "-th symGroup(=sym_nodes[idx] array) :\n";
        // create idxInMap, idxPreMap for each syn_nodes[idx] array -> perturb arrs will also need to update the Map
        std::unordered_map<Node *, int> idxPreMap_sym;
        std::unordered_map<Node *, int> idxInMap_sym;
        for (size_t i = 0; i < sym_nodes[idx].size(); i++)
        {
            idxPreMap_sym[arrs.first[i]] = i;
            idxInMap_sym[arrs.second[i]] = i;
        }
        /* 2. run SA*/
        double startTime = clock(); // timer: all
        int cnt_SAiter = 50;
        while (cnt_SAiter--)
        {
            // std::cout << "!!DEBUG: Iteration " << cnt_SAiter << " for symnodes phase. bestCost upon timeup: " << bestCost << "\n";
            // cnt_SAiter++;
            double timeUse = (clock() - startTime) / (long double)CLOCKS_PER_SEC;
            // if (timeUse > timeLimit)
            // {
            //     std::cout << "time up for SA symNodes phase !!\n";

            //     std::cout << "!!DEBUG---------- for best\n";
            //     std::cout << "!!DEBUG: lastest Iteration " << cnt_SAiter << " for symnodes phase. bestCost: " << bestCost << "\n";
            //     std::cout << "!!DEBUG: the best Array: ";
            //     printcheck_PreInArrs(bestArrs);
            //     std::cout << "!!DEBUG: bestArrs calc here in time up\n";
            //     treeSym.buildTree(bestArrs.first, bestArrs.second);
            //     treeSym.setPosition();
            //     int test = treeSym.getArea();
            //     std::cout << "!!DEBUG: calc bestCost : " << test << "\n";
            //     std::cout << "!!DEBUG----------- for the curr\n";
            //     std::cout << "!!DEBUG: the curr Array: ";
            //     printcheck_PreInArrs(arrs);
            //     std::cout << "!!DEBUG: currArrs calc here in time up\n";
            //     treeSym.buildTree(arrs.first, arrs.second);
            //     treeSym.setPosition();
            //     int test2 = treeSym.getArea();
            //     std::cout << "!!DEBUG: calc currCost : " << test2 << "\n";
            //     break;
            // }
            simulatedAnnealing_sym(idx, arrs, bestArrs, bestCost, idxPreMap_sym, idxInMap_sym, 1000, 1, 0.95, 5, 1, time_oneSA);
        }
        /* 3. set position of blocks inside one symgroup, symgroup is at (0, 0) */
        // after above is done we only place half upper part of the symGroup(=sym_nodes[idx]) at at origin (0, 0)
        // GIVEN sym_Group placed wider shape (in preAllocate), and symSelf not being perturbed (in perturb_sym)
        // Set position of mirrored blocks in one node as full size (none-half) with the whole node position at (0,0)
        // -> will shift as node position in finalPlace
        finalPlace_sym(idx, bestArrs);
    }
}
void FP::finalPlace_sym(int idx, std::pair<std::vector<Node *>, std::vector<Node *>> &arrs) // will pass bestArr
{
    for (auto &node : sym_nodes[idx]) // only half of it
    {
        node->updateBestWH(1); // FIX: save w. h
    }
    /* set for the nodes */
    treeSym.buildTree(arrs.first, arrs.second);
    treeSym.setPosition();
    auto [w, h] = treeSym.getWH();
    int test = treeSym.getArea();
    std::cout << "!!DEBUG----------- for the final place\n";
    printcheck_PreInArrs(arrs);
    std::cout << "!!DEBUG: calc area w h: " << test << " " << w << " " << h << " " << "\n";

    /* set blocks within one sym_node array, assume each sym_node is at (0, 0)*/
    for (auto &node : sym_nodes[idx]) // only half of it
    {

        if (node->type == NodeType::SYMG_PAIR)
        {
            /* represet. node (upper node) all shift up by node->h */
            node->block_N->updateBlock(node->width, node->height, node->x, node->y + h); // finally shift up by h
            node->block_N->updateRotate();
            /* Mirror Horizontally: origian at (0, 0) to mirrored and then shift up by node-> h*/
            node->block_N_mirror->updateBlock(node->width, node->height, node->x, -node->y - node->height + h); // y_mirror = - y - its height
            node->block_N_mirror->updateRotate();
        }
        else if (node->type == NodeType::SYMG_SELF) // adjust symSelf
        {
            /* symSelf adjust (it is at y = 0), shift down half of its height */
            node->block_N->updateBlock(node->width, node->height * 2, node->x, -node->height + h); // FIX: the height * 2, to represent none-half node
            node->block_N->updateRotate();                                                         // as at pre allocate we may change to wider shape
        }
    }

    /* update the node (for one symgroup)'s w, h */
    // as i sort SYMGROUP in front, so the idx in sym_nodes = the idx in nodes
    nodes[idx]->setShape(w, h * 2);
    nodes[idx]->w_origin = w; // update the original will need for rotate detect
    nodes[idx]->h_origin = h * 2;
    nodes[idx]->rotate_N = 0;

    std::cout << "===finalPlace_sym DONE  " << idx << "-th's sym_node arrys: full area(none half) = " << nodes[idx]->width * nodes[idx]->height << " ";
    printcheck_oneBlockNode(nodes[idx], nullptr);
}

/* All nodes */

std::pair<std::vector<FP::Node *>, std::vector<FP::Node *>> FP::getInitArrays() // complete binary tree
{
    // init_preorder.clear();
    // init_inorder.clear();
    std::pair<std::vector<FP::Node *>, std::vector<FP::Node *>> init_arrs;

    std::function<void(int)> preorder = [&](size_t i)
    {
        if (i >= nodes.size() || !nodes[i])
            return;
        init_arrs.first.push_back(nodes[i]);
        preorder(2 * i + 1); // left child
        preorder(2 * i + 2); // right child
    };

    std::function<void(int)> inorder = [&](size_t i)
    {
        if (i >= nodes.size() || !nodes[i])
            return;
        inorder(2 * i + 1); // left
        init_arrs.second.push_back(nodes[i]);
        inorder(2 * i + 2); // right
    };

    preorder(0);
    inorder(0);
    // set the curr = Init
    // currArrs.first = init_preorder;
    // currArrs.second = init_inorder;
    currArrs = init_arrs;

    // update the unordered Map for giving Nodes* get index
    for (size_t i = 0; i < init_arrs.first.size(); i++)
    {
        idxPreMap[init_arrs.first[i]] = i;
        idxInMap[init_arrs.second[i]] = i;
    }
    return init_arrs;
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
    else if (type == 2) // Opt3: only swap inorder, preorder fixed)
    {
        std::pair<Node *, Node *> temp_InNode = {currArrs.second[id_1], currArrs.second[id_2]};
        std::swap(currArrs.second[id_1], currArrs.second[id_2]);
        idxInMap[temp_InNode.first] = id_2;
        idxInMap[temp_InNode.second] = id_1;
        return {id_1, id_2};
    }
    else
        return {-1, -1};
}

int FP::getCost(std::pair<std::vector<FP::Node *>, std::vector<FP::Node *>> &arrs) // build tree and set position and get area !
{
    treeNode.buildTree(arrs.first, arrs.second); // update the nodes' left right child
    treeNode.setPosition();
    int area = treeNode.getArea();
    // assign non-square penalty
    // if (treeNode->root)
    int cost = area;
    return cost;
}

void FP::simulatedAnnealing(double T_init, double epsilon, double r, int k, double maxRejectRatio, int time_oneSA)
{
    /*GIVEN: init_arrays are initialized and currsArrs = init_arrays. SA: update the currArrs*/
    // int currCost = getCost(currArrs);
    // // bestArrs = currArrs;
    // // bestCost = currCost;

    // if (bestCost == 0) // if finding the arbitrary best
    //     return {bestExpression, bestCost};
    int currCost = getCost(currArrs);
    // bestArrs = currArrs;
    // bestCost = currCost;

    double T = T_init;
    int MT = 0, uphill = 0, reject = 0;
    int N = k * nodes.size();
    // timer
    double startTime = clock();
    do // For many T
    {
        MT = uphill = reject = 0;
        do // For one T
        {
            double timeUse = (clock() - startTime) / (long double)CLOCKS_PER_SEC; // outoftime is in one T
            // if (timeUse > time_oneSA)
            // {
            //     std::cout << "time up inside SA";
            //     return;
            // }

            int type = rand() % 3;
            std::pair<int, int> idPair = perturb(type, 0, -1, -1); // arrays perturb currArrays

            if (idPair == std::pair<int, int>{-1, -1}) // DEBUG
                continue;

            ++MT;
            int newCost = getCost(currArrs);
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
                    // bestArr_copy(currArrs)
                    bestCost = currCost;
                    // if (bestCost == 0) // if finding the arbitrary best
                    //     return;
                    updateArrsWH(bestArrs);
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

    // for next round SA's currArrs !
    currArrs = bestArrs; // FIX: critical !! best not update
    // updateArrsWH(currArrs); // *DO NOT add this

    // currCost = bestCost;
    // std::cout << "\n!!DEBUG---------- in side each SA, the bestCost: " << bestCost << "\n";
    // std::cout << "!!DEBUG: the best Array: ";
    // printcheck_PreInArrs(bestArrs);
    // std::cout << "!!DEBUG: currArrs calc here in time up\n";
    // treeNode.buildTree(bestArrs.first, bestArrs.second);
    // treeNode.setPosition();
    // int test = treeNode.getArea();

    return;
}

void FP::floorplanning(int timeLimit, int time_oneSA)
{
    /*1. set seed and get initial's */
    // srand(seed);
    std::pair<std::vector<FP::Node *>, std::vector<FP::Node *>> init_arrs = getInitArrays(); // can build the tree
    std::cout << "The init_Arrs: ";
    printcheck_PreInArrs(init_arrs);
    int initCost = getCost(init_arrs);
    std::cout << "!!!DEBUG: initCost = " << initCost << "\n";

    /*2. run for the symGroups SA inside*/
    std::cout << "------- SA : nodes phase -------\n";

    double startTime = clock(); // timer: all
    int cnt_SAiter = 0;
    while (true)
    {
        std::cout << "Iteration " << cnt_SAiter << " for nodes phase. bestCost: " << bestCost << "\n";
        cnt_SAiter++;
        double timeUse = (clock() - startTime) / (long double)CLOCKS_PER_SEC;
        if (timeUse > timeLimit)
        {
            std::cout << "time up for SA nodes phase !!\n";
            std::cout << "\n!!DEBUG---------- for best\n";
            std::cout << "!!DEBUG: lastest Iteration " << cnt_SAiter << " for nodes phase. bestCost: " << bestCost << "\n";
            std::cout << "!!DEBUG: the best Array: ";
            printcheck_PreInArrs(bestArrs);
            std::cout << "!!DEBUG: currArrs calc here in time up\n";
            treeNode.buildTree(bestArrs.first, bestArrs.second);
            treeNode.setPosition();
            int test = treeNode.getArea();
            std::cout << "\n!!DEBUG: calc here in time up the finalPlace bestCost : " << test << "\n";
            std::cout << "\n!!DEBUG----------- for the curr\n";
            std::cout << "!!DEBUG: the curr Array: ";
            printcheck_PreInArrs(currArrs);
            std::cout << "!!DEBUG: currArrs calc here in time up\n";
            treeNode.buildTree(currArrs.first, currArrs.second);
            treeNode.setPosition();
            int test2 = treeNode.getArea();
            std::cout << "\n!!DEBUG: calc here in time up the finalPlace bestCost : " << test2 << "\n";
            break;
        }
        simulatedAnnealing(1000, 1, 0.95, 5, 1, time_oneSA);
    }
    /* 3. place the nodes */
    // if node contains block -> directly place
    // if node contains symgroup -> shift inside block by the nodes position (and rotate using matrix multiplication)
    finalPlace();
}

void FP::finalPlace()
{
    /* use bestArrs to set nodes position */
    std::cout << "!!DEBUG: in finall place the best Array: ";
    printcheck_PreInArrs(bestArrs);
    //
    for (size_t i = 0; i < bestArrs.first.size(); ++i)
    {
        bestArrs.first[i]->updateBestWH(1);
        bestArrs.second[i]->updateBestWH(1);
    }

    treeNode.buildTree(bestArrs.first, bestArrs.second);
    treeNode.setPosition();
    data->calc_area = treeNode.getArea();
    std::cout << "\n!!DEBUG: the finalPlace bestCost : " << data->calc_area << "\n";

    /* above setting nodes, now we set each actual block position based on wrapped outside node*/
    for (auto &node : nodes)
    {
        if (node->type == NodeType::BLOCK)
        {
            node->block_N->updateBlock(node->width, node->height, node->x, node->y);
            node->block_N->updateRotate();
        }
        else if (node->type == NodeType::SYMGROUP) // update what's inside the block
        {
            // decide if node are rotated
            node->updateRotate_N();
            if (node->rotate_N) // within the sym_node, perform each block's coordinate vector rotate(counterwise 90%) + shift -> plus the symGroup (x,y)
            {
                for (auto &node_B : sym_nodes[node->idx]) // in sym_node only store one of the pair
                {
                    node_B->block_N->updateBlock(node_B->block_N->h, node_B->block_N->w, // change w, h node_B->block_N->h
                                                 -node_B->block_N->Bcoord.second - node_B->block_N->h + node->width + node->x,
                                                 node_B->block_N->Bcoord.first + node->y);
                    node_B->block_N->updateRotate();

                    if (node_B->block_N_mirror) // FIX: segfault // BUG: there is flipping result
                    {
                        node_B->block_N_mirror->updateBlock(node_B->block_N_mirror->h, node_B->block_N_mirror->w,
                                                            -node_B->block_N_mirror->Bcoord.second - node_B->block_N_mirror->h + node->width + node->x,
                                                            node_B->block_N_mirror->Bcoord.first + node->y);
                        node_B->block_N_mirror->updateRotate();
                    }
                }
            }
            else // if node not rotate
            {
                for (auto &node_B : sym_nodes[node->idx]) // in sym_node only store one of the pair
                {
                    node_B->block_N->updateBlockCoord(node_B->block_N->Bcoord.first + node->x,
                                                      node_B->block_N->Bcoord.second + node->y);
                    if (node_B->block_N_mirror) // FIX: segfault
                        node_B->block_N_mirror->updateBlockCoord(node_B->block_N_mirror->Bcoord.first + node->x,
                                                                 node_B->block_N_mirror->Bcoord.second + node->y);
                }
            }
        }
    }
}
//
// void FP::bestArr_copy(std::pair<std::vector<FP::Node *>, std::vector<FP::Node *>> &refArrs)
// {
//     // GIVEN: new the blank node* in the preallocate
//     // update each element inside
//     for(size_t i = 0; i < refArrs.first.size(); ++i)
//     {
//         bestArrs.first[i]->copy_Node(refArrs.first[i]);
//         bestArrs.second[i]->copy_Node(refArrs.second[i]);
//     }
// }
void FP::updateArrsWH(std::pair<std::vector<FP::Node *>, std::vector<FP::Node *>> &arrs)
{
    for (size_t i = 0; i < arrs.first.size(); ++i)
    {
        arrs.first[i]->updateBestWH(0);
        arrs.second[i]->updateBestWH(0);
    }
}

/* run_all*/
void FP::floorplanning_all(int seed, int symTime, int symTimeOneSA, int time, int timeOneSA)
{
    seed = 5487;
    srand(seed);
    floorplanning_sym(symTime, 0);
    floorplanning(time, 0);
}

/* printcheck */
void FP::printcheck_NodeArray(const std::vector<Node *> &arr)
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
    /* to check the tree traverse function */
    // std::cout << "\ntest the traverse tree: \n";
    // std::pair<std::vector<FP::Node *>, std::vector<FP::Node *>> result;
    // treeNode.buildTree(init_preorder, init_inorder);
    // result = traverseGetArrays(treeNode.root);
    // printcheck_NodeArray(result.first);
    // printcheck_NodeArray(result.second);
    std::cout << "\n======== printcheck_Nodes() DONE ========\n";
}

void FP::printcheck_PreInArrs(const std::pair<std::vector<FP::Node *>, std::vector<FP::Node *>> &arrs)
{
    std::cout << "[ preorder and inorder array: ]\n ";
    printcheck_NodeArray(arrs.first);
    printcheck_NodeArray(arrs.second);
}

void FP::printcheck_oneBlockNode(const Node *node, const Block *block)
{
    if (node)
    {
        std::cout << node->idx << " -th node (w, h), (x,y) " << node->width << " " << node->height << " | " << node->x << " " << node->y << "\n";
    }
    if (block)
    {
        std::cout << "name, (block_N->w,h), (block_N->x,y) " << block->name << " , " << block->w << " " << block->h << " | " << block->Bcoord.first << " " << block->Bcoord.second << "\n";
    }
}