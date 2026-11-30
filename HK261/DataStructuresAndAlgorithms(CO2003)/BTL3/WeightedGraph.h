#ifndef DSA_WEIGHTED_GRAPH_H
#define DSA_WEIGHTED_GRAPH_H
#include "support/IGraph.h"

class WeightedGraph : public IGraph
{
private:
  // TODO Q2-Q4: adjacency list and any private helpers.
  std::vector<std::vector<Edge>> adj;
  struct Entry
  {
    long long dist;
    int v;
    bool operator<(const Entry& other) const { return dist > other.dist; }
  };

  bool validVertex(int id) const
  {
    return id >= 0 && id < adj.size();
  }

  void runDijkstra(int source, std::vector<long long>& dist, std::vector<int>& par, std::vector<int>& parMins) const;

public:
  WeightedGraph();
  int addVertex() override;
  bool addEdge(int from, int to, int minutes, int routeId) override;
  std::vector<Edge> neighbors(int from) const override;
  PathResult bfs(int source, int target) const override;
  PathResult dijkstra(int source, int target) const override;
  std::vector<long long> shortestTimesFrom(int source) const override;
};
#endif
