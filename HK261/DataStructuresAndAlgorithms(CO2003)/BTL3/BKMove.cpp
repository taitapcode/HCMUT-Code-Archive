#include "BKMove.h"

#include <map>
#include <queue>

BKMove::BKMove(std::size_t maxStops) : byId(maxStops), limit(maxStops ? maxStops : 1) {}

bool BKMove::addStop(const std::string& stopId)
{
  if (stopId.empty() || ids.size() >= limit) return false;
  if (vertexOf(stopId) != -1) return false;

  int v = graph.addVertex();
  byId.insert(stopId, v);
  ids.push_back(stopId);
  return true;
}
bool BKMove::addConnection(const std::string& fromId, const std::string& toId, int minutes, int routeId)
{
  int from = vertexOf(fromId), to = vertexOf(toId);
  if (from == -1 || to == -1) return false;

  return graph.addEdge(from, to, minutes, routeId);
}
RouteResult BKMove::findFewestSegments(const std::string& fromId, const std::string& toId) const
{
  int from = vertexOf(fromId), to = vertexOf(toId);
  if (from == -1 || to == -1) return RouteResult();

  return toRoute(graph.bfs(from, to));
}
RouteResult BKMove::findFastestRoute(const std::string& fromId, const std::string& toId) const
{
  int from = vertexOf(fromId), to = vertexOf(toId);
  if (from == -1 || to == -1) return RouteResult();

  return toRoute(graph.dijkstra(from, to));
}
std::vector<ReachableStop> BKMove::findReachableStops(
    const std::string& fromId, long long maxMinutes) const
{
  std::vector<ReachableStop> out;
  int source = vertexOf(fromId);
  if (source == -1 || maxMinutes < 0) return out;

  std::vector<long long> bestMins = graph.shortestTimesFrom(source);
  int n = bestMins.size();

  for (int v = 0; v < n; v++)
  {
    if (v == source || bestMins[v] == -1 || bestMins[v] > maxMinutes) continue;
    out.push_back(ReachableStop(ids[v], bestMins[v]));
  }

  for (std::size_t i = 1; i < out.size(); i++)
  {
    ReachableStop cur = out[i];
    int j = i - 1;

    while (j >= 0 &&
           (out[j].travelMinutes > cur.travelMinutes ||
            (out[j].travelMinutes == cur.travelMinutes &&
             out[j].stopId > cur.stopId)))
    {
      out[j + 1] = out[j];
      j--;
    }

    out[j + 1] = cur;
  }

  return out;
}
JourneyResult BKMove::findBestJourney(const std::string& fromId, const std::string& toId, int maxTransfers) const
{
  JourneyResult result;
  int from = vertexOf(fromId), to = vertexOf(toId);
  if (from == -1 || to == -1 || maxTransfers < 0) return result;
  if (from == to)
  {
    result.stopIds.push_back(fromId);
    result.totalMinutes = 0;
    return result;
  }
  std::map<JourneyState, long long> best;
  std::map<JourneyState, JourneyState> par;
  std::map<JourneyState, int> lastEdge;
  std::priority_queue<QueueItem> que;
  JourneyState start{from, -1, 0};
  best[start] = 0;
  que.push(QueueItem{0, start});
  while (!que.empty())
  {
    QueueItem cur = que.top();
    que.pop();
    if (cur.minutes > best[cur.key]) continue;
    std::vector<Edge> out = graph.neighbors(cur.key.v);
    for (std::size_t i = 0; i < out.size(); i++)
    {
      int route = out[i].routeId;
      int swaps = cur.key.swaps;
      if (cur.key.route != -1 && cur.key.route != route) swaps++;
      if (swaps > maxTransfers) continue;
      JourneyState next{out[i].to, route, swaps};
      long long nd = cur.minutes + out[i].minutes;
      std::map<JourneyState, long long>::iterator known = best.find(next);
      if (known != best.end() && nd >= known->second) continue;
      best[next] = nd;
      par[next] = cur.key;
      lastEdge[next] = route;
      que.push(QueueItem{nd, next});
    }
  }
  bool foundTarget = false;
  JourneyState target{to, 0, 0};
  long long total = -1;
  for (std::pair<const JourneyState, long long> entry : best)
  {
    if (entry.first.v != to) continue;
    if (foundTarget && entry.second >= total) continue;
    target = entry.first;
    total = entry.second;
    foundTarget = true;
  }
  if (!foundTarget) return JourneyResult();
  std::vector<int> stops, routeIds;
  for (JourneyState cur = target;;)
  {
    stops.push_back(cur.v);
    if (cur.v == from && cur.route == -1 && cur.swaps == 0) break;
    routeIds.push_back(lastEdge[cur]);
    cur = par[cur];
  }
  for (int i = (int)stops.size() - 1; i >= 0; i--) result.stopIds.push_back(ids[stops[i]]);
  for (int i = (int)routeIds.size() - 1; i >= 0; i--) result.routeIds.push_back(routeIds[i]);
  result.totalMinutes = total;
  return result;
}
