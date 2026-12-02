#include "BKMove.h"
#include "tests/TestUtils.h"

#include <algorithm>
#include <map>
#include <random>
#include <string>
#include <utility>
#include <vector>

typedef std::map<std::pair<std::string, std::string>, std::map<int, int>> EdgeModel;

static void addStopAll(BKMove& b, const std::vector<std::string>& ids)
{
  for (const std::string& id : ids) CHECK(b.addStop(id));
}

static std::pair<int, int> spanOf(const EdgeModel& edges, const std::string& from,
                                 const std::string& to)
{
  const std::map<int, int>& routes = edges.at({from, to});
  int low = routes.begin()->second, high = low;
  for (const auto& route : routes)
  {
    low = std::min(low, route.second);
    high = std::max(high, route.second);
  }
  return {low, high};
}

static long long minSum(const EdgeModel& edges, const std::vector<std::string>& path)
{
  long long total = 0;
  for (std::size_t i = 1; i < path.size(); ++i)
    total += spanOf(edges, path[i - 1], path[i]).first;
  return total;
}

static long long maxSum(const EdgeModel& edges, const std::vector<std::string>& path)
{
  long long total = 0;
  for (std::size_t i = 1; i < path.size(); ++i)
    total += spanOf(edges, path[i - 1], path[i]).second;
  return total;
}

static std::map<std::string, long long> refDistances(const EdgeModel& edges,
                                                    const std::vector<std::string>& ids,
                                                    const std::string& from)
{
  std::map<std::string, long long> dist;
  for (const std::string& id : ids) dist[id] = -1;
  if (!dist.count(from)) return dist;

  dist[from] = 0;
  for (std::size_t round = 0; round < ids.size(); round++)
    for (const auto& edge : edges)
    {
      if (dist[edge.first.first] < 0) continue;

      long long weight = spanOf(edges, edge.first.first, edge.first.second).first;
      long long candidate = dist[edge.first.first] + weight;
      long long& current = dist[edge.first.second];
      if (current < 0 || candidate < current) current = candidate;
    }

  return dist;
}

static int refSegments(const EdgeModel& edges, const std::vector<std::string>& ids,
                       const std::string& from, const std::string& to)
{
  std::map<std::string, int> hops;
  for (const std::string& id : ids) hops[id] = -1;
  if (!hops.count(from)) return -1;

  hops[from] = 0;
  for (std::size_t round = 0; round < ids.size(); round++)
    for (const auto& edge : edges)
    {
      if (hops[edge.first.first] < 0) continue;

      int candidate = hops[edge.first.first] + 1;
      int& current = hops[edge.first.second];
      if (current < 0 || candidate < current) current = candidate;
    }

  return hops[to];
}

int main(int argc, char* argv[])
{
  PublicTestSuite suite("Q5 - BKMove Journey Planner (extra)");

  suite.add("Empty planner answers every query with an empty result", [] {
    BKMove b;
    CHECK(!b.addStop(""));
    CHECK(!b.findFewestSegments("A", "A").reachable());
    CHECK(!b.findFastestRoute("A", "B").reachable());
    CHECK(b.findReachableStops("A", 100).empty());
    CHECK(b.findReachableStops("", 100).empty());
  });

  suite.add("Rejected registrations do not consume capacity", [] {
    BKMove b(3);
    CHECK(b.addStop("A"));
    CHECK(!b.addStop("A"));
    CHECK(!b.addStop(""));
    CHECK(b.addStop("B"));
    CHECK(b.addStop("C"));
    CHECK(!b.addStop("D"));
    CHECK(b.findFastestRoute("A", "A").totalMinutes == 0);
    CHECK(b.findFastestRoute("D", "A").totalMinutes == -1);
    CHECK(b.findReachableStops("A", 1000000).empty());
  });

  suite.add("Capacity one holds exactly one stop", [] {
    BKMove b(1);
    CHECK(b.addStop("S"));
    CHECK(!b.addStop("T"));
    CHECK(!b.addConnection("S", "T", 1, 0));
    CHECK(!b.addConnection("T", "S", 1, 0));
    CHECK(b.findFewestSegments("S", "S").stopIds == std::vector<std::string>({"S"}));
    CHECK(b.findFastestRoute("S", "S").totalMinutes == 0);
    CHECK(b.findReachableStops("S", 1000).empty());
  });

  suite.add("Colliding codes in a four-slot table stay distinct", [] {
    BKMove b(4);
    CHECK(b.addStop("A2"));
    CHECK(b.addStop("A6"));
    CHECK(b.addStop("AA1"));
    CHECK(b.addStop("AB"));
    CHECK(!b.addStop("A2"));
    CHECK(!b.addStop("ZZ"));
    CHECK(b.addConnection("A2", "A6", 3, 0));
    CHECK(b.addConnection("A6", "AA1", 4, 0));
    CHECK(b.addConnection("AA1", "AB", 5, 1));

    RouteResult fast = b.findFastestRoute("A2", "AB");
    CHECK(fast.totalMinutes == 12);
    CHECK(fast.stopIds == std::vector<std::string>({"A2", "A6", "AA1", "AB"}));
    CHECK(b.findFewestSegments("A2", "AB").totalMinutes == 12);
    CHECK(!b.findFastestRoute("ZZ", "A2").reachable());

    CHECK(b.addConnection("A2", "A6", 30, 0));
    CHECK(b.findFastestRoute("A2", "AB").totalMinutes == 39);
  });

  suite.add("Prefix-nested codes do not alias each other", [] {
    BKMove b;
    addStopAll(b, {"S", "S1", "S10", "S100"});
    CHECK(!b.addStop("S1"));
    CHECK(b.addConnection("S", "S1", 2, 0));
    CHECK(b.addConnection("S1", "S10", 3, 0));
    CHECK(b.addConnection("S10", "S100", 4, 0));

    RouteResult p = b.findFastestRoute("S", "S100");
    CHECK(p.stopIds == std::vector<std::string>({"S", "S1", "S10", "S100"}));
    CHECK(p.totalMinutes == 9);
    CHECK(!b.findFastestRoute("S100", "S").reachable());
    CHECK(!b.findFastestRoute("S1x", "S").reachable());
  });

  suite.add("Four-thousand-character codes are ordinary keys", [] {
    BKMove b;
    std::string x(4000, 'x'), y(4000, 'y'), z(3999, 'x');
    z += 'z';
    CHECK(b.addStop(x));
    CHECK(b.addStop(y));
    CHECK(!b.addStop(x));
    CHECK(b.addConnection(x, y, 5, 0));
    CHECK(b.findFastestRoute(x, y).totalMinutes == 5);
    CHECK(!b.findFastestRoute(z, y).reachable());
  });

  suite.add("The fastest route may need three hops instead of one", [] {
    BKMove b;
    addStopAll(b, {"A", "B", "C", "D"});
    CHECK(b.addConnection("A", "B", 1, 0));
    CHECK(b.addConnection("B", "C", 1, 0));
    CHECK(b.addConnection("C", "D", 1, 1));
    CHECK(b.addConnection("A", "C", 6, 2));
    CHECK(b.addConnection("A", "D", 10, 3));

    RouteResult few = b.findFewestSegments("A", "D");
    CHECK(few.stopIds == std::vector<std::string>({"A", "D"}));
    CHECK(few.totalMinutes == 10);

    RouteResult fast = b.findFastestRoute("A", "D");
    CHECK(fast.stopIds == std::vector<std::string>({"A", "B", "C", "D"}));
    CHECK(fast.totalMinutes == 3);
  });

  suite.add("Parallel routes: fewest keeps a traversed edge, fastest takes the minimum", [] {
    BKMove b;
    addStopAll(b, {"A", "B"});
    CHECK(b.addConnection("A", "B", 5, 1));
    CHECK(b.addConnection("A", "B", 2, 2));

    RouteResult few = b.findFewestSegments("A", "B");
    CHECK(few.stopIds == std::vector<std::string>({"A", "B"}));
    CHECK(few.totalMinutes == 5 || few.totalMinutes == 2);
    CHECK(b.findFastestRoute("A", "B").totalMinutes == 2);

    CHECK(b.addConnection("A", "B", 9, 2));
    CHECK(b.findFastestRoute("A", "B").totalMinutes == 5);

    CHECK(b.addConnection("A", "B", 50, 1));
    CHECK(b.findFastestRoute("A", "B").totalMinutes == 9);
  });

  suite.add("Fewest segments handles source equal to target", [] {
    BKMove b;
    addStopAll(b, {"A", "B"});
    CHECK(b.addConnection("A", "B", 7, 0));

    RouteResult p = b.findFewestSegments("A", "A");
    CHECK(p.stopIds == std::vector<std::string>({"A"}));
    CHECK(p.totalMinutes == 0);
  });

  suite.add("Connections are directed", [] {
    BKMove b;
    addStopAll(b, {"A", "B"});
    CHECK(b.addConnection("A", "B", 1, 0));
    CHECK(b.findFastestRoute("A", "B").totalMinutes == 1);
    CHECK(!b.findFastestRoute("B", "A").reachable());
    CHECK(!b.findFewestSegments("B", "A").reachable());
  });

  suite.add("A cycle never lists the source as reachable", [] {
    BKMove b;
    addStopAll(b, {"A", "B", "C"});
    CHECK(b.addConnection("A", "B", 1, 0));
    CHECK(b.addConnection("B", "C", 1, 0));
    CHECK(b.addConnection("C", "A", 1, 0));

    std::vector<ReachableStop> r = b.findReachableStops("A", 100);
    CHECK(r.size() == 2);
    CHECK(r[0].stopId == "B" && r[0].travelMinutes == 1);
    CHECK(r[1].stopId == "C" && r[1].travelMinutes == 2);
    CHECK(b.findFastestRoute("A", "A").totalMinutes == 0);
  });

  suite.add("Equal travel times sort by stop id in byte order", [] {
    BKMove b;
    addStopAll(b, {"Z", "S2", "S10", "S1"});
    CHECK(b.addConnection("Z", "S2", 3, 0));
    CHECK(b.addConnection("Z", "S10", 3, 1));
    CHECK(b.addConnection("Z", "S1", 3, 2));

    std::vector<ReachableStop> r = b.findReachableStops("Z", 3);
    CHECK(r.size() == 3);
    CHECK(r[0].stopId == "S1");
    CHECK(r[1].stopId == "S10");
    CHECK(r[2].stopId == "S2");
  });

  suite.add("The budget is inclusive and negative budgets are empty", [] {
    BKMove b;
    addStopAll(b, {"Z", "A", "B"});
    CHECK(b.addConnection("Z", "A", 5, 0));
    CHECK(b.addConnection("A", "B", 4, 0));

    CHECK(b.findReachableStops("Z", 5).size() == 1);
    CHECK(b.findReachableStops("Z", 4).empty());
    CHECK(b.findReachableStops("Z", 9).size() == 2);
    CHECK(b.findReachableStops("Z", -1).empty());
    CHECK(b.findReachableStops("Z", 0).empty());
    CHECK(b.findReachableStops("Q", 100).empty());
  });

  suite.add("A disconnected component contributes nothing", [] {
    BKMove b;
    addStopAll(b, {"A", "B", "C", "D"});
    CHECK(b.addConnection("A", "B", 2, 0));
    CHECK(b.addConnection("C", "D", 3, 0));

    std::vector<ReachableStop> r = b.findReachableStops("A", 1000);
    CHECK(r.size() == 1);
    CHECK(r[0].stopId == "B" && r[0].travelMinutes == 2);
    CHECK(!b.findFastestRoute("A", "D").reachable());
    CHECK(b.findFastestRoute("C", "D").totalMinutes == 3);
  });

  suite.add("Repeated queries return identical answers", [] {
    BKMove b;
    addStopAll(b, {"A", "B", "C", "D"});
    CHECK(b.addConnection("A", "B", 2, 0));
    CHECK(b.addConnection("B", "C", 3, 0));
    CHECK(b.addConnection("A", "D", 20, 0));
    CHECK(b.addConnection("D", "C", 4, 0));

    RouteResult first = b.findFastestRoute("A", "C");
    RouteResult second = b.findFastestRoute("A", "C");
    CHECK(first.stopIds == second.stopIds);
    CHECK(first.totalMinutes == second.totalMinutes);

    std::vector<ReachableStop> r1 = b.findReachableStops("A", 100);
    std::vector<ReachableStop> r2 = b.findReachableStops("A", 100);
    CHECK(r1.size() == r2.size());
    for (std::size_t i = 0; i < r1.size(); ++i)
    {
      CHECK(r1[i].stopId == r2[i].stopId);
      CHECK(r1[i].travelMinutes == r2[i].travelMinutes);
    }
  });

  suite.add("Differential against a map model", [] {
    const int stopCount = 8;
    std::vector<std::string> ids;
    for (int i = 0; i < stopCount; ++i) ids.push_back("S" + std::to_string(i));

    BKMove b(stopCount);
    addStopAll(b, ids);

    std::mt19937 rng(20261211u);
    EdgeModel model;
    int route = 0;

    for (int step = 0; step < 300; ++step)
    {
      int from = (int)(rng() % stopCount), to = (int)(rng() % stopCount);
      if (from == to) continue;

      int minutes = (int)(rng() % 9) + 1;
      int rid = route++ % 3;
      CHECK(b.addConnection(ids[from], ids[to], minutes, rid));

      model[std::make_pair(ids[from], ids[to])][rid] = minutes;
    }

    for (int query = 0; query < 80; query++)
    {
      int from = (int)(rng() % stopCount), to = (int)(rng() % stopCount);
      std::map<std::string, long long> dist = refDistances(model, ids, ids[from]);
      int hops = refSegments(model, ids, ids[from], ids[to]);

      RouteResult fast = b.findFastestRoute(ids[from], ids[to]);
      CHECK(fast.totalMinutes == dist[ids[to]]);

      RouteResult few = b.findFewestSegments(ids[from], ids[to]);
      if (hops < 0)
      {
        CHECK(!few.reachable());
      }
      else
      {
        CHECK(few.reachable());
        CHECK((int)few.stopIds.size() - 1 == hops);
        CHECK(few.stopIds.front() == ids[from]);
        CHECK(few.stopIds.back() == ids[to]);
        CHECK(few.totalMinutes >= minSum(model, few.stopIds));
        CHECK(few.totalMinutes <= maxSum(model, few.stopIds));
      }

      long long budget = (long long)(rng() % 25);
      std::vector<std::pair<long long, std::string>> expected;
      for (const std::string& id : ids)
        if (id != ids[from] && dist[id] >= 0 && dist[id] <= budget)
          expected.push_back({dist[id], id});
      std::sort(expected.begin(), expected.end());

      std::vector<ReachableStop> actual = b.findReachableStops(ids[from], budget);
      CHECK(actual.size() == expected.size());
      for (std::size_t i = 0; i < expected.size(); ++i)
      {
        CHECK(actual[i].stopId == expected[i].second);
        CHECK(actual[i].travelMinutes == expected[i].first);
      }
    }
  });

  return suite.run(argc, argv);
}
