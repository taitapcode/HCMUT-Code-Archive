#include "BKMove.h"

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
JourneyResult BKMove::findBestJourney(const std::string& fromId,
                                      const std::string& toId,
                                      int maxTransfers) const
{
  (void)fromId;
  (void)toId;
  (void)maxTransfers;
  return JourneyResult();  // TODO Q6
}
