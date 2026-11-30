#include "WeightedGraph.h"
#include "tests/TestUtils.h"

#include <chrono>
#include <climits>
#include <cstddef>
#include <map>
#include <random>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

typedef std::tuple<int, int, int> Triple;
typedef std::map<Triple, int> EdgeModel;

static WeightedGraph makeGraph(int vertices)
{
  WeightedGraph g;
  for (int i = 0; i < vertices; ++i) CHECK(g.addVertex() == i);
  return g;
}

static std::map<std::pair<int, int>, int> outgoing(const std::vector<Edge>& edges)
{
  std::map<std::pair<int, int>, int> result;
  for (std::size_t i = 0; i < edges.size(); ++i)
    result[std::make_pair(edges[i].to, edges[i].routeId)] = edges[i].minutes;
  return result;
}

static void checkAgainstModel(const WeightedGraph& g, const EdgeModel& model, int vertices)
{
  for (int from = 0; from < vertices; ++from)
  {
    const std::vector<Edge> edges = g.neighbors(from);
    std::map<std::pair<int, int>, int> expected;
    for (EdgeModel::const_iterator it = model.begin(); it != model.end(); ++it)
      if (std::get<0>(it->first) == from)
        expected[std::make_pair(std::get<1>(it->first), std::get<2>(it->first))] = it->second;
    CHECK(edges.size() == expected.size());
    CHECK(outgoing(edges) == expected);
  }
}

int main(int argc, char* argv[])
{
  PublicTestSuite suite("Q2 - Directed Weighted Graph (extra)");

  suite.add("Vertex indices follow insertion order", [] {
    WeightedGraph g;
    for (int i = 0; i < 50; ++i)
    {
      CHECK(g.addVertex() == i);
      CHECK(g.neighbors(i).empty());
    }
  });

  suite.add("Edges point one way only", [] {
    WeightedGraph g = makeGraph(3);
    CHECK(g.addEdge(0, 1, 5, 1));
    CHECK(g.addEdge(1, 2, 6, 1));
    CHECK(g.neighbors(1).size() == 1);
    CHECK(g.neighbors(1)[0].to == 2);
    CHECK(g.neighbors(2).empty());
    CHECK(g.addEdge(2, 0, 7, 1));
    CHECK(g.neighbors(0).size() == 1);
    CHECK(g.neighbors(0)[0].to == 1);
  });

  suite.add("Invalid endpoints are rejected without touching the graph", [] {
    WeightedGraph g = makeGraph(2);
    CHECK(g.addEdge(0, 1, 5, 1));
    CHECK(!g.addEdge(-1, 1, 5, 1));
    CHECK(!g.addEdge(0, -1, 5, 1));
    CHECK(!g.addEdge(2, 1, 5, 1));
    CHECK(!g.addEdge(0, 2, 5, 1));
    CHECK(!g.addEdge(INT_MAX, 0, 5, 1));
    CHECK(!g.addEdge(0, INT_MIN, 5, 1));
    CHECK(g.neighbors(0).size() == 1);
    CHECK(g.neighbors(0)[0].minutes == 5);
  });

  suite.add("Self loops are rejected", [] {
    WeightedGraph g = makeGraph(3);
    CHECK(!g.addEdge(0, 0, 5, 1));
    CHECK(!g.addEdge(2, 2, 1, 0));
    CHECK(!g.addEdge(1, 1, INT_MAX, INT_MAX));
    for (int i = 0; i < 3; ++i) CHECK(g.neighbors(i).empty());
  });

  suite.add("Non-positive minutes are rejected, INT_MAX is accepted", [] {
    WeightedGraph g = makeGraph(2);
    CHECK(!g.addEdge(0, 1, 0, 1));
    CHECK(!g.addEdge(0, 1, -1, 1));
    CHECK(!g.addEdge(0, 1, INT_MIN, 1));
    CHECK(g.neighbors(0).empty());
    CHECK(g.addEdge(0, 1, INT_MAX, 1));
    CHECK(g.neighbors(0).size() == 1);
    CHECK(g.neighbors(0)[0].minutes == INT_MAX);
  });

  suite.add("Negative route IDs are rejected, zero and INT_MAX accepted", [] {
    WeightedGraph g = makeGraph(2);
    CHECK(!g.addEdge(0, 1, 5, -1));
    CHECK(!g.addEdge(0, 1, 5, INT_MIN));
    CHECK(g.neighbors(0).empty());
    CHECK(g.addEdge(0, 1, 5, 0));
    CHECK(g.addEdge(0, 1, 6, INT_MAX));
    CHECK(g.neighbors(0).size() == 2);
  });

  suite.add("Same from-to-route triple updates in place", [] {
    WeightedGraph g = makeGraph(2);
    CHECK(g.addEdge(0, 1, 4, 2));
    CHECK(g.addEdge(0, 1, 9, 2));
    CHECK(g.addEdge(0, 1, 1, 2));
    const std::vector<Edge> edges = g.neighbors(0);
    CHECK(edges.size() == 1);
    CHECK(edges[0].to == 1);
    CHECK(edges[0].routeId == 2);
    CHECK(edges[0].minutes == 1);
  });

  suite.add("A rejected update leaves the stored edge untouched", [] {
    WeightedGraph g = makeGraph(2);
    CHECK(g.addEdge(0, 1, 5, 1));
    CHECK(!g.addEdge(0, 1, -3, 1));
    CHECK(!g.addEdge(0, 1, 0, 1));
    CHECK(!g.addEdge(0, 1, 7, -1));
    const std::vector<Edge> edges = g.neighbors(0);
    CHECK(edges.size() == 1);
    CHECK(edges[0].minutes == 5);
  });

  suite.add("Different route IDs create parallel edges", [] {
    WeightedGraph g = makeGraph(2);
    CHECK(g.addEdge(0, 1, 4, 2));
    CHECK(g.addEdge(0, 1, 7, 3));
    CHECK(g.addEdge(0, 1, 11, 9));
    const std::vector<Edge> edges = g.neighbors(0);
    CHECK(edges.size() == 3);
    const std::map<std::pair<int, int>, int> byRoute = outgoing(edges);
    CHECK(byRoute.size() == 3);
    CHECK(byRoute.at(std::make_pair(1, 2)) == 4);
    CHECK(byRoute.at(std::make_pair(1, 3)) == 7);
    CHECK(byRoute.at(std::make_pair(1, 9)) == 11);
  });

  suite.add("Updating one parallel edge leaves the others alone", [] {
    WeightedGraph g = makeGraph(2);
    CHECK(g.addEdge(0, 1, 4, 2));
    CHECK(g.addEdge(0, 1, 7, 3));
    CHECK(g.addEdge(0, 1, 30, 2));
    const std::map<std::pair<int, int>, int> byRoute = outgoing(g.neighbors(0));
    CHECK(byRoute.size() == 2);
    CHECK(byRoute.at(std::make_pair(1, 2)) == 30);
    CHECK(byRoute.at(std::make_pair(1, 3)) == 7);
  });

  suite.add("Same route to different destinations stays separate", [] {
    WeightedGraph g = makeGraph(3);
    CHECK(g.addEdge(0, 1, 5, 7));
    CHECK(g.addEdge(0, 2, 6, 7));
    const std::vector<Edge> edges = g.neighbors(0);
    CHECK(edges.size() == 2);
    const std::map<std::pair<int, int>, int> byTarget = outgoing(edges);
    CHECK(byTarget.at(std::make_pair(1, 7)) == 5);
    CHECK(byTarget.at(std::make_pair(2, 7)) == 6);
  });

  suite.add("neighbors returns an independent copy", [] {
    WeightedGraph g = makeGraph(2);
    CHECK(g.addEdge(0, 1, 5, 1));
    std::vector<Edge> copy = g.neighbors(0);
    copy[0].minutes = 999;
    copy[0].to = 0;
    copy.push_back(Edge(0, 1, 1));
    const std::vector<Edge> fresh = g.neighbors(0);
    CHECK(fresh.size() == 1);
    CHECK(fresh[0].to == 1);
    CHECK(fresh[0].minutes == 5);
    CHECK(fresh[0].routeId == 1);
  });

  suite.add("Outgoing lists stay isolated per source", [] {
    WeightedGraph g = makeGraph(5);
    CHECK(g.addEdge(0, 1, 1, 0));
    CHECK(g.addEdge(0, 2, 1, 0));
    CHECK(g.addEdge(0, 3, 1, 0));
    CHECK(g.addEdge(4, 0, 1, 0));
    CHECK(g.neighbors(0).size() == 3);
    CHECK(g.neighbors(1).empty());
    CHECK(g.neighbors(2).empty());
    CHECK(g.neighbors(3).empty());
    CHECK(g.neighbors(4).size() == 1);
  });

  suite.add("Adding vertices later keeps old edges and indices", [] {
    WeightedGraph g = makeGraph(2);
    CHECK(g.addEdge(0, 1, 5, 1));
    CHECK(g.addVertex() == 2);
    CHECK(g.neighbors(2).empty());
    CHECK(g.neighbors(0).size() == 1);
    CHECK(g.neighbors(0)[0].to == 1);
    CHECK(g.addEdge(1, 2, 3, 1));
    CHECK(g.neighbors(1).size() == 1);
  });

  suite.add("Randomized differential against a std::map model", [] {
    WeightedGraph g = makeGraph(6);
    int vertices = 6;
    EdgeModel model;
    std::mt19937 rng(20261129u);
    for (int step = 0; step < 3000; ++step)
    {
      if (rng() % 20 == 0 && vertices < 12)
      {
        CHECK(g.addVertex() == vertices);
        ++vertices;
      }
      if (rng() % 5 == 0)
      {
        const int from = static_cast<int>(rng() % 14) - 2;
        const std::vector<Edge> edges = g.neighbors(from);
        std::map<std::pair<int, int>, int> expected;
        for (EdgeModel::const_iterator it = model.begin(); it != model.end(); ++it)
          if (std::get<0>(it->first) == from)
            expected[std::make_pair(std::get<1>(it->first), std::get<2>(it->first))] = it->second;
        CHECK(edges.size() == expected.size());
        CHECK(outgoing(edges) == expected);
        continue;
      }
      const int from = static_cast<int>(rng() % 14) - 2;
      const int to = static_cast<int>(rng() % 14) - 2;
      const int minutes = static_cast<int>(rng() % 7) - 1;
      const int routeId = static_cast<int>(rng() % 5) - 1;
      const bool valid = from >= 0 && from < vertices && to >= 0 && to < vertices &&
                         from != to && minutes > 0 && routeId >= 0;
      CHECK(g.addEdge(from, to, minutes, routeId) == valid);
      if (valid) model[Triple(from, to, routeId)] = minutes;
    }
    checkAgainstModel(g, model, vertices);
  });

  suite.add("200000 edges on 1000 vertices stay fast", [] {
    WeightedGraph g = makeGraph(1000);
    const auto start = std::chrono::steady_clock::now();
    for (int i = 0; i < 200000; ++i)
    {
      const int from = i % 1000;
      const int batch = i / 1000;
      CHECK(g.addEdge(from, (batch + from + 1) % 1000, batch % 97 + 1, batch % 50));
    }
    const auto elapsed = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
    CHECK(elapsed < 3000.0);
    std::size_t total = 0;
    for (int i = 0; i < 1000; ++i) total += g.neighbors(i).size();
    CHECK(total == 200000);
  });

  return suite.run(argc, argv);
}
