#include "WeightedGraph.h"
#include "tests/TestUtils.h"

#include <algorithm>
#include <chrono>
#include <climits>
#include <cstddef>
#include <random>
#include <vector>

static WeightedGraph makeGraph(int vertices)
{
  WeightedGraph g;
  for (int i = 0; i < vertices; ++i) CHECK(g.addVertex() == i);
  return g;
}

static std::vector<long long> referenceTimes(const WeightedGraph& g, int vertices, int source)
{
  std::vector<long long> dist(vertices, -1);
  if (source < 0 || source >= vertices) return dist;
  dist[source] = 0;
  for (int round = 0; round + 1 < vertices; ++round)
  {
    bool changed = false;
    for (int u = 0; u < vertices; ++u)
    {
      if (dist[u] < 0) continue;
      const std::vector<Edge> out = g.neighbors(u);
      for (std::size_t i = 0; i < out.size(); ++i)
      {
        const long long candidate = dist[u] + out[i].minutes;
        if (dist[out[i].to] != -1 && dist[out[i].to] <= candidate) continue;
        dist[out[i].to] = candidate;
        changed = true;
      }
    }
    if (!changed) break;
  }
  return dist;
}

static void checkWalk(const WeightedGraph& g, const std::vector<int>& path, long long total)
{
  CHECK(path.size() >= 2);
  std::vector<long long> sums(1, 0);
  for (std::size_t i = 1; i < path.size(); ++i)
  {
    const std::vector<Edge> out = g.neighbors(path[i - 1]);
    std::vector<long long> next;
    for (std::size_t j = 0; j < out.size(); ++j)
    {
      if (out[j].to != path[i]) continue;
      for (std::size_t k = 0; k < sums.size(); ++k) next.push_back(sums[k] + out[j].minutes);
    }
    CHECK(!next.empty());
    std::sort(next.begin(), next.end());
    next.erase(std::unique(next.begin(), next.end()), next.end());
    sums = next;
  }
  bool matched = false;
  for (std::size_t i = 0; i < sums.size(); ++i)
    if (sums[i] == total) matched = true;
  CHECK(matched);
}

static void checkPath(const WeightedGraph& g, const PathResult& p, int source, int target, long long expected)
{
  CHECK(p.reachable());
  CHECK(p.totalMinutes == expected);
  CHECK(p.vertices.front() == source);
  CHECK(p.vertices.back() == target);
  std::vector<int> sorted = p.vertices;
  std::sort(sorted.begin(), sorted.end());
  CHECK(std::unique(sorted.begin(), sorted.end()) == sorted.end());
  if (p.vertices.size() >= 2) checkWalk(g, p.vertices, p.totalMinutes);
}

int main(int argc, char* argv[])
{
  PublicTestSuite suite("Q4 - Dijkstra Shortest Travel Time (extra)");

  suite.add("Empty graph has no vertex at all", [] {
    WeightedGraph empty;
    const PathResult p = empty.dijkstra(0, 0);
    CHECK(!p.reachable());
    CHECK(p.totalMinutes == -1);
    CHECK(empty.shortestTimesFrom(0).empty());
    CHECK(empty.shortestTimesFrom(-1).empty());
  });

  suite.add("Source equals target ignores outgoing edges", [] {
    WeightedGraph g = makeGraph(3);
    CHECK(g.addEdge(0, 1, 4, 1));
    CHECK(g.addEdge(0, 2, 9, 1));
    const PathResult p = g.dijkstra(0, 0);
    CHECK(p.vertices == std::vector<int>({0}));
    CHECK(p.totalMinutes == 0);
    const PathResult q = g.dijkstra(2, 2);
    CHECK(q.vertices == std::vector<int>({2}));
    CHECK(q.totalMinutes == 0);
  });

  suite.add("Invalid endpoints are rejected in both positions", [] {
    WeightedGraph g = makeGraph(3);
    CHECK(g.addEdge(0, 1, 2, 1));
    const int bad[] = {-1, 3, INT_MAX, INT_MIN};
    for (int i = 0; i < 4; ++i)
    {
      const PathResult from = g.dijkstra(bad[i], 1);
      CHECK(from.vertices.empty());
      CHECK(from.totalMinutes == -1);
      const PathResult to = g.dijkstra(0, bad[i]);
      CHECK(to.vertices.empty());
      CHECK(to.totalMinutes == -1);
    }
    const PathResult both = g.dijkstra(-1, -1);
    CHECK(both.vertices.empty());
    CHECK(both.totalMinutes == -1);
  });

  suite.add("Fewer minutes wins over fewer segments", [] {
    WeightedGraph g = makeGraph(4);
    CHECK(g.addEdge(0, 3, 9, 1));
    CHECK(g.addEdge(0, 1, 2, 2));
    CHECK(g.addEdge(1, 2, 1, 2));
    CHECK(g.addEdge(2, 3, 1, 2));
    checkPath(g, g.dijkstra(0, 3), 0, 3, 4);
  });

  suite.add("Parallel edges: total is a legal sum of the traversed edges", [] {
    WeightedGraph g = makeGraph(3);
    CHECK(g.addEdge(0, 1, 5, 1));
    CHECK(g.addEdge(0, 1, 7, 2));
    CHECK(g.addEdge(0, 1, 100, 3));
    CHECK(g.addEdge(1, 2, 3, 4));
    CHECK(g.addEdge(1, 2, 9, 5));
    const PathResult p = g.dijkstra(0, 2);
    CHECK(p.vertices == std::vector<int>({0, 1, 2}));
    CHECK(p.totalMinutes == 8);
    checkWalk(g, p.vertices, p.totalMinutes);
  });

  suite.add("Re-adding a route updates the weight Dijkstra sees", [] {
    WeightedGraph g = makeGraph(2);
    CHECK(g.addEdge(0, 1, 9, 1));
    CHECK(g.addEdge(0, 1, 4, 2));
    CHECK(g.dijkstra(0, 1).totalMinutes == 4);
    CHECK(g.addEdge(0, 1, 1, 1));
    CHECK(g.dijkstra(0, 1).totalMinutes == 1);
    CHECK(g.shortestTimesFrom(0)[1] == 1);
  });

  suite.add("A late improvement replaces the queued parent", [] {
    WeightedGraph g = makeGraph(4);
    CHECK(g.addEdge(0, 1, 10, 0));
    CHECK(g.addEdge(0, 2, 8, 1));
    CHECK(g.addEdge(2, 1, 1, 2));
    CHECK(g.addEdge(1, 3, 2, 3));
    const PathResult p = g.dijkstra(0, 3);
    CHECK(p.totalMinutes == 11);
    CHECK(p.vertices == std::vector<int>({0, 2, 1, 3}));
  });

  suite.add("Directed edges are not followed backwards", [] {
    WeightedGraph g = makeGraph(2);
    CHECK(g.addEdge(1, 0, 4, 0));
    CHECK(!g.dijkstra(0, 1).reachable());
    CHECK(g.dijkstra(1, 0).totalMinutes == 4);
  });

  suite.add("One-to-all agrees with the path query for every pair", [] {
    WeightedGraph g = makeGraph(6);
    CHECK(g.addEdge(0, 1, 3, 1));
    CHECK(g.addEdge(0, 2, 40, 2));
    CHECK(g.addEdge(1, 3, 2, 1));
    CHECK(g.addEdge(2, 3, 1, 2));
    CHECK(g.addEdge(3, 4, 7, 3));
    CHECK(g.addEdge(4, 5, 1, 3));
    CHECK(g.addEdge(5, 3, 6, 4));
    CHECK(g.addEdge(2, 5, 100, 5));
    for (int s = 0; s < 6; ++s)
    {
      const std::vector<long long> dist = g.shortestTimesFrom(s);
      CHECK(dist.size() == 6);
      CHECK(dist[s] == 0);
      for (int t = 0; t < 6; ++t)
      {
        const PathResult p = g.dijkstra(s, t);
        if (dist[t] < 0)
        {
          CHECK(!p.reachable());
          CHECK(p.totalMinutes == -1);
          continue;
        }
        checkPath(g, p, s, t, dist[t]);
        if (t != s) CHECK(dist[t] > 0);
      }
    }
  });

  suite.add("Invalid source still returns one distance per vertex", [] {
    WeightedGraph g = makeGraph(5);
    CHECK(g.addEdge(0, 1, 2, 0));
    const int bad[] = {-1, 5, INT_MAX, INT_MIN};
    for (int i = 0; i < 4; ++i)
    {
      const std::vector<long long> dist = g.shortestTimesFrom(bad[i]);
      CHECK(dist == std::vector<long long>(5, -1));
    }
  });

  suite.add("Disconnected components stay at minus one", [] {
    WeightedGraph g = makeGraph(6);
    CHECK(g.addEdge(0, 1, 2, 0));
    CHECK(g.addEdge(1, 2, 2, 0));
    CHECK(g.addEdge(3, 4, 2, 0));
    CHECK(g.addEdge(4, 5, 2, 0));
    const std::vector<long long> dist = g.shortestTimesFrom(0);
    CHECK(dist[0] == 0);
    CHECK(dist[1] == 2);
    CHECK(dist[2] == 4);
    CHECK(dist[3] == -1);
    CHECK(dist[4] == -1);
    CHECK(dist[5] == -1);
    CHECK(!g.dijkstra(0, 5).reachable());
    CHECK(g.dijkstra(3, 5).totalMinutes == 4);
  });

  suite.add("Large travel times do not overflow an int accumulator", [] {
    WeightedGraph g = makeGraph(6);
    for (int i = 0; i < 5; ++i) CHECK(g.addEdge(i, i + 1, INT_MAX, 0));
    const PathResult p = g.dijkstra(0, 5);
    CHECK(p.vertices.size() == 6);
    CHECK(p.totalMinutes == 5LL * INT_MAX);
    CHECK(g.shortestTimesFrom(0)[5] == 5LL * INT_MAX);
  });

  suite.add("Repeated queries leave the graph untouched", [] {
    WeightedGraph g = makeGraph(5);
    CHECK(g.addEdge(0, 1, 3, 1));
    CHECK(g.addEdge(1, 2, 4, 1));
    CHECK(g.addEdge(0, 2, 30, 2));
    CHECK(g.addEdge(2, 3, 5, 3));
    CHECK(g.addEdge(3, 4, 6, 3));
    std::vector<std::vector<Edge>> before;
    for (int i = 0; i < 5; ++i) before.push_back(g.neighbors(i));
    for (int repeat = 0; repeat < 200; ++repeat)
    {
      g.dijkstra(0, 4);
      g.dijkstra(4, 0);
      g.shortestTimesFrom(2);
    }
    for (int i = 0; i < 5; ++i)
    {
      const std::vector<Edge> after = g.neighbors(i);
      CHECK(after.size() == before[i].size());
      for (std::size_t j = 0; j < after.size(); ++j)
      {
        CHECK(after[j].to == before[i][j].to);
        CHECK(after[j].minutes == before[i][j].minutes);
        CHECK(after[j].routeId == before[i][j].routeId);
      }
    }
  });

  suite.add("Randomized differential against a Bellman-Ford reference", [] {
    std::mt19937 rng(20261130u);
    for (int round = 0; round < 120; ++round)
    {
      WeightedGraph g = makeGraph(8);
      for (int e = 0; e < 15; ++e)
      {
        const int from = static_cast<int>(rng() % 8);
        const int to = static_cast<int>(rng() % 8);
        const int minutes = static_cast<int>(rng() % 20) + 1;
        const int routeId = static_cast<int>(rng() % 3);
        g.addEdge(from, to, minutes, routeId);
      }
      for (int s = 0; s < 8; ++s)
      {
        const std::vector<long long> expected = referenceTimes(g, 8, s);
        const std::vector<long long> dist = g.shortestTimesFrom(s);
        CHECK(dist == expected);
        for (int t = 0; t < 8; ++t)
        {
          const PathResult p = g.dijkstra(s, t);
          if (expected[t] < 0)
          {
            CHECK(!p.reachable());
            CHECK(p.totalMinutes == -1);
            continue;
          }
          checkPath(g, p, s, t, expected[t]);
        }
      }
    }
  });

  suite.add("Deep chain of 5000 vertices reconstructs in order", [] {
    const int vertices = 5000;
    WeightedGraph g = makeGraph(vertices);
    for (int i = 0; i + 1 < vertices; ++i) CHECK(g.addEdge(i, i + 1, 2, i % 5));
    const PathResult p = g.dijkstra(0, vertices - 1);
    CHECK(p.vertices.size() == static_cast<std::size_t>(vertices));
    bool ordered = true;
    for (int i = 0; i < vertices; ++i)
      if (p.vertices[i] != i) ordered = false;
    CHECK(ordered);
    CHECK(p.totalMinutes == 2LL * (vertices - 1));
    CHECK(g.shortestTimesFrom(vertices - 1)[0] == -1);
  });

  suite.add("Dense graph of 2000 vertices answers 100 queries quickly", [] {
    const int vertices = 2000;
    WeightedGraph g = makeGraph(vertices);
    for (int i = 0; i < vertices; ++i)
    {
      CHECK(g.addEdge(i, (i + 1) % vertices, 1 + i % 7, 0));
      CHECK(g.addEdge(i, (i + 7) % vertices, 1 + i % 11, 1));
      CHECK(g.addEdge(i, (i + 13) % vertices, 1 + i % 13, 2));
    }
    const std::vector<long long> expected = referenceTimes(g, vertices, 0);
    CHECK(expected[vertices - 1] > 0);
    const auto start = std::chrono::steady_clock::now();
    for (int repeat = 0; repeat < 100; ++repeat)
    {
      const PathResult p = g.dijkstra(0, vertices - 1);
      CHECK(p.totalMinutes == expected[vertices - 1]);
      CHECK(p.vertices.front() == 0);
      CHECK(p.vertices.back() == vertices - 1);
    }
    const double elapsed =
        std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
    CHECK(elapsed < 2000.0);
  });

  return suite.run(argc, argv);
}
