// Unit tests for linkedlist.h

#include <gtest/gtest.h>

#include <cstdlib>
#include <vector>

#include "linkedlist.h"

namespace {

std::vector<int> toVector(List<int>& list) {
    std::vector<int> result;
    for (Node<int>* n = list.getFirst(); n != nullptr; n = n->getNext()) result.push_back(n->getData());
    return result;
}

}  // namespace

// ---------------------------------------------------------------- Node

TEST(NodeTest, SetDataAndSetNodeStoreTheValue) {
    Node<int> node;
    node.setData(5);
    EXPECT_EQ(node.getData(), 5);
    node.setNode(7);
    EXPECT_EQ(node.getData(), 7);
}

TEST(NodeTest, SetNextAndSetPreviousLinkNodes) {
    Node<int> a, b;
    a.setNext(&b);
    b.setPrevious(&a);
    EXPECT_EQ(a.getNext(), &b);
    EXPECT_EQ(b.getPrevious(), &a);
}

// ---------------------------------------------------------------- List

TEST(ListTest, NewListIsEmpty) {
    List<int> list;
    EXPECT_TRUE(list.isEmpty());
    EXPECT_EQ(list.getFirst(), nullptr);
}

TEST(ListTest, PushFrontPrependsAndLinksBothWays) {
    List<int> list;
    list.push_front(1);
    list.push_front(2);

    EXPECT_FALSE(list.isEmpty());
    EXPECT_EQ(toVector(list), (std::vector<int>{2, 1}));
    Node<int>* first = list.getFirst();
    EXPECT_EQ(first->getPrevious(), nullptr);
    EXPECT_EQ(first->getNext()->getPrevious(), first);
}

TEST(ListTest, DeleteFirstNodeMovesHead) {
    List<int> list;
    list.push_front(1);
    list.push_front(2);
    list.deleteNode(list.getFirst());

    EXPECT_EQ(toVector(list), (std::vector<int>{1}));
    EXPECT_EQ(list.getFirst()->getPrevious(), nullptr);
}

TEST(ListTest, DeleteMiddleNodeRelinksNeighbours) {
    List<int> list;
    list.push_front(1);
    list.push_front(2);
    list.push_front(3);
    list.deleteNode(list.getFirst()->getNext());

    EXPECT_EQ(toVector(list), (std::vector<int>{3, 1}));
    EXPECT_EQ(list.getFirst()->getNext()->getPrevious(), list.getFirst());
}

TEST(ListTest, DeletingAllNodesEmptiesListAndNullIsIgnored) {
    List<int> list;
    list.push_front(1);
    list.deleteNode(nullptr);
    EXPECT_FALSE(list.isEmpty());

    list.deleteNode(list.getFirst());
    EXPECT_TRUE(list.isEmpty());
    EXPECT_EQ(list.getFirst(), nullptr);
}

// BUG: List owns raw node pointers but keeps the implicit copy constructor, so a
// copy shares the nodes and both destructors delete them (double free).
TEST(ListDeathTest, BugCopyingListCausesDoubleFree) {
    EXPECT_EXIT({
        {
            List<int> original;
            original.push_front(1);
            { List<int> copy(original); }
        }
        std::exit(0);
    }, ::testing::ExitedWithCode(0), "");
}
