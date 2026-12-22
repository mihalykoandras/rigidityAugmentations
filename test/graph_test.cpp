// Unit tests for graph.h / graph.cpp

#include <gtest/gtest.h>

#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

#include "graph.h"
#include "test_helpers.h"

namespace {

using testing::internal::CaptureStdout;
using testing::internal::GetCapturedStdout;

// Exposes the protected edge container: DirectedHyperGraph::changeDirection
// takes a DirectedHyperEdge& that cannot be obtained through the public API.
class TestableDirectedHyperGraph : public DirectedHyperGraph {
 public:
    using DirectedHyperGraph::DirectedHyperGraph;
    using DirectedHyperGraph::directedHyperEdges;
    using DirectedHyperGraph::headOf;
};

}  // namespace

// ---------------------------------------------------------------- Edge

TEST(EdgeTest, GetEdgeReturnsEndpoints) {
    Edge e(3, 5);
    EXPECT_EQ(e.getEdge(), (std::vector<int>{3, 5}));
}

TEST(EdgeTest, PrintWritesEndpoints) {
    CaptureStdout();
    Edge(3, 5).print();
    EXPECT_EQ(GetCapturedStdout(), "3 5\n");
}

// ---------------------------------------------------------------- SimpleGraph

TEST(SimpleGraphTest, SizeConstructorCreatesGraphWithoutEdges) {
    SimpleGraph g(4);
    EXPECT_EQ(g.getNumberOfNodes(), 4);
    EXPECT_EQ(g.getNumberOfEdges(), 0u);
    EXPECT_TRUE(g.getNeighbors(2).empty());
}

TEST(SimpleGraphTest, EdgeListConstructorBuildsEdgesAndNeighbours) {
    SimpleGraph g(3, {0, 1}, {1, 2});
    EXPECT_EQ(g.getNumberOfNodes(), 3);
    ASSERT_EQ(g.getNumberOfEdges(), 2u);
    EXPECT_EQ(g.getEdges()[1].getEdge(), (std::vector<int>{1, 2}));
    EXPECT_EQ(g.getNeighbors(1), (std::vector<int>{0, 2}));
}

TEST(SimpleGraphTest, EdgeListConstructorThrowsOnLengthMismatch) {
    EXPECT_THROW(SimpleGraph(3, {0, 1}, {1}), int);
}

TEST(SimpleGraphTest, AddEdgeUpdatesEdgesAndBothNeighbourLists) {
    SimpleGraph g(3);
    g.addEdge(0, 2);
    ASSERT_EQ(g.getNumberOfEdges(), 1u);
    EXPECT_EQ(g.getEdges()[0].getEdge(), (std::vector<int>{0, 2}));
    EXPECT_EQ(g.getNeighbors(0), (std::vector<int>{2}));
    EXPECT_EQ(g.getNeighbors(2), (std::vector<int>{0}));
}

TEST(SimpleGraphTest, ReadFromInputParsesEdgeList) {
    CinRedirect in("3 2\n0 1\n1 2\n");
    SimpleGraph g;
    g.readFromInput();
    EXPECT_EQ(g.getNumberOfNodes(), 3);
    EXPECT_EQ(g.getNumberOfEdges(), 2u);
    EXPECT_EQ(g.getNeighbors(1), (std::vector<int>{0, 2}));
}

TEST(SimpleGraphTest, ReadFromInputRejectsLoops) {
    CinRedirect in("3 1\n1 1\n");
    SimpleGraph g;
    EXPECT_THROW(g.readFromInput(), int);
}

TEST(SimpleGraphTest, ReadFromInputRejectsOutOfRangeVertex) {
    {
        CinRedirect in("3 1\n0 3\n");
        SimpleGraph g;
        EXPECT_THROW(g.readFromInput(), int);
    }
    {
        CinRedirect in("3 1\n-1 0\n");
        SimpleGraph g;
        EXPECT_THROW(g.readFromInput(), int);
    }
}

TEST(SimpleGraphTest, DefaultConstructorCreatesEmptyGraph) {
    checkDefaultConstructedOnDirtyMemory<SimpleGraph>([](SimpleGraph& g) {
        EXPECT_EQ(g.getNumberOfNodes(), 0);
    });
}

// ---------------------------------------------------------------- Vertex

TEST(VertexTest, ConstructorsSetNameAndId) {
    Vertex a(4);
    EXPECT_EQ(a.getId(), 4);
    EXPECT_EQ(a.getName(), 4);

    Vertex b(10, 2);
    EXPECT_EQ(b.getName(), 10);
    EXPECT_EQ(b.getId(), 2);
}

TEST(VertexTest, ComparisonUsesIdOnly) {
    EXPECT_TRUE(Vertex(10, 1) == Vertex(20, 1));
    EXPECT_TRUE(Vertex(99, 1) < Vertex(0, 2));
    EXPECT_TRUE(Vertex(0, 2) > Vertex(99, 1));
}

TEST(VertexTest, PrintWritesName) {
    CaptureStdout();
    Vertex(10, 2).print();
    EXPECT_EQ(GetCapturedStdout(), "10");
}

// ---------------------------------------------------------------- HyperEdge

TEST(HyperEdgeTest, ConstructorStoresVerticesAndId) {
    auto v0 = std::make_shared<Vertex>(0), v1 = std::make_shared<Vertex>(1);
    HyperEdge e({v0, v1}, 7);
    EXPECT_EQ(e.getId(), 7);
    EXPECT_EQ(e.getVertices(), (std::vector<std::shared_ptr<Vertex> >{v0, v1}));
    EXPECT_TRUE(e.isStillExistsing());

    e.setId(3);
    EXPECT_EQ(e.getId(), 3);
}

TEST(HyperEdgeTest, DeleteHyperedgeClearsVerticesAndMarksDeleted) {
    HyperEdge e({std::make_shared<Vertex>(0), std::make_shared<Vertex>(1)}, 0);
    e.deleteHyperedge();
    EXPECT_FALSE(e.isStillExistsing());
    EXPECT_TRUE(e.getVertices().empty());
}

TEST(HyperEdgeTest, PrintWritesVertexNames) {
    HyperEdge e({std::make_shared<Vertex>(5, 0), std::make_shared<Vertex>(6, 1)}, 0);
    CaptureStdout();
    e.print();
    EXPECT_EQ(GetCapturedStdout(), "5 6 \n");
}

// ---------------------------------------------------------------- DirectedHyperEdge

TEST(DirectedHyperEdgeTest, StoresAndChangesHead) {
    auto v0 = std::make_shared<Vertex>(0), v1 = std::make_shared<Vertex>(1);
    auto e = std::make_shared<HyperEdge>(std::vector<std::shared_ptr<Vertex> >{v0, v1}, 0);
    DirectedHyperEdge d(v0, e);
    EXPECT_EQ(d.getHead(), v0);
    EXPECT_EQ(d.getHyperEdge(), e);

    d.setHead(v1);
    EXPECT_EQ(d.getHead(), v1);
}

TEST(DirectedHyperEdgeTest, ChangeUnderlyingEdgeDeletesOldEdge) {
    auto v0 = std::make_shared<Vertex>(0), v1 = std::make_shared<Vertex>(1);
    auto oldEdge = std::make_shared<HyperEdge>(std::vector<std::shared_ptr<Vertex> >{v0, v1}, 0);
    auto newEdge = std::make_shared<HyperEdge>(std::vector<std::shared_ptr<Vertex> >{v0, v1}, 1);
    DirectedHyperEdge d(v0, oldEdge);

    d.changeUnderlyingEdge(newEdge);
    EXPECT_EQ(d.getHyperEdge(), newEdge);
    EXPECT_FALSE(oldEdge->isStillExistsing());
    EXPECT_TRUE(newEdge->isStillExistsing());
}

TEST(DirectedHyperEdgeTest, PrintWritesHeadAndHyperEdge) {
    auto v0 = std::make_shared<Vertex>(0), v1 = std::make_shared<Vertex>(1);
    DirectedHyperEdge d(v1, std::make_shared<HyperEdge>(std::vector<std::shared_ptr<Vertex> >{v0, v1}, 0));
    CaptureStdout();
    d.print();
    EXPECT_EQ(GetCapturedStdout(), "Head: 1\nHyperedge: 0 1 \n");
}

// ---------------------------------------------------------------- DirectedHyperGraph

TEST(DirectedHyperGraphTest, SizeConstructorCreatesIsolatedVertices) {
    DirectedHyperGraph H(3);
    EXPECT_EQ(H.getNumberOfVertices(), 3u);
    EXPECT_EQ(H.getNumberOfEdges(), 0u);
    for (int i = 0; i < 3; i++) {
        EXPECT_EQ(H.getVertex(i)->getName(), i);
        EXPECT_EQ(H.getInDegree(i), 0);
    }
}

TEST(DirectedHyperGraphTest, DefaultConstructorCreatesEmptyGraph) {
    checkDefaultConstructedOnDirtyMemory<DirectedHyperGraph>([](DirectedHyperGraph& H) {
        EXPECT_EQ(H.getNumberOfVertices(), 0u);
    });
}

TEST(DirectedHyperGraphTest, GetVertexAndGetInDegreeThrowOutOfRange) {
    DirectedHyperGraph H(2);
    EXPECT_THROW(H.getVertex(2), std::runtime_error);
    EXPECT_THROW(H.getVertex(-1), std::runtime_error);
    EXPECT_THROW(H.getInDegree(2), std::runtime_error);
    EXPECT_THROW(H.getInDegree(-1), std::runtime_error);
}

TEST(DirectedHyperGraphTest, SimpleGraphConstructorOrientsEdgesTowardsFirstEndpoint) {
    DirectedHyperGraph H(makeGraph(3, {{0, 1}, {1, 2}}));
    EXPECT_EQ(H.getNumberOfVertices(), 3u);
    EXPECT_EQ(H.getNumberOfEdges(), 2u);
    EXPECT_EQ(H.getInDegree(0), 1);
    EXPECT_EQ(H.getInDegree(1), 1);
    EXPECT_EQ(H.getInDegree(2), 0);
}

// Edge (1, 0) lists vertex 1 first: ids must still match the SimpleGraph's vertex indices.
TEST(DirectedHyperGraphTest, SimpleGraphConstructorKeepsVertexIndices) {
    DirectedHyperGraph H(makeGraph(2, {{1, 0}}));
    EXPECT_EQ(H.getVertex(0)->getName(), 0);
    EXPECT_EQ(H.getVertex(1)->getName(), 1);
    EXPECT_EQ(H.getInDegree(1), 1);
    EXPECT_EQ(H.getInDegree(0), 0);
}

TEST(DirectedHyperGraphTest, SimpleGraphConstructorCreatesIsolatedVertices) {
    DirectedHyperGraph H(makeGraph(3, {{0, 1}}));
    EXPECT_EQ(H.getNumberOfVertices(), 3u);
    ASSERT_NO_THROW(H.getVertex(2));
    EXPECT_EQ(H.getVertex(2)->getName(), 2);
}

TEST(DirectedHyperGraphTest, CopyConstructorCopiesVerticesAndEdges) {
    DirectedHyperGraph H(2);
    H.addDirEdge(H.getVertex(0), H.getVertex(1));
    DirectedHyperGraph C(H);
    EXPECT_EQ(C.getNumberOfVertices(), 2u);
    EXPECT_EQ(C.getNumberOfEdges(), 1u);
    EXPECT_EQ(C.getInDegree(0), 1);
}

TEST(DirectedHyperGraphTest, CopyConstructorKeepsVertexNameMap) {
    DirectedHyperGraph H(2);
    DirectedHyperGraph C(H);
    C.insertNewVertex(0);
    EXPECT_THROW(C.getVertex(2), std::runtime_error);
}

TEST(DirectedHyperGraphTest, CopyConstructorMakesIndependentCopy) {
    TestableDirectedHyperGraph H(2);
    H.addDirEdge(H.getVertex(0), H.getVertex(1));
    TestableDirectedHyperGraph C(H);
    C.changeDirection(*C.directedHyperEdges.front(), C.getVertex(1));
    C.getUndirectedHyperEdges()->at(0)->deleteHyperedge();

    EXPECT_EQ(H.directedHyperEdges.front()->getHead(), H.getVertex(0));
    EXPECT_EQ(H.getInDegree(0), 1);
    EXPECT_EQ(countNodes(H.headOf(0)), 1);
    EXPECT_EQ(countNodes(H.headOf(1)), 0);
    EXPECT_TRUE(H.getUndirectedHyperEdges()->at(0)->isStillExistsing());
}

TEST(DirectedHyperGraphTest, InsertNewVertexAddsOnlyUnknownNames) {
    DirectedHyperGraph H(2);
    H.insertNewVertex(1);
    EXPECT_THROW(H.getVertex(2), std::runtime_error);

    H.insertNewVertex(7);
    EXPECT_EQ(H.getVertex(2)->getName(), 7);
    EXPECT_EQ(H.getVertex(2)->getId(), 2);
}

TEST(DirectedHyperGraphTest, InsertNewVertexUpdatesVertexCount) {
    DirectedHyperGraph H(2);
    H.insertNewVertex(1);
    EXPECT_EQ(H.getNumberOfVertices(), 2u);
    H.insertNewVertex(7);
    EXPECT_EQ(H.getNumberOfVertices(), 3u);
}

TEST(DirectedHyperGraphTest, AddDirEdgeCreatesTwoVertexHyperEdge) {
    DirectedHyperGraph H(3);
    H.addDirEdge(H.getVertex(2), H.getVertex(0));
    H.addDirEdge(H.getVertex(2), H.getVertex(1));

    EXPECT_EQ(H.getNumberOfEdges(), 2u);
    EXPECT_EQ(H.getInDegree(2), 2);
    EXPECT_EQ(H.getInDegree(0), 0);
    auto& undirected = *H.getUndirectedHyperEdges();
    ASSERT_EQ(undirected.size(), 2u);
    EXPECT_EQ(undirected[1]->getId(), 1);
    EXPECT_EQ(namesOf(undirected[1]->getVertices()), (std::set<int>{1, 2}));
}

TEST(DirectedHyperGraphTest, AddHyperEdgeRegistersEdgeAtHead) {
    TestableDirectedHyperGraph H(3);
    auto e = std::make_shared<HyperEdge>(
        std::vector<std::shared_ptr<Vertex> >{H.getVertex(0), H.getVertex(1), H.getVertex(2)}, 0);
    H.addHyperEdge(e, H.getVertex(1));

    EXPECT_EQ(H.getNumberOfEdges(), 1u);
    EXPECT_EQ(H.getInDegree(1), 1);
    EXPECT_EQ(H.getUndirectedHyperEdges()->at(0), e);
    ASSERT_EQ(countNodes(H.headOf(1)), 1);
    EXPECT_EQ(H.headOf(1)->getFirst()->getData()->getHyperEdge(), e);
}

TEST(DirectedHyperGraphTest, ChangeDirectionSetsNewHead) {
    TestableDirectedHyperGraph H(2);
    H.addDirEdge(H.getVertex(0), H.getVertex(1));
    DirectedHyperEdge& edge = *H.directedHyperEdges.front();

    H.changeDirection(edge, H.getVertex(1));
    EXPECT_EQ(edge.getHead(), H.getVertex(1));
    EXPECT_EQ(H.getInDegree(1), 1);
}

TEST(DirectedHyperGraphTest, ChangeDirectionMovesEdgeFromOldHead) {
    TestableDirectedHyperGraph H(2);
    H.addDirEdge(H.getVertex(0), H.getVertex(1));
    H.changeDirection(*H.directedHyperEdges.front(), H.getVertex(1));

    EXPECT_EQ(H.getInDegree(0), 0);
    EXPECT_EQ(countNodes(H.headOf(0)), 0);
    ASSERT_EQ(countNodes(H.headOf(1)), 1);
    EXPECT_EQ(H.headOf(1)->getFirst()->getData(), H.directedHyperEdges.front());

    DirectedHyperEdge notInGraph(H.getVertex(0), H.getUndirectedHyperEdges()->at(0));
    EXPECT_THROW(H.changeDirection(notInGraph, H.getVertex(1)), std::runtime_error);
}

TEST(DirectedHyperGraphTest, ReadFromInputReadsHyperEdgeWithHeadFirst) {
    CinRedirect in("1\n2 0 1 -1\n");
    DirectedHyperGraph H(3);
    CaptureStdout();
    H.readFromInput();
    GetCapturedStdout();

    EXPECT_EQ(H.getNumberOfEdges(), 1u);
    EXPECT_EQ(H.getInDegree(2), 1);
    EXPECT_EQ(namesOf(H.getUndirectedHyperEdges()->at(0)->getVertices()), (std::set<int>{0, 1, 2}));
}

TEST(DirectedHyperGraphTest, ReadFromInputRejectsEmptyHyperEdge) {
    CinRedirect in("1\n-1\n");
    DirectedHyperGraph H(3);
    CaptureStdout();
    EXPECT_THROW(H.readFromInput(), int);
    GetCapturedStdout();
    EXPECT_EQ(H.getNumberOfEdges(), 0u);
}

TEST(DirectedHyperGraphTest, PrintListsDirectedEdges) {
    DirectedHyperGraph H(2);
    H.addDirEdge(H.getVertex(1), H.getVertex(0));
    CaptureStdout();
    H.print();
    EXPECT_EQ(GetCapturedStdout(),
              "Number of vertices: 2\nNumber of hyperedges: 1\nEdges:\nHead: 1\nHyperedge: 1 0 \n");
}

TEST(DirectedHyperGraphTest, PrintUndirectedHyperedgesSkipsDeletedOnes) {
    DirectedHyperGraph H(3);
    H.addDirEdge(H.getVertex(0), H.getVertex(1));
    H.addDirEdge(H.getVertex(1), H.getVertex(2));
    H.getUndirectedHyperEdges()->at(0)->deleteHyperedge();

    CaptureStdout();
    H.printUndirectedHyperedges();
    std::string out = GetCapturedStdout();
    EXPECT_EQ(out.find("0 1 \n"), std::string::npos);
    EXPECT_NE(out.find("1 2 \n"), std::string::npos);
}
