#pragma once
#include "../data/Data.hpp"
#include <vector>
#include <limits>
#include <memory>
#include <unordered_map>
#include <cassert>

/*
0. create a two <Node*> array of preorder + inorder
1. giving two array, call buildTree(preorder, inorder, i, 0, n - 1);
2. after tree built, call setposition

*/

/**
 * @brief A very simple segment tree for RMQ from TAs
 */
template <typename T>
class SegmentTree
{
    struct Node
    {
        T data, tag;
        bool hasTag;

        Node() : data(0), tag(0), hasTag(false) {}
    };

    size_t n;
    std::vector<Node> seg;

    T getVal(size_t id) const
    {
        return (seg[id].hasTag) ? seg[id].tag : seg[id].data;
    }

    void pull(size_t id)
    {
        seg[id].data = std::max(getVal(id * 2), getVal(id * 2 + 1));
    }

    void push(size_t id)
    {
        if (seg[id].hasTag)
        {
            seg[id].data = getVal(id);
            seg[id].hasTag = false;
            seg[id * 2].tag = seg[id].tag;
            seg[id * 2].hasTag = true;
            seg[id * 2 + 1].tag = seg[id].tag;
            seg[id * 2 + 1].hasTag = true;
        }
    }

    T query(size_t ql, size_t qr, size_t l, size_t r, size_t id = 1)
    {
        if (ql > r || qr < l)
            return std::numeric_limits<T>::min();
        if (ql <= l && qr >= r)
            return getVal(id);

        push(id);
        int mid = (l + r) / 2;
        return std::max(query(ql, qr, l, mid, id * 2), query(ql, qr, mid + 1, r, id * 2 + 1));
    }

    void update(T val, size_t ql, size_t qr, size_t l, size_t r, size_t id = 1)
    {
        if (ql > r || qr < l)
            return;
        if (ql <= l && qr >= r)
        {
            seg[id].tag = val;
            seg[id].hasTag = true;
            return;
        }

        push(id);
        size_t mid = (l + r) / 2;
        update(val, ql, qr, l, mid, id * 2);
        update(val, ql, qr, mid + 1, r, id * 2 + 1);
        pull(id);
    }

public:
    SegmentTree() : n(0) {}

    void init(size_t n_)
    {
        n = n_;
        seg.assign(n_ * 4, {});
    }

    T query(size_t ql, size_t qr)
    {
        return query(ql, qr, 0ULL, n - 1);
    }

    void update(size_t ql, size_t qr, T val)
    {
        update(val, ql, qr, 0ULL, n - 1);
    }
};

/**
 * @brief The node structure of the B*-tree
 */
enum NodeType
{
    BLOCK = 0,
    SYMGROUP = 1,
    SYMG_PAIR = 2,
    SYMG_SELF = 3

};
template <typename T>
struct Node
{
    //* change to shared_ptr
    using ptr = std::shared_ptr<Node>; // define alias

    T x, y;
    T width, height;
    T w_origin, h_origin;
    T w_best = 0, h_best = 0; //FIX
    Node *lchild, *rchild;
    //* ADD:
    int type; // 0: blocks 1: sysGroup 2: sysGroup-pair 3: sysGroup-self
    int idx;
    Block *block_N;
    SymGroup *symGroup_N;
    Block *block_N_mirror;
    int rotate_N;

    //
    Node() : type(-1), x(0), y(0), width(0), height(0), lchild(nullptr), rchild(nullptr), block_N(nullptr), symGroup_N(nullptr), block_N_mirror(nullptr)
    {
    }

    Node(int type_, Block *block_N, SymGroup *symGroup_N)
    {
        x = 0, y = 0;
        width = 0, height = 0;
        lchild = nullptr, rchild = nullptr, block_N_mirror = nullptr;
        type = type_;
        rotate_N = -1;                                                                             // only use for NodeType::SYMGROUP
        if (type == NodeType::BLOCK || type == NodeType::SYMG_PAIR || type == NodeType::SYMG_SELF) // block: 0/ inside each symgroup, treat half of them are block (2: pair, 3: self)
        {
            this->block_N = block_N;
            this->symGroup_N = nullptr;
        }
        else if (type == NodeType::SYMGROUP) // the node is a symgropu
        {
            this->block_N = nullptr;
            this->symGroup_N = symGroup_N;
        }
    }
    //
    void setPosition(T x_, T y_)
    {
        x = x_;
        y = y_;
        if (!type) // Mod:
            block_N->Bcoord = {x_, y_};
    }

    void setShape(T width_, T height_)
    {
        width = width_;
        height = height_;
    }
    void updateRotate_N()
    {
        rotate_N = (this->width == this->w_origin) ? 0 : 1;
    }
    void updateBestWH(int mode)
    {
        if (mode == 0) // copy curr to best 
        {
            w_best = width;
            h_best = height;
        }
        else if (mode == 1) // copy best to curr
        {
            width = w_best;
            height = h_best;
        }
    }
};

/**
 * @brief A B*-tree to calculate the coordinates of nodes and the area of placement
 */
template <typename T>
class BStarTree
{
    std::unordered_map<Node<T> *, int64_t> toInorderIdx;
    SegmentTree<T> contourH;

    Node<T> *buildTree(const std::vector<Node<T> *> &preorder, const std::vector<Node<T> *> &inorder, size_t &i, int64_t l, int64_t r)
    {
        // for complete binary tree e.g:
        // preoder 1 2 4 5 3
        // inorder 4 2 5 1 3
        // use the inorder's root to divide into two same component left (4 2 5) right (3), and call recursive based on preorder
        if (l > r || i >= preorder.size())
            return nullptr;

        Node<T> *node = preorder[i++];
        assert(toInorderIdx.count(node) > 0 && "Node not found in inorder map.");
        int64_t idx = toInorderIdx[node];
        node->lchild = buildTree(preorder, inorder, i, l, idx - 1);
        node->rchild = buildTree(preorder, inorder, i, idx + 1, r);
        return node;
    }

    T getTotalWidth(Node<T> *node) const // for calc first row segment tree index
    {
        if (!node)
            return 0;

        return node->width + getTotalWidth(node->lchild) + getTotalWidth(node->rchild);
    }

    void setPosition(Node<T> *node, T startX) // pass root , 0
    {
        if (!node)
            return;

        T endX = startX + node->width;
        T y = contourH.query(startX, endX - 1);
        contourH.update(startX, endX - 1, y + node->height); // update the contour of new value
        node->setPosition(startX, y);
        setPosition(node->lchild, endX);
        setPosition(node->rchild, startX);
    }

    std::pair<T, T> getWidthHeight(Node<T> *node) const
    {
        if (!node)
            return {0, 0};

        auto [lMaxWidth, lMaxHeight] = getWidthHeight(node->lchild);
        auto [rMaxWidth, rMaxHeight] = getWidthHeight(node->rchild);
        T maxWidth = std::max(std::max(lMaxWidth, rMaxWidth), node->x + node->width);
        T maxHeight = std::max(std::max(lMaxHeight, rMaxHeight), node->y + node->height);
        return {maxWidth, maxHeight};
    }

public:
    Node<T> *root;

    BStarTree() : root(nullptr) {}
    // use preorder and inorder expression to create a unique tree
    void buildTree(const std::vector<Node<T> *> &preorder, const std::vector<Node<T> *> &inorder)
    {
        assert(preorder.size() == inorder.size() && "The size of preorder and inorder must be the same.");
        int64_t n = inorder.size();

        toInorderIdx.clear();
        for (int64_t i = 0; i < n; ++i)
            toInorderIdx[inorder[i]] = i;

        size_t i = 0;
        root = buildTree(preorder, inorder, i, 0LL, n - 1);
    }

    void setPosition()
    {
        contourH.init(getTotalWidth(root));
        setPosition(root, 0);
    }

    T getArea() const
    {
        auto [width, height] = getWidthHeight(root);
        return width * height;
    }
    // add
    std::pair<T, T> getWH() const
    {
        return getWidthHeight(root);
    }
};
