// Shared helpers for the unit tests.

#pragma once

#include <gtest/gtest.h>

#include <cstring>
#include <iostream>
#include <memory>
#include <new>
#include <set>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include "graph.h"
#include "M-comp.h"

using EdgeList = std::vector<std::pair<int, int> >;

// Replaces std::cin with the given text for the lifetime of the object.
class CinRedirect {
 public:
    explicit CinRedirect(const std::string& text)
        : input_(text), old_(std::cin.rdbuf(input_.rdbuf())) {}
    ~CinRedirect() { std::cin.rdbuf(old_); }

 private:
    std::istringstream input_;
    std::streambuf* old_;
};

// Runs the default constructor of T on memory filled with 0xFF, so members the
// constructor leaves uninitialized are observable instead of happening to be 0.
template <typename T, typename Check>
void checkDefaultConstructedOnDirtyMemory(Check check) {
    alignas(T) unsigned char buffer[sizeof(T)];
    std::memset(buffer, 0xFF, sizeof(T));
    asm volatile("" : : "r"(buffer) : "memory");  // keep the memset
    T* object = new (buffer) T();
    asm volatile("" : : "r"(object) : "memory");  // force reading the members from memory
    check(*object);
    object->~T();
}

inline SimpleGraph makeGraph(int n, const EdgeList& edges) {
    SimpleGraph G(n);
    for (const auto& e : edges) G.addEdge(e.first, e.second);
    return G;
}

// Builds the M-component hypergraph of the given graph, silencing the progress bar.
inline M_compHyperGraph buildMComp(int n, unsigned int k, int ell, const EdgeList& edges) {
    SimpleGraph G = makeGraph(n, edges);
    M_compHyperGraph HG(n, k, ell);
    testing::internal::CaptureStdout();
    HG.MakeMCompHypergraph(G);
    testing::internal::GetCapturedStdout();
    return HG;
}

// Vertex names of the hyperedges that were not deleted (merged into a bigger one).
inline std::vector<std::set<int> > existingHyperEdges(M_compHyperGraph& HG) {
    std::vector<std::set<int> > result;
    for (const auto& e : *HG.getUndirectedHyperEdges()) {
        if (!e->isStillExistsing()) continue;
        std::set<int> names;
        for (const auto& v : e->getVertices()) names.insert(v->getName());
        result.push_back(names);
    }
    return result;
}

inline std::set<int> namesOf(const std::vector<std::shared_ptr<Vertex> >& vertices) {
    std::set<int> names;
    for (const auto& v : vertices) names.insert(v->getName());
    return names;
}

template <typename T>
int countNodes(List<T>* list) {
    int count = 0;
    for (Node<T>* n = list->getFirst(); n != nullptr; n = n->getNext()) ++count;
    return count;
}
