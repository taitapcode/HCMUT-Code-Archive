#include "WeightedGraph.h"

#include <queue>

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
  PathResult result;
  if (!validVertex(source) || !validVertex(target)) return result;

  result.vertices.push_back(source);
  if (source == target)
  {
    result.totalMinutes = 0;
    return result;
  }

  const std::size_t n = adj.size();
  std::vector<int> par(n, -1);
  std::vector<int> parMins(n, 0);
  std::vector<bool> vis(n, false);
  std::queue<int> que;

  vis[source] = true;
  que.push(source);

  while (!que.empty())
  {
    int u = que.front();
    que.pop();

    for (std::size_t i = 0; i < adj[u].size(); i++)
    {
      int v = adj[u][i].to;
      if (vis[v]) continue;

      int bestMins = adj[u][i].minutes;
      for (std::size_t j = i + 1; j < adj[u].size(); j++)
        if (adj[u][j].to == v && adj[u][j].minutes < bestMins) bestMins = adj[u][j].minutes;

      vis[v] = true;
      par[v] = u;
      parMins[v] = bestMins;
      que.push(v);
    }
  }

  if (!vis[target]) return PathResult();

  int steps = 0;
  for (int v = target; v != -1; v = par[v]) steps++;

  std::vector<int> path(steps);
  int pos = steps - 1;
  for (int v = target; v != -1; v = par[v]) path[pos--] = v;

  long long total = 0;
  for (std::size_t i = 1; i < path.size(); i++) total += parMins[path[i]];

  result.vertices = path;
  result.totalMinutes = total;
  return result;
}

PathResult WeightedGraph::dijkstra(int source, int target) const
{
  PathResult result;
  if (!validVertex(source) || !validVertex(target)) return result;

  result.vertices.push_back(source);
  if (source == target)
  {
    result.totalMinutes = 0;
    return result;
  }

  std::vector<long long> dist;
  std::vector<int> par;
  std::vector<int> parMins;
  runDijkstra(source, dist, par, parMins);

  if (dist[target] < 0) return PathResult();

  int steps = 0;
  for (int v = target; v != -1; v = par[v]) steps++;

  std::vector<int> path(steps);
  int pos = steps - 1;
  for (int v = target; v != -1; v = par[v]) path[pos--] = v;

  long long total = 0;
  for (std::size_t i = 1; i < path.size(); i++) total += parMins[path[i]];

  result.vertices = path;
  result.totalMinutes = total;
  return result;
}

std::vector<long long> WeightedGraph::shortestTimesFrom(int source) const
{
  std::vector<long long> dist;
  std::vector<int> par;
  std::vector<int> parMins;
  runDijkstra(source, dist, par, parMins);
  return dist;
}

void WeightedGraph::runDijkstra(int source, std::vector<long long>& dist, std::vector<int>& par, std::vector<int>& parMins) const
{
  int n = adj.size();
  dist.assign(n, -1);
  par.assign(n, -1);
  parMins.assign(n, 0);
  if (!validVertex(source)) return;

  std::priority_queue<Entry> pque;

  dist[source] = 0;
  pque.push(Entry{0, source});

  while (!pque.empty())
  {
    Entry top = pque.top();
    pque.pop();

    long long d = top.dist;
    int u = top.v;
    if (d > dist[u]) continue;

    for (std::size_t i = 0; i < adj[u].size(); i++)
    {
      int v = adj[u][i].to;
      long long nd = d + adj[u][i].minutes;
      if (dist[v] != -1 && nd >= dist[v]) continue;

      dist[v] = nd;
      par[v] = u;
      parMins[v] = adj[u][i].minutes;
      pque.push(Entry{nd, v});
    }
  }
}
