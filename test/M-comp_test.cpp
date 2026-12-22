// Unit tests for M-comp.h / M-comp.cpp

#include <gtest/gtest.h>

#include <memory>
#include <set>
#include <string>
#include <vector>

#include "M-comp.h"
#include "test_helpers.h"

namespace {

using testing::internal::CaptureStdout;
using testing::internal::GetCapturedStdout;

const EdgeList kTriangle = {{0, 1}, {1, 2}, {0, 2}};
const EdgeList kK4 = {{0, 1}, {0, 2}, {0, 3}, {1, 2}, {1, 3}, {2, 3}};

// (1,1)-sparsity (graphical matroid) on 3 vertices with the single edge 0-1, oriented into 0.
M_compHyperGraph graphWithEdge01() {
    M_compHyperGraph HG(3, 1, 1);
    HG.addHyperEdge(HG.makeNewHyperEdge({HG.getVertex(0), HG.getVertex(1)}), HG.getVertex(0));
    return HG;
}

}  // namespace

TEST(M_compHyperGraphTest, ConstructorCreatesIsolatedVertices) {
    M_compHyperGraph HG(4, 2, 3);
    EXPECT_EQ(HG.getNumberOfVertices(), 4u);
    EXPECT_EQ(HG.getNumberOfEdges(), 0u);
    EXPECT_EQ(HG.getVertex(3)->getName(), 3);
    EXPECT_EQ(HG.getSimpleGraph().getNumberOfEdges(), 0u);
}

TEST(M_compHyperGraphTest, ConstructorRejectsParametersOutsideZeroLessEllLessTwoK) {
    EXPECT_THROW(M_compHyperGraph(3, 0, 1), int);
    EXPECT_THROW(M_compHyperGraph(3, 2, 0), int);
    EXPECT_THROW(M_compHyperGraph(3, 2, 4), int);
    EXPECT_NO_THROW(M_compHyperGraph(3, 2, 3));
}

TEST(M_compHyperGraphTest, MakeNewHyperEdgeUsesNextIdWithoutAddingIt) {
    M_compHyperGraph HG(3, 1, 1);
    auto e = HG.makeNewHyperEdge({HG.getVertex(0), HG.getVertex(2)});
    EXPECT_EQ(e->getId(), 0);
    EXPECT_EQ(namesOf(e->getVertices()), (std::set<int>{0, 2}));
    EXPECT_TRUE(HG.getUndirectedHyperEdges()->empty());

    HG.addHyperEdge(e, HG.getVertex(0));
    EXPECT_EQ(HG.makeNewHyperEdge({HG.getVertex(1), HG.getVertex(2)})->getId(), 1);
}

TEST(M_compHyperGraphTest, IsRigidComparesSpanningEdgesWithKnMinusEll) {
    EXPECT_TRUE(buildMComp(3, 2, 3, kTriangle).isRigid());
    EXPECT_FALSE(buildMComp(3, 2, 3, {{0, 1}, {1, 2}}).isRigid());
}

TEST(M_compHyperGraphTest, GetTIsEmptyAndReorientsWhenEdgeIsIndependent) {
    M_compHyperGraph HG = graphWithEdge01();
    EXPECT_TRUE(HG.getT(0, 2).empty());
    EXPECT_EQ(HG.getInDegree(0) + HG.getInDegree(2), 0);
    EXPECT_EQ(HG.getInDegree(1), 1);
}

TEST(M_compHyperGraphTest, GetTReturnsTightSetWhenEdgeIsDependent) {
    M_compHyperGraph HG = graphWithEdge01();
    EXPECT_EQ(namesOf(HG.getT(HG.getVertex(0), HG.getVertex(1))), (std::set<int>{0, 1}));

    M_compHyperGraph K4 = buildMComp(4, 2, 3, kK4);
    EXPECT_EQ(namesOf(K4.getT(0, 1)), (std::set<int>{0, 1, 2, 3}));
}

TEST(M_compHyperGraphTest, GetTHyperEdgesMarksTraversedHyperEdges) {
    M_compHyperGraph HG = graphWithEdge01();
    std::vector<bool> used;
    EXPECT_EQ(namesOf(HG.getTHyperEdges(0, 1, used)), (std::set<int>{0, 1}));
    ASSERT_EQ(used.size(), 1u);
    EXPECT_TRUE(used[0]);
}

TEST(M_compHyperGraphTest, MakeMCompHypergraphOfTightGraphHasTrivialComponents) {
    M_compHyperGraph HG = buildMComp(3, 2, 3, kTriangle);
    EXPECT_EQ(HG.getSimpleGraph().getNumberOfEdges(), 3u);
    std::vector<std::set<int> > expected = {{0, 1}, {0, 2}, {1, 2}};
    std::vector<std::set<int> > actual = existingHyperEdges(HG);
    EXPECT_EQ(std::set<std::set<int> >(actual.begin(), actual.end()),
              std::set<std::set<int> >(expected.begin(), expected.end()));
}

TEST(M_compHyperGraphTest, MakeMCompHypergraphMergesRedundantPart) {
    // K4 is (2,3)-redundant: one M-component on all vertices, 5 independent edges.
    M_compHyperGraph K4 = buildMComp(4, 2, 3, kK4);
    EXPECT_EQ(K4.getSimpleGraph().getNumberOfEdges(), 5u);
    EXPECT_EQ(existingHyperEdges(K4), (std::vector<std::set<int> >{{0, 1, 2, 3}}));

    // (1,1): a cycle 0-1-2 with a pendant edge 2-3.
    M_compHyperGraph cycle = buildMComp(4, 1, 1, {{0, 1}, {1, 2}, {0, 2}, {2, 3}});
    std::vector<std::set<int> > actual = existingHyperEdges(cycle);
    EXPECT_EQ(std::set<std::set<int> >(actual.begin(), actual.end()),
              (std::set<std::set<int> >{{0, 1, 2}, {2, 3}}));
}

TEST(M_compHyperGraphTest, PrintWritesParametersAndHyperEdges) {
    M_compHyperGraph HG = buildMComp(2, 2, 3, {{0, 1}});
    CaptureStdout();
    HG.print();
    std::string out = GetCapturedStdout();
    EXPECT_NE(out.find("(k, ell) = (2, 3)"), std::string::npos);
    EXPECT_NE(out.find("0 1 \n"), std::string::npos);
}

TEST(M_compHyperGraphTest, CopyConstructorCopiesState) {
    M_compHyperGraph HG = buildMComp(4, 2, 3, kK4);
    M_compHyperGraph C(HG);
    EXPECT_TRUE(C.isRigid());
    EXPECT_EQ(C.getSimpleGraph().getNumberOfEdges(), 5u);
    EXPECT_EQ(existingHyperEdges(C), existingHyperEdges(HG));
}

// BUG: the copy is shallow (headOf lists and directed edges are shared), so
// re-orienting edges in the copy corrupts the original. RedundHyperGraph(HG)
// relies on this copy constructor.
TEST(M_compHyperGraphTest, BugCopyConstructorSharesOrientationWithOriginal) {
    M_compHyperGraph HG = graphWithEdge01();
    M_compHyperGraph C(HG);
    C.getT(0, 2);  // re-orients 0-1 towards vertex 1 in the copy
    EXPECT_TRUE(HG.getT(0, 2).empty());
}
