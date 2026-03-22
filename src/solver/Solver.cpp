#include "Solver.hpp"
#include "../db/Block.hpp"
#include "../db/Node.hpp"
#include "../timer.hpp"
#include <vector>
#include <algorithm>
#include <climits>
#include <random>
#include <chrono>
#include <cassert>
#include <memory>
// #define PRINT

// expression is the idx numbr for data->blocks
std::vector<int> Solver::getInitialExpression()
{
    // all wider switch to taller block, and sort by height
    for (auto &block : data->blocks)
    {
        if (block->w > block->h)
            block->rotateBlock();
    }
    std::sort(data->blocks.begin(), data->blocks.end(), [](Block *a, Block *b)
              { return a->h_curr > b->h_curr; });

    // use grid to place all blocks' relative position
    std::vector<std::vector<int>> grid;
    grid.emplace_back();
    int accuRowWidth = 0;
    for (size_t i = 0; i < data->blocks.size(); i++)
    {

        if (accuRowWidth + data->blocks[i]->w_curr > data->len_area)
        {
            // std::cout << accuRowWidth << ' ' << data->len_area << " len_area\n";
            grid.emplace_back();
            accuRowWidth = 0;
        }
        grid.back().emplace_back(i);
        accuRowWidth += data->blocks[i]->w_curr;
    }
    // create expression
    std::vector<int> expression;
    expression.reserve(data->blocks.size() * 2 - 1);

    for (size_t r = 0; r < grid.size(); r++)
    {
        for (size_t c = 0; c < grid[r].size(); c++)
        {
            expression.emplace_back(grid[r][c]);
            if (c >= 1)
                expression.emplace_back(Type::V_CUT); // -1: VERTICAL CUT
        }
        if (r >= 1)
            expression.emplace_back(Type::H_CUT); // -2: HOROZONTAL CUT
    }
#ifdef PRINT
    std::cout << "intial expression:\n";
    printcheck_all(1, &expression);
#endif

    return expression;
}

std::shared_ptr<Node> Solver::buildTreePostfix(std::vector<int> &expression)
{
    std::stack<std::shared_ptr<Node>> st; // =stack<Node *>st;
    for (auto &id : expression)
    {
        if (id < 0) // H or V
        {
            // Node *opNode = new Node(id, nullptr);
            auto opNode = std::make_shared<Node>(id, nullptr);
            opNode->right = st.top();
            st.pop();
            opNode->right->parent = opNode.get(); // set parent

            opNode->left = st.top();
            st.pop();
            opNode->left->parent = opNode.get(); // set parent

            opNode->updateNodeChoices(); //** get all possible choices of area
            // std::cout << opNode->areaChoices.size() << " check each node choices #\n";
            st.push(opNode);
        }
        else
        {
            // Node *blockNode = new Node(Type::BLOCK, data->blocks[id]);
            auto blockNode = std::make_shared<Node>(Type::BLOCK, data->blocks[id]);
            // new create will also have insert 2 blocks to areaChoices
            st.push(blockNode);
        }
    }

    return st.top(); // root of the tree = stack top
}

void Solver::setPosition(const std::shared_ptr<Node> &node, size_t choice_id, int x, int y)
{
    // change Node *node-> shared_ptr<Node> & node
    Node::Choice &choice = node->areaChoices[choice_id];
    //
    if (node->type == Type::BLOCK)
    {
        node->node_block->updateBlock(choice.w_Node, choice.h_Node, x, y);
        return;
    }
    //
    setPosition(node->left, choice.fromL_id, x, y);
    if (node->type == Type::V_CUT)
        x += node->left->areaChoices[choice.fromL_id].w_Node;
    else
        y += node->left->areaChoices[choice.fromL_id].h_Node;
    setPosition(node->right, choice.fromR_id, x, y);
}

/*perturb*/
int Solver::getRandomIndex(int size, std::mt19937 &rng, int mode)
{
    assert(size > 0 && "getRandomIndex: size must be > 0 to generate [0, size-1]"); // if size > 0 is false

    if (mode == 1)
    {
        if (size == 3)
        {
            std::discrete_distribution<int> dist({0.9, 0.05, 0.05});
            return dist(rng);
        }
        else if (size == 4)
        {
            std::discrete_distribution<int> dist({0.4, 0.1, 0.1, 0.4});
            return dist(rng);
        }
    }
    std::uniform_int_distribution<> dist(0, size - 1); // included both end [0, size - 1]
    return dist(rng);
}
double Solver::getRandomNum(std::mt19937 &rng)
{
    std::uniform_real_distribution<double> dist(0.0, 1.0);
    double val;
    do
    {
        val = dist(rng);
    } while (val <= 0.0 || val >= 1.0); // exclude 0 and 1
    return val;
}

std::vector<int> Solver::perturbOpt(std::vector<int> expression, int type)
{
    int len = expression.size();
    int seed = 0;

    std::vector<int> opt_ids;
    std::vector<int> num_ids;
    for (size_t i = 0; i < expression.size(); ++i) // Time: O(n), where n <=300
    {
        if (expression[i] < 0)
            opt_ids.push_back(i);
        else
            num_ids.push_back(i);
    }
    if (type == 3) // M4: random Num swap
    {
        int rnd = 0;
        int rnd_2 = 0;
        while (rnd == rnd_2)
        {
            rnd = rand() % (num_ids.size() - 1);
            rnd_2 = rand() % (num_ids.size() - 1);
        }
        int id_1 = num_ids[rnd];
        int id_2 = num_ids[rnd_2];
        std::swap(expression[id_1], expression[id_2]);
    }
    if (type == 0) // M1: adjacent Num(Operand) swap
    {
        int rnd = rand() % (num_ids.size() - 1);
        int id_1 = num_ids[rnd];
        int id_2 = num_ids[rnd + 1];
        std::swap(expression[id_1], expression[id_2]);
    }
    if (type == 1) // M2: Complment a subchain
    {
        int rnd = rand() % opt_ids.size();
        int e = opt_ids[rnd];
        int s = e, t = e;
        while (s - 1 >= 0 && expression[s - 1] < 0)
            --s;
        while (t + 1 < len && expression[t + 1] < 0)
            ++t;
        for (int i = s; i <= t; ++i)
            expression[i] = (expression[i] == Type::V_CUT) ? Type::H_CUT : Type::V_CUT;
    }
    if (type == 2) // M3: Operand Operator swap
    {
        while (true)
        {
            if (opt_ids.empty())
            {
                std::cerr << "opt_ids is empty, breaking loop\n";
                break;
            }
            int id_3 = rand() % (opt_ids.size());

            int e_idx = opt_ids[id_3];

            bool swapped = false;
            if (e_idx + 1 < len && expression[e_idx + 1] >= 0)
            {
                std::swap(expression[e_idx], expression[e_idx + 1]);

                if (isPolish_Ballot(expression))
                {
                    swapped = true;
                    break;
                }
                else
                {
                    std::swap(expression[e_idx], expression[e_idx + 1]); // revert
                }
            }
            else if (swapped == false && e_idx - 1 >= 0 && expression[e_idx - 1] >= 0)
            {
                std::swap(expression[e_idx], expression[e_idx - 1]);
                if (isPolish_Ballot(expression))
                {
                    swapped = true;
                    break;
                }
                else
                {
                    std::swap(expression[e_idx], expression[e_idx - 1]); // revert
                }
            }
            if (!swapped)
            {
                opt_ids.erase(opt_ids.begin() + id_3);
            }
        }
    }
    // printcheck_all(2, &expression);
    return expression;
}

bool Solver::isPolish_Ballot(std::vector<int> &expression)
{
    // std::cerr << "checking isPolish_Ballot on swapped expression...\n";
    int cnt_num = 0, cnt_opt = 0;
    bool isPolish = true;
    bool isBallot = true;
    assert(!expression.empty() && "isPolish_Ballot failed");
    for (size_t i = 0; i < expression.size() - 1; ++i)
    {
        // check Polish(no consecutive opt)
        if (expression[i] < 0) // H and V separate
        {
            cnt_opt++;
            if (expression[i] == expression[i + 1])
            {
                isPolish = false;
                break;
            }
        }
        else
            cnt_num++;
        // check Ballot
        if (cnt_num <= cnt_opt)
        {
            isBallot = false;
            break;
        }
    }
    if (expression[expression.size() - 1] < 0) // last element
        cnt_opt++;
    else
        cnt_num++;
    if (cnt_num <= cnt_opt) //**must <=!!!
    {
        isBallot = false;
    }
    return (isPolish && isBallot);
}

/**/

int Solver::getChoiceIdex(const std::shared_ptr<Node> &root) // also get the minArea
{
    long long minArea = LLONG_MAX;
    int choice_id = -1;

    for (size_t i = 0; i < root->areaChoices.size(); ++i)
    {
        int w = (root->areaChoices[i].w_Node - data->len_area) ? root->areaChoices[i].w_Node : data->len_area;
        int h = (root->areaChoices[i].h_Node - data->len_area) ? root->areaChoices[i].h_Node : data->len_area;
        long long calc = w * h;
        // int w = root->areaChoices[i].w_Node - data->len_area;
        // int h = root->areaChoices[i].h_Node - data->len_area;
        // long long calc = w + h;
        if (w <= data->len_area && h <= data->len_area)
            root->valid_Choices_id.push_back(i);

        if (calc < minArea)
        {
            minArea = calc;
            choice_id = int(i);
        }
    }
    // std::cout << "getChoiceIdex final minArea, choice_id: " << minArea << ' ' << choice_id << "\n";
    if (root->areaChoices[0].w_Node > data->len_area || root->areaChoices[0].h_Node > data->len_area)
    {
        auto it = std::find(root->valid_Choices_id.begin(), root->valid_Choices_id.end(), choice_id);
        if (it != root->valid_Choices_id.end())
            root->valid_Choices_id.erase(it);
    }
    std::swap(root->areaChoices[choice_id], root->areaChoices[0]);

    return 0;
}
std::pair<bool, double> Solver::getCost(std::vector<int> &expression, double alpha, double beta, int print, int mode) // and update Data
{
    // build tree and calc each node's area choices
    std::shared_ptr<Node> root = buildTreePostfix(expression); // = Node *root = ...
    int choice_id = getChoiceIdex(root);
    // Area:
    data->total_area = root->areaChoices[choice_id].h_Node * root->areaChoices[choice_id].w_Node;
    double minArea = double(data->total_area);
    // WL:
    setPosition(root, choice_id, 0, 0);
    double wireLength = double(getWirelength());
    data->total_wirelen = wireLength; // **update the output here!!

    bool AreaFit = false;
    if (root->areaChoices[choice_id].w_Node <= data->len_area && root->areaChoices[choice_id].h_Node <= data->len_area)
        AreaFit = true;
    // Cost
    if (AreaFit && mode != 2)
    {
        alpha = 0;
        // beta = 1.5;
    }
    if (!AreaFit && mode == 1)
    {
        int overflowW = std::max(0, root->areaChoices[choice_id].w_Node - int(data->len_area));
        int overflowH = std::max(0, root->areaChoices[choice_id].h_Node - int(data->len_area));
        minArea = (1 + 10.0 * (overflowW + overflowH) / data->len_area) * root->areaChoices[choice_id].w_Node * root->areaChoices[choice_id].h_Node;
    }
    // print check
    // if (print == 1)
    //     std::cout << root->areaChoices[choice_id].w_Node << ' ' << root->areaChoices[choice_id].h_Node << "\n";
    // printcheck_BlkOverlap();
    //
    return {AreaFit, alpha * minArea + beta * wireLength};
}
void Solver::Remedy(std::vector<int> &E_re)
{
    unsigned int seed = 66888; // 12345
    std::mt19937 rng(seed);
    double WL_min = LLONG_MAX;
    std::vector<int> Best_re;
    int perturb_num = 5;
    double start_time = clock();
    while (true)
    {
        int type = getRandomIndex(4, rng, 1); // maybe new mode 2
        std::vector<int> NE = E_re;
        for (int i = 0; i < perturb_num; ++i)
        {
            NE = perturbOpt(NE, 3); // type 3 (M4)
        }
        std::shared_ptr<Node> root = buildTreePostfix(NE); // = Node *root = ...
        // int choice_id = getChoiceIdex(root); // no need,
        int size = root->valid_Choices_id.size();
        std::cout << "the root has " << size << "of valid choices\n";
        if (size == 0)
            continue;

        for (int i = 0; i < size; i++)
        {
            setPosition(root, root->valid_Choices_id[i], 0, 0);
            double WL = double(getWirelength());
            if (WL < WL_min)
            {
                WL_min = WL;
                Best_re = NE;
            }
        }
        double curTime = (clock() - start_time) / (long double)CLOCKS_PER_SEC;
        if (curTime > 120)
        {
            std::cout << "force break of remedy!!\n";
            break;
        }
    }
    std::pair<bool, double> final = getCost(Best_re, 1, 1, 1, 2);
}
void Solver::SA_Find(double P, double epsilon, double r, int k, double alpha, double beta, int timeLimit, double uphill_rate, int time_all)
{
    std::vector<int> E_init = getInitialExpression(); // initial solution
    
    bool validArea = false;
    int modeOfCost = 1;
    this->total_time = time_all;
    // while(!validArea){ //TODO: wrap anther round of SA fail
    validArea = Simulated_Annealing(E_init, P, epsilon, r, k, alpha, beta, timeLimit, modeOfCost, uphill_rate);
    
    std::vector<int> E_re = E_init;
    // remedy
    if (!validArea)
    {
        Remedy(E_re);
        std::pair<bool, double> final = getCost(E_re, alpha, beta, 1, 0);
        printcheck_all(1, &E_re);
    }

}
bool Solver::Simulated_Annealing(std::vector<int> &E_init, double P, double epsilon, double r, int k, double alpha, double beta, int timeLimit, int modeofCost, double uphill_rate)
{
    /*get init Expression and init_Cost -> in SA_Find*/
    // std::vector<int> E = getInitialExpression(); // initial solution
    std::vector<int> E = E_init;
    if (!isPolish_Ballot(E))
        assert(false && "E is not valid\n");
    std::vector<int> IE = E;
    double cost_E = getCost(E, alpha, beta, 0, 0).second;
    double cost_IE = cost_E;
    std::vector<int> Best = E; // record best
    double cost_Best = cost_E;
    double uphill_rate_init = uphill_rate;
    //
    std::vector<int> Best_valid = E;
    double cost_Bestvalid = cost_E;

    /*parameter setting - outside iteration */
    double avg_delta = 1000;
    double T = -avg_delta / std::log(P);
    double T_init = T;
    int N = k * E.size(); // # for per temperature
    /*parameter setting - inside iteration */
    // double uphill_rate = 1e-; // std::exp(-deltaCost / T)
    double dist_rate = 0.5;
    double rejRate_bench = 0.4;

    /*print check*/
    // std::cout << "init expression :\n";
    // printcheck_all(1, &IE);
    // std::cout << "initial cost: " << cost_E << "\n";
    // std::cout << "T / P / ln P/ avg_delta is  " << T << ' ' << P << ' ' << std::log(P) << ' ' << avg_delta << "\n";

    int m1 = 0, m2 = 0, m3 = 0, m4 = 0;
    int m1_ok = 0, m2_ok = 0, m3_ok = 0, m4_ok = 0;

    /*random set*/
    unsigned int seed = 66888; // 12345
    std::mt19937 rng(seed);
    /*timer */
    double start_time = clock(); // timer: all

    int count_Iter = 0;
    //
    bool validArea = false;
    while (true)
    {
        count_Iter++;
        bool outOfTime = false;
        Timer timer(timeLimit);
        int MT = 0, uphill = 0, reject = 0;
        T = T_init;
        uphill_rate = uphill_rate_init;
        do // many Temp
        {
            MT = uphill = reject = 0;
            do // each Temp
            {
                int mode = (T < dist_rate * T_init) ? 1 : 0;
                int type = 0;
                if ((double)reject / MT > rejRate_bench)
                    type = getRandomIndex(4, rng, mode);
                else
                    type = getRandomIndex(3, rng, mode);
                std::vector<int> NE = perturbOpt(E, type);
                if (type == 0)
                    m1++;
                else if (type == 1)
                    m2++;
                else if (type == 2)
                    m3++;
                else if (type == 3)
                    m4++;
                //
                double cost_NE = getCost(NE, alpha, beta, 0, modeofCost).second;
                double deltaCost = cost_NE - cost_E;
                MT++;
                bool accept = false;

                if (deltaCost <= 0)
                    accept = true;
                // escape local minima
                else if (getRandomNum(rng) < uphill_rate)
                {
                    // std::cout << "bad ans accepted(uphill ++): as Random <  " << uphill_rate << "\n";
                    accept = true;
                    uphill++;
                }

                if (accept) // record the best E and use NE for next round
                {
                    // printcheck
                    if (type == 0)
                        m1_ok++;
                    else if (type == 1)
                        m2_ok++;
                    else if (type == 2)
                        m3_ok++;
                    else if (type == 3)
                        m4_ok++;
                    //
                    E = NE;
                    cost_E = cost_NE;
                    if (cost_E < cost_Best)
                    {
                        // printcheck
                        // std::cout << "cost are updated " << cost_E << ' ' << cost_Best << "\n";
                        // printcheck_all(1, &E);

                        Best = E;
                        cost_Best = cost_E;
                    }
                }
                else
                {
                    reject++;
                }

            } while (uphill < N && MT < 2 * N);

            T = r * T; // temparature reduced
            uphill_rate = r * uphill_rate;
            if (timer.overTime())
                outOfTime = true;
            // printcheck
            // std::cout << "-----Per Temp-----current T : " << T << "\n";
            // std::cout << "reject / uphill/ uphill_rate : " << reject << ' ' << uphill << ' ' << uphill_rate << "\n";
            // if ((double)reject / MT > 0.95)
            //     std::cout << "break SA, as reject rate > 95%\n";
            // else if (T <= epsilon)
            //     std::cout << "break SA, as T <= epsilon\n";
            // else if (outOfTime)
            //     std::cout << "break SA, as outOftime\n";

        } while ((double)reject / MT <= 0.95 && T > epsilon && !outOfTime);

        E = Best;
        std::pair<bool, double> result;
        result = getCost(E, alpha, beta, 1, modeofCost);
        validArea = result.first;
        cost_Best = result.second;
        if (validArea)
        {
            Best_valid = E;
            if (cost_Best < cost_Bestvalid)
            {
                cost_Bestvalid = cost_Best;
                Best_valid = E;
            }
        }
        // until finding the valid SA:
        if (!validArea)
        {
            // std::cout << " trying the SA: \n";
        }
        double curTime = (clock() - start_time) / (long double)CLOCKS_PER_SEC;
        if (curTime > this->total_time)
        {
            std::cout << "force break !!\n";
            break;
        }
    }

    // get final
    std::pair<bool, double> final = getCost(Best, alpha, beta, 1, 0);
    if (!final.first)
    {
        final = getCost(Best_valid, alpha, beta, 1, 0);
    }
    // printcheck
    // std::cout << "!!!!!!!!!!!!!!after SA, Best cost / Init Cost:  " << final.second << ' ' << cost_IE << "\n";
    // if (IE == Best)
    //     std::cout << "it's the same!!\n";
    // std::cout << " the final m1,2,3,4:  " << m1 << ' ' << m2 << ' ' << m3 << ' ' << m4 << "\n";
    // std::cout << " m1_ok, m2_ok, m3_ok, m4_ok: " << m1_ok << ' ' << m2_ok << ' ' << m3_ok << ' ' << m4_ok << "\n";
    // printcheck_all(1, &Best);
    // std::cout << "SA finished. Best cost: " << cost_Best << "  Init Cost: " << cost_IE << "\n";

    if (!final.first)
        return false;
    else
        return true;
}

long long Solver::getWirelength()
{
    long long totalWirelen = 0;

    for (auto &net : data->nets)
    {
        int minX = INT_MAX, minY = INT_MAX;
        int maxX = INT_MIN, maxY = INT_MIN;

        for (auto &block : net->blocks)
        {
            int x = block->Pcoord.first;
            int y = block->Pcoord.second;

            minX = std::min(minX, x);
            minY = std::min(minY, y);
            maxX = std::max(maxX, x);
            maxY = std::max(maxY, y);
        }

        totalWirelen += (maxX - minX) + (maxY - minY);
    }

    return totalWirelen;
}

/*print*/
void Solver::printcheck_all(int type, std::vector<int> *arr)
{
    if (arr != nullptr)
    {
        switch (type)
        {
        case 1:
            for (auto &e : *arr)
            {
                if (e == -1)
                    std::cout << "V";
                else if (e == -2)
                    std::cout << "H";
                else
                    std::cout << e;
            }
            std::cout << "\n";
            break;
        case 2:
            std::cout << "{ ";
            for (auto &e : *arr)
            {
                std::cout << e << ",";
            }
            std::cout << "}\n";
            break;
        default:
            break;
        }
    }
}
bool Solver::printcheck_BlkOverlap()
{
    bool hasOverlap = false;
    std::vector<Block *> &blocks = data->blocks;
    for (size_t i = 0; i < blocks.size(); ++i)
    {
        const Block *a = blocks[i];
        int ax1 = a->Bcoord.first;
        int ay1 = a->Bcoord.second;
        int ax2 = a->Bcoord.first + a->w_curr;
        int ay2 = a->Bcoord.second + a->h_curr;

        for (size_t j = i + 1; j < blocks.size(); ++j)
        {
            const Block *b = blocks[j];
            int bx1 = b->Bcoord.first;
            int by1 = b->Bcoord.second;
            int bx2 = b->Bcoord.first + b->w_curr;
            int by2 = b->Bcoord.second + b->h_curr;

            // Check for overlap (AABB)
            bool x_overlap = ax1 < bx2 && ax2 > bx1;
            bool y_overlap = ay1 < by2 && ay2 > by1;

            if (x_overlap && y_overlap)
            {
                std::cout << " Overlap between block " << a->name
                          << " and block " << b->name << '\n';
                hasOverlap = true;
            }
        }
    }

    return hasOverlap;
}
