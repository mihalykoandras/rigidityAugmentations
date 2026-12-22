// Copyright 2021 András Mihálykó MIT License

#include <iostream>

#include "graph.h"

void SimpleGraph::readFromInput() {
    std::cin >> numberOfVertices;
    int numbOfEdges;
    std::cin >> numbOfEdges;
    for (int i = 0; i < numbOfEdges; i++) {
        int a, b;
        std::cin >> a >> b;
        if (a == b) {
            std::cerr << "No loop edges are allowed." << std::endl;
            throw 12;
        }
        if (a < 0 || b < 0 || a >= numberOfVertices || b >= numberOfVertices) {
            std::cerr << "Vertex index out of range." << std::endl;
            throw 13;
        }
        addEdge(a, b);
    }
}

DirectedHyperGraph::DirectedHyperGraph(const DirectedHyperGraph& HG)
    : vertices(HG.vertices), vertexNameToID(HG.vertexNameToID), inDegree(HG.inDegree), size(HG.size) {
    // Vertices are immutable, so they are shared. Hyperedges and their directions
    // are copied, so that modifying the copy leaves the original intact.
    std::map<const HyperEdge*, std::shared_ptr<HyperEdge> > hyperEdgeCopy;
    for (const auto& e : HG.undirectedHyperEdges) {
        undirectedHyperEdges.push_back(std::make_shared<HyperEdge>(*e));
        hyperEdgeCopy[e.get()] = undirectedHyperEdges.back();
    }
    std::map<const DirectedHyperEdge*, std::shared_ptr<DirectedHyperEdge> > dirEdgeCopy;
    for (const auto& d : HG.directedHyperEdges) {
        std::shared_ptr<HyperEdge>& e = hyperEdgeCopy[d->getHyperEdge().get()];
        if (!e)  // not listed among the undirected hyperedges
            e = std::make_shared<HyperEdge>(*d->getHyperEdge());
        directedHyperEdges.push_back(std::make_shared<DirectedHyperEdge>(d->getHead(), e));
        dirEdgeCopy[d.get()] = directedHyperEdges.back();
    }
    for (const auto& list : HG.headOfHyperEdge) {  // rebuild the lists in the same order
        std::vector<std::shared_ptr<DirectedHyperEdge> > edges;
        for (auto node = list->getFirst(); node != NULL; node = node->getNext())
            edges.push_back(dirEdgeCopy[node->getData().get()]);
        headOfHyperEdge.push_back(std::make_shared<List<std::shared_ptr<DirectedHyperEdge> > >());
        for (auto it = edges.rbegin(); it != edges.rend(); ++it)
            headOfHyperEdge.back()->push_front(*it);
    }
}

void DirectedHyperGraph::print() const {
    std::cout << "Number of vertices: " << getNumberOfVertices() << std::endl;
    std::cout << "Number of hyperedges: " << getNumberOfEdges() << std::endl;
    std::cout << "Edges:" << std::endl;
    for (auto const& e : directedHyperEdges) {
        e->print();
    }
}

void DirectedHyperGraph::printUndirectedHyperedges() const {
    std::cout << "Number of vertices: " << getNumberOfVertices() << std::endl;
    std::cout << "Number of hyperedges: " << getNumberOfEdges() << std::endl;
    std::cout << "Undirected Hyper Edges:" << std::endl;
    for (auto const& e : undirectedHyperEdges) {
        if (e->isStillExistsing())
            e->print();
    }
}


void DirectedHyperEdge::changeUnderlyingEdge(std::shared_ptr<HyperEdge> newHyperEdge) {
    hyperEdge->deleteHyperedge();
    hyperEdge = newHyperEdge;
}

std::shared_ptr<Vertex> DirectedHyperGraph::getVertex(int id) const {
    if (vertices.size() > id) {
        return vertices[id];
    }
    throw std::runtime_error("No vertex found with index " + std::to_string(id));
    return std::shared_ptr<Vertex>();
}

int DirectedHyperGraph::getInDegree(int id) const {
    if (inDegree.size() > id) {
        return inDegree[id];
    }
    throw std::runtime_error("No vertex found with index " + std::to_string(id));
    return -1;
}

void DirectedHyperGraph::addHyperEdge(std::shared_ptr<HyperEdge> edge, const std::shared_ptr<Vertex>&  head) {
    /* 
    Adds undirected hyperedge every time if it encounters for every "inMcomp"
    */
    undirectedHyperEdges.push_back(edge);
    directedHyperEdges.push_back(std::make_shared<DirectedHyperEdge>(head, edge));
    headOf(head)->push_front(directedHyperEdges.back());
    increaseInDegree(head);
}

void DirectedHyperGraph::addDirEdge(const std::shared_ptr<Vertex>&  head, const std::shared_ptr<Vertex>& tail) {
    /* 
    Adds one directed edge as a hyperedge. No new non-trivial M-component appears by this
    */
    std::vector<std::shared_ptr<Vertex> > vertices = {head, tail};
    std::shared_ptr<HyperEdge> edge = std::make_shared<HyperEdge>(vertices, undirectedHyperEdges.size());
    undirectedHyperEdges.push_back(edge);
    directedHyperEdges.push_back(std::make_shared<DirectedHyperEdge>(head, edge));
    headOf(head)->push_front(directedHyperEdges.back());
    increaseInDegree(head);
}

void DirectedHyperGraph::changeDirection(DirectedHyperEdge& edge, const std::shared_ptr<Vertex>& to) {
    std::shared_ptr<Vertex> from = edge.getHead();
    Node<std::shared_ptr<DirectedHyperEdge> >* node = headOf(from)->getFirst();
    while (node != NULL && node->getData().get() != &edge)
        node = node->getNext();
    if (node == NULL)
        throw std::runtime_error("The edge is not in the graph");

    headOf(to)->push_front(node->getData());
    headOf(from)->deleteNode(node);
    decreaseInDegree(from);
    edge.setHead(to);
    increaseInDegree(to);
}

void DirectedHyperGraph::readFromInput() {
    int m;
    std::cout << "Number of edges" << std::endl;
    std::cin >> m;

    std::cout << "Edges (head first, finish with -1)" << std::endl;
    for (int i = 0; i < m; i++) {
        std::vector<std::shared_ptr<Vertex>  > edgeVertices;
        int  h = -1;
        int v;
        std::cin >> v;

        while (v >= 0 && v < getNumberOfVertices()) {
            edgeVertices.push_back(vertices[v]);
            if (h == -1)  // Hack to store head
                h = v;
            std::cin >> v;
        }
        if (h == -1) {
            std::cerr << "Hyperedges must have at least one vertex." << std::endl;
            throw 14;
        }
        std::shared_ptr<HyperEdge> newHyperEgde =
             std::make_shared<HyperEdge>(edgeVertices, undirectedHyperEdges.size());
        addHyperEdge(newHyperEgde, vertices[h]);
    }
}


