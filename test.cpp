// #define TEMP_SCRIPT
#ifdef TEMP_SCRIPT
/*build left skew tree and traverse to collect preorder adn inorder*/
std::vector<Node<T> *> nodes;
for (int i = 0; i < N; ++i)
{
    auto *node = new Node<T>();
    node->block = &blocks[i]; // Link to your BLOCK struct
    node->setShape(blocks[i].width, blocks[i].height);
    nodes.push_back(node);
}

// Build left-skewed tree as example
for (int i = 0; i < N - 1; ++i)
{
    nodes[i]->lchild = nodes[i + 1];
}
Node<T> *root = nodes[0];
//
std::vector<Node<T> *> preorder, inorder;

auto collectPre = [&](Node<T> *node, auto &&collectPreRef) -> void
{
    if (!node)
        return;
    preorder.push_back(node);
    collectPreRef(node->lchild, collectPreRef);
    collectPreRef(node->rchild, collectPreRef);
};
collectPre(root, collectPre);

auto collectIn = [&](Node<T> *node, auto &&collectInRef) -> void
{
    if (!node)
        return;
    collectInRef(node->lchild, collectInRef);
    inorder.push_back(node);
    collectInRef(node->rchild, collectInRef);
};
collectIn(root, collectIn);

/*build random b*tree for initial */
#include <vector>
#include <random>
#include <algorithm>
#include <ctime>
#include <unordered_set>


template <typename T>
void generateRandomBStarTree(const std::vector<Block<T>> &blocks, std::vector<Node<T> *> &preorder, std::vector<Node<T> *> &inorder, Node<T> *&root_out)
{
    size_t N = blocks.size();
    std::vector<Node<T> *> nodes;

    // 1. Create nodes
    for (const auto &blk : blocks)
    {
        Node<T> *n = new Node<T>();
        n->block = const_cast<Block<T> *>(&blk); // safe here
        n->setShape(blk.width, blk.height);
        nodes.push_back(n);
    }

    // 2. Shuffle nodes
    std::random_device rd;
    std::mt19937 rng(rd());
    std::shuffle(nodes.begin(), nodes.end(), rng);

    // 3. Assign tree structure randomly
    std::unordered_set<Node<T> *> used;
    root_out = nodes[0];
    used.insert(root_out);

    for (size_t i = 1; i < N; ++i)
    {
        while (true)
        {
            // Pick random parent from used set
            auto it = used.begin();
            std::advance(it, rng() % used.size());
            Node<T> *parent = *it;

            // Pick left or right randomly
            if (!parent->lchild && rng() % 2 == 0)
            {
                parent->lchild = nodes[i];
                break;
            }
            else if (!parent->rchild)
            {
                parent->rchild = nodes[i];
                break;
            }
            // else pick again
        }
        used.insert(nodes[i]);
    }

    // 4. Collect preorder & inorder
    std::function<void(Node<T> *)> collectPre = [&](Node<T> *node)
    {
        if (!node)
            return;
        preorder.push_back(node);
        collectPre(node->lchild);
        collectPre(node->rchild);
    };
    std::function<void(Node<T> *)> collectIn = [&](Node<T> *node)
    {
        if (!node)
            return;
        collectIn(node->lchild);
        inorder.push_back(node);
        collectIn(node->rchild);
    };

    collectPre(root_out);
    collectIn(root_out);
}

#endif