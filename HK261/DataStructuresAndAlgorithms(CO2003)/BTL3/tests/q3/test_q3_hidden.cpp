#include "WeightedGraph.h"
#include "tests/TestUtils.h"

#include <algorithm>
#include <chrono>
#include <climits>
#include <cstddef>
#include <queue>
#include <random>
#include <vector>

static WeightedGraph makeGraph(int vertices)
{
  WeightedGraph g;
  for (int i = 0; i < vertices; ++i) CHECK(g.addVertex() == i);
  return g;
}

static int hopDistance(const WeightedGraph& g, int vertices, int source, int target)
{
  std::vector<int> dist(vertices, -1);
  std::queue<int> pending;
  dist[source] = 0;
  pending.push(source);
  while (!pending.empty())
  {
    const int u = pending.front();
    pending.pop();
    const std::vector<Edge> out = g.neighbors(u);
    for (std::size_t i = 0; i < out.size(); ++i)
    {
      if (dist[out[i].to] != -1) continue;
      dist[out[i].to] = dist[u] + 1;
      pending.push(out[i].to);
    }
  }
  return dist[target];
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

int main(int argc, char* argv[])
{
  PublicTestSuite suite("Q3 - BFS Path Reconstruction (extra)");

  suite.add("Empty graph rejects index 0 even when source equals target", [] {
    WeightedGraph empty;
    const PathResult p = empty.bfs(0, 0);
    CHECK(p.vertices.empty());
    CHECK(p.totalMinutes == -1);
    WeightedGraph g = makeGraph(3);
    const PathResult q = g.bfs(0, 0);
    CHECK(q.vertices == std::vector<int>({0}));
    CHECK(q.totalMinutes == 0);
  });

  suite.add("Source equals target ignores outgoing edges", [] {
    WeightedGraph g = makeGraph(3);
    CHECK(g.addEdge(0, 1, 4, 1));
    CHECK(g.addEdge(0, 2, 9, 1));
    const PathResult p = g.bfs(0, 0);
    CHECK(p.vertices == std::vector<int>({0}));
    CHECK(p.totalMinutes == 0);
    const PathResult q = g.bfs(2, 2);
    CHECK(q.vertices == std::vector<int>({2}));
    CHECK(q.totalMinutes == 0);
  });

  suite.add("One edge always beats a cheap chain", [] {
    WeightedGraph g = makeGraph(4);
    CHECK(g.addEdge(0, 3, 500, 1));
    CHECK(g.addEdge(0, 1, 1, 2));
    CHECK(g.addEdge(1, 2, 1, 2));
    CHECK(g.addEdge(2, 3, 1, 2));
    const PathResult p = g.bfs(0, 3);
    CHECK(p.vertices == std::vector<int>({0, 3}));
    CHECK(p.totalMinutes == 500);
  });

  suite.add("Path length equals hop distance for every ordered pair", [] {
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
      for (int t = 0; t < 6; ++t)
      {
        const PathResult p = g.bfs(s, t);
        const int expected = hopDistance(g, 6, s, t);
        if (s == t)
        {
          CHECK(p.vertices == std::vector<int>({s}));
          CHECK(p.totalMinutes == 0);
          continue;
        }
        if (expected < 0)
        {
          CHECK(p.vertices.empty());
          CHECK(p.totalMinutes == -1);
          continue;
        }
        CHECK(static_cast<int>(p.vertices.size()) - 1 == expected);
        CHECK(p.vertices.front() == s);
        CHECK(p.vertices.back() == t);
        checkWalk(g, p.vertices, p.totalMinutes);
      }
    }
  });

  suite.add("Unreachable returns exactly an empty vector and -1", [] {
    WeightedGraph g = makeGraph(3);
    CHECK(g.addEdge(0, 1, 2, 1));
    const PathResult p = g.bfs(0, 2);
    CHECK(p.vertices.empty());
    CHECK(p.totalMinutes == -1);
    const PathResult q = g.bfs(2, 0);
    CHECK(q.vertices.empty());
    CHECK(q.totalMinutes == -1);
  });

  suite.add("Invalid endpoints return an empty vector and -1", [] {
    WeightedGraph g = makeGraph(3);
    CHECK(g.addEdge(0, 1, 2, 1));
    const int bad[] = {-1, 3, INT_MAX, INT_MIN};
    for (int i = 0; i < 4; ++i)
    {
      const PathResult from = g.bfs(bad[i], 1);
      CHECK(from.vertices.empty());
      CHECK(from.totalMinutes == -1);
      const PathResult to = g.bfs(0, bad[i]);
      CHECK(to.vertices.empty());
      CHECK(to.totalMinutes == -1);
    }
    const PathResult both = g.bfs(-1, -1);
    CHECK(both.vertices.empty());
    CHECK(both.totalMinutes == -1);
  });

  suite.add("totalMinutes is one of the sums of the traversed parallel edges", [] {
    WeightedGraph g = makeGraph(3);
    CHECK(g.addEdge(0, 1, 5, 1));
    CHECK(g.addEdge(0, 1, 7, 2));
    CHECK(g.addEdge(0, 1, 100, 3));
    CHECK(g.addEdge(1, 2, 3, 4));
    CHECK(g.addEdge(1, 2, 9, 5));
    const PathResult p = g.bfs(0, 2);
    CHECK(p.vertices == std::vector<int>({0, 1, 2}));
    checkWalk(g, p.vertices, p.totalMinutes);
    const bool legal = p.totalMinutes == 8 || p.totalMinutes == 14 ||
                       p.totalMinutes == 103 || p.totalMinutes == 109;
    CHECK(legal);
  });

  suite.add("A single parallel edge wins in one hop", [] {
    WeightedGraph g = makeGraph(2);
    CHECK(g.addEdge(0, 1, 60, 1));
    CHECK(g.addEdge(0, 1, 2, 2));
    CHECK(g.addEdge(0, 1, 30, 3));
    const PathResult p = g.bfs(0, 1);
    CHECK(p.vertices == std::vector<int>({0, 1}));
    const bool legal = p.totalMinutes == 2 || p.totalMinutes == 30 || p.totalMinutes == 60;
    CHECK(legal);
  });

  suite.add("Large travel times do not overflow an int accumulator", [] {
    WeightedGraph g = makeGraph(6);
    for (int i = 0; i < 5; ++i) CHECK(g.addEdge(i, i + 1, INT_MAX, 0));
    const PathResult p = g.bfs(0, 5);
    CHECK(p.vertices.size() == 6);
    CHECK(p.totalMinutes == 5LL * INT_MAX);
  });

  suite.add("A cycle around the target does not trap the search", [] {
    WeightedGraph g = makeGraph(5);
    CHECK(g.addEdge(0, 1, 1, 0));
    CHECK(g.addEdge(1, 2, 1, 0));
    CHECK(g.addEdge(2, 1, 1, 1));
    CHECK(g.addEdge(2, 3, 1, 0));
    CHECK(g.addEdge(3, 2, 1, 1));
    CHECK(g.addEdge(3, 4, 1, 0));
    const PathResult p = g.bfs(0, 4);
    CHECK(p.vertices == std::vector<int>({0, 1, 2, 3, 4}));
    CHECK(p.totalMinutes == 4);
  });

  suite.add("Disconnected components never leak into a result", [] {
    WeightedGraph g = makeGraph(6);
    CHECK(g.addEdge(0, 1, 2, 0));
    CHECK(g.addEdge(1, 2, 2, 0));
    CHECK(g.addEdge(3, 4, 2, 0));
    CHECK(g.addEdge(4, 5, 2, 0));
    const PathResult inside = g.bfs(0, 2);
    CHECK(inside.vertices.size() == 3);
    CHECK(inside.totalMinutes == 4);
    const PathResult across = g.bfs(0, 5);
    CHECK(across.vertices.empty());
    CHECK(across.totalMinutes == -1);
  });

  suite.add("Either branch of a diamond is accepted", [] {
    WeightedGraph g = makeGraph(4);
    CHECK(g.addEdge(0, 1, 2, 0));
    CHECK(g.addEdge(0, 2, 50, 1));
    CHECK(g.addEdge(1, 3, 60, 2));
    CHECK(g.addEdge(2, 3, 1, 3));
    const PathResult p = g.bfs(0, 3);
    CHECK(p.vertices.size() == 3);
    CHECK(p.vertices.front() == 0);
    CHECK(p.vertices.back() == 3);
    const bool viaOne = p.vertices[1] == 1 && p.totalMinutes == 62;
    const bool viaTwo = p.vertices[1] == 2 && p.totalMinutes == 51;
    CHECK(viaOne || viaTwo);
  });

  suite.add("A source without outgoing edges has no path", [] {
    WeightedGraph g = makeGraph(3);
    CHECK(g.addEdge(1, 0, 4, 0));
    CHECK(g.addEdge(2, 0, 4, 0));
    const PathResult p = g.bfs(0, 2);
    CHECK(p.vertices.empty());
    CHECK(p.totalMinutes == -1);
    const PathResult back = g.bfs(1, 0);
    CHECK(back.vertices == std::vector<int>({1, 0}));
    CHECK(back.totalMinutes == 4);
  });

  suite.add("Deep chain of 5000 vertices reconstructs in order", [] {
    const int vertices = 5000;
    WeightedGraph g = makeGraph(vertices);
    for (int i = 0; i + 1 < vertices; ++i) CHECK(g.addEdge(i, i + 1, 2, i % 5));
    const PathResult p = g.bfs(0, vertices - 1);
    CHECK(p.vertices.size() == static_cast<std::size_t>(vertices));
    bool ordered = true;
    for (int i = 0; i < vertices; ++i)
      if (p.vertices[i] != i) ordered = false;
    CHECK(ordered);
    CHECK(p.totalMinutes == 2LL * (vertices - 1));
  });

  suite.add("Randomized differential against a reference BFS", [] {
    std::mt19937 rng(20261130u);
    for (int round = 0; round < 150; ++round)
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
        for (int t = 0; t < 8; ++t)
        {
          const PathResult p = g.bfs(s, t);
          const int expected = hopDistance(g, 8, s, t);
          if (s == t)
          {
            CHECK(p.vertices == std::vector<int>({s}));
            CHECK(p.totalMinutes == 0);
            continue;
          }
          if (expected < 0)
          {
            CHECK(p.vertices.empty());
            CHECK(p.totalMinutes == -1);
            continue;
          }
          CHECK(static_cast<int>(p.vertices.size()) - 1 == expected);
          CHECK(p.vertices.front() == s);
          CHECK(p.vertices.back() == t);
          std::vector<int> sorted = p.vertices;
          std::sort(sorted.begin(), sorted.end());
          CHECK(std::unique(sorted.begin(), sorted.end()) == sorted.end());
          checkWalk(g, p.vertices, p.totalMinutes);
        }
      }
    }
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
      g.bfs(0, 4);
      g.bfs(4, 0);
      g.bfs(2, 2);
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

  suite.add("Dense graph of 2000 vertices stays linear per query", [] {
    const int vertices = 2000;
    WeightedGraph g = makeGraph(vertices);
    for (int i = 0; i < vertices; ++i)
    {
      CHECK(g.addEdge(i, (i + 1) % vertices, 1 + i % 7, 0));
      CHECK(g.addEdge(i, (i + 7) % vertices, 1 + i % 11, 1));
      CHECK(g.addEdge(i, (i + 13) % vertices, 1 + i % 13, 2));
    }
    const int expected = hopDistance(g, vertices, 0, vertices - 1);
    CHECK(expected > 0);
    const auto start = std::chrono::steady_clock::now();
    for (int repeat = 0; repeat < 100; ++repeat)
    {
      const PathResult p = g.bfs(0, vertices - 1);
      CHECK(static_cast<int>(p.vertices.size()) - 1 == expected);
    }
    const double elapsed =
        std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
    CHECK(elapsed < 2000.0);
  });

  return suite.run(argc, argv);
}
