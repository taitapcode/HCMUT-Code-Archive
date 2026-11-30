#include "WeightedGraph.h"

WeightedGraph::WeightedGraph() {}
int WeightedGraph::addVertex()
{
  adj.push_back(std::vector<Edge>());
  return adj.size() - 1;
}
bool WeightedGraph::addEdge(int from, int to, int minutes, int routeId)
{
  if (!validVertex(from) || !validVertex(to)) return false;
  if (from == to || minutes <= 0 || routeId < 0) return false;

  std::vector<Edge>& out = adj[from];
  for (std::size_t i = 0; i < out.size(); i++)
  {
    if (out[i].to == to && out[i].routeId == routeId)
    {
      out[i].minutes = minutes;
      return true;
    }
  }

  out.push_back(Edge(to, minutes, routeId));
  return true;
}
std::vector<Edge> WeightedGraph::neighbors(int from) const
{
  if (!validVertex(from)) return {};
  return adj[from];
}
PathResult WeightedGraph::bfs(int source, int target) const
{
  (void)source;
  (void)target;
  return PathResult();  // TODO Q3
}
PathResult WeightedGraph::dijkstra(int source, int target) const
{
  (void)source;
  (void)target;
  return PathResult();  // TODO Q4
}
std::vector<long long> WeightedGraph::shortestTimesFrom(int source) const
{
  (void)source;
  return {};  // TODO Q4
}
