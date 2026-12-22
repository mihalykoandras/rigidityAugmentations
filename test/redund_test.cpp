// Unit tests for redund.h / redund.cpp

#include <gtest/gtest.h>

#include <algorithm>
#include <set>
#include <string>
#include <vector>

#include "M-comp.h"
#include "redund.h"
#include "test_helpers.h"

namespace {

using testing::internal::CaptureStdout;
using testing::internal::GetCapturedStdout;

// (1,1)-tight graphs (trees) and a (2,3)-tight graph built by Henneberg 0-extensions.
const EdgeList kPath = {{0, 1}, {1, 2}, {2, 3}};
const EdgeList kStar = {{0, 1}, {0, 2}, {0, 3}};
const EdgeList kLaman7 = {{0, 1}, {1, 2}, {0, 2}, {0, 3}, {1, 3}, {1, 4},
                          {2, 4}, {2, 5}, {3, 5}, {3, 6}, {4, 6}};
const EdgeList kK4MinusEdge = {{0, 1}, {0, 2}, {0, 3}, {1, 2}, {1, 3}};

std::set<std::set<int> > edgeSet(const std::vector<Edge>& edges) {
    std::set<std::set<int> > result;
    for (const Edge& e : edges) result.insert({e.getEdge()[0], e.getEdge()[1]});
    return result;
}

std::vector<Edge> toRedundQuiet(RedundHyperGraph& R) {
    CaptureStdout();
    try {
        std::vector<Edge> F = R.toRedund();
        GetCapturedStdout();
        return F;
    } catch (...) {
        GetCapturedStdout();
        throw;
    }
}

// G + F is M-connected iff its M-component hypergraph is a single hyperedge on all vertices.
bool isMConnectedAfterAdding(int n, unsigned int k, int ell, EdgeList edges, const std::vector<Edge>& F) {
    for (const Edge& f : F) edges.emplace_back(f.getEdge()[0], f.getEdge()[1]);
    M_compHyperGraph HG = buildMComp(n, k, ell, edges);
    std::set<int> all;
    for (int i = 0; i < n; i++) all.insert(i);
    return existingHyperEdges(HG) == std::vector<std::set<int> >{all};
}

}  // namespace

TEST(RedundHyperGraphTest, ConstructorKeepsTheMCompHyperGraph) {
    M_compHyperGraph HG = buildMComp(4, 1, 1, kPath);
    RedundHyperGraph R(HG);
    EXPECT_EQ(R.getNumberOfVertices(), 4u);
    EXPECT_TRUE(R.isRigid());
    EXPECT_EQ(existingHyperEdges(R), existingHyperEdges(HG));
}

TEST(RedundHyperGraphTest, CopyConstructorGivesSameResults) {
    RedundHyperGraph R(buildMComp(4, 1, 1, kStar));
    RedundHyperGraph C(R);
    EXPECT_EQ(namesOf(C.findTransversal()), (std::set<int>{1, 2, 3}));
}

// BUG: the copy shares the edge orientation with the original (shallow
// M_compHyperGraph copy), so using the original first breaks the copy.
TEST(RedundHyperGraphTest, BugCopyIsCorruptedByUsingTheOriginal) {
    RedundHyperGraph R(buildMComp(4, 1, 1, kStar));
    RedundHyperGraph C(R);
    std::set<int> expected = namesOf(R.findTransversal());
    EXPECT_EQ(namesOf(C.findTransversal()), expected);
}

TEST(RedundHyperGraphTest, FindTransversalOfTreeIsItsLeaves) {
    RedundHyperGraph path(buildMComp(4, 1, 1, kPath));
    EXPECT_EQ(namesOf(path.findTransversal()), (std::set<int>{0, 3}));

    RedundHyperGraph star(buildMComp(4, 1, 1, kStar));
    EXPECT_EQ(namesOf(star.findTransversal()), (std::set<int>{1, 2, 3}));
}

TEST(RedundHyperGraphTest, FindTransversalThrowsForNonRigidGraph) {
    RedundHyperGraph R(buildMComp(4, 1, 1, {{0, 1}, {2, 3}}));
    EXPECT_THROW(R.findTransversal(), int);
}

TEST(RedundHyperGraphTest, ToRedundOfTreeConnectsLeavesPairwise) {
    RedundHyperGraph path(buildMComp(4, 1, 1, kPath));
    EXPECT_EQ(edgeSet(toRedundQuiet(path)), (std::set<std::set<int> >{{0, 3}}));

    RedundHyperGraph star(buildMComp(4, 1, 1, kStar));
    std::vector<Edge> F = toRedundQuiet(star);
    EXPECT_EQ(F.size(), 2u);  // ceil(#leaves / 2)
    EXPECT_TRUE(isMConnectedAfterAdding(4, 1, 1, kStar, F));
}

TEST(RedundHyperGraphTest, ToRedundOfLamanGraphMakesItMConnected) {
    RedundHyperGraph R(buildMComp(7, 2, 3, kLaman7));
    std::vector<Edge> F = toRedundQuiet(R);
    EXPECT_EQ(F.size(), 1u);  // vertices 5 and 6 have degree 2, one edge between them suffices
    EXPECT_TRUE(isMConnectedAfterAdding(7, 2, 3, kLaman7, F));
}

TEST(RedundHyperGraphTest, ToRedundThrowsForTooSmallOrNonRigidGraph) {
    RedundHyperGraph small(buildMComp(3, 1, 1, {{0, 1}, {1, 2}}));
    EXPECT_THROW(small.toRedund(), int);

    RedundHyperGraph nonRigid(buildMComp(4, 1, 1, {{0, 1}, {2, 3}}));
    EXPECT_THROW(toRedundQuiet(nonRigid), int);
}

TEST(RedundHyperGraphTest, ToRedundOfSmallGraphAddsMissingEdgeAndWarns) {
    RedundHyperGraph R(buildMComp(4, 2, 3, kK4MinusEdge));  // 4 < k*k + 3
    CaptureStdout();
    std::vector<Edge> F = R.toRedund();
    std::string out = GetCapturedStdout();
    EXPECT_EQ(edgeSet(F), (std::set<std::set<int> >{{2, 3}}));
    EXPECT_NE(out.find("Few vertices"), std::string::npos);
}
