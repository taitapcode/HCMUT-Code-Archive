#include "BKMove.h"
#include "tests/TestUtils.h"

#include <map>
#include <random>
#include <string>
#include <utility>
#include <vector>

typedef std::map<std::pair<std::string, std::string>, std::map<int, int>> EdgeModel;

struct StateKey
{
  std::string stopId;
  int route;
  int swaps;

  bool operator<(const StateKey& other) const
  {
    if (stopId != other.stopId) return stopId < other.stopId;
    if (route != other.route) return route < other.route;
    return swaps < other.swaps;
  }
};

static void addStopAll(BKMove& b, const std::vector<std::string>& ids)
{
  for (const std::string& id : ids) CHECK(b.addStop(id));
}

static long long refBest(const EdgeModel& edges, std::size_t stopCount,
                         const std::string& from, const std::string& to,
                         int maxTransfers)
{
  std::map<StateKey, long long> dist;
  dist[StateKey{from, -1, 0}] = 0;

  std::size_t rounds = stopCount * 4 * (std::size_t)(maxTransfers + 2);
  for (std::size_t round = 0; round < rounds; ++round)
  {
    bool changed = false;
    std::map<StateKey, long long> relaxed = dist;

    for (const auto& state : dist)
      for (const auto& edge : edges)
      {
        if (edge.first.first != state.first.stopId) continue;

        for (const auto& route : edge.second)
        {
          int swaps = state.first.swaps;
          if (state.first.route != -1 && state.first.route != route.first) ++swaps;
          if (swaps > maxTransfers) continue;

          StateKey next{edge.first.second, route.first, swaps};
          long long candidate = state.second + route.second;
          auto known = relaxed.find(next);
          if (known != relaxed.end() && known->second <= candidate) continue;

          relaxed[next] = candidate;
          changed = true;
        }
      }

    dist = relaxed;
    if (!changed) break;
  }

  long long best = -1;
  for (const auto& state : dist)
  {
    if (state.first.stopId != to) continue;
    if (best >= 0 && state.second >= best) continue;
    best = state.second;
  }

  return best;
}

static void checkJourney(const EdgeModel& edges, const JourneyResult& journey,
                         const std::string& from, const std::string& to,
                         int maxTransfers)
{
  CHECK(journey.reachable());
  CHECK(journey.routeIds.size() + 1 == journey.stopIds.size());
  CHECK(journey.stopIds.front() == from);
  CHECK(journey.stopIds.back() == to);

  long long total = 0;
  int swaps = 0;

  for (std::size_t i = 1; i < journey.stopIds.size(); ++i)
  {
    auto pair = edges.find(std::make_pair(journey.stopIds[i - 1], journey.stopIds[i]));
    CHECK(pair != edges.end());

    auto route = pair->second.find(journey.routeIds[i - 1]);
    CHECK(route != pair->second.end());

    total += route->second;
    if (i > 1 && journey.routeIds[i - 2] != journey.routeIds[i - 1]) ++swaps;
  }

  CHECK(total == journey.totalMinutes);
  CHECK(swaps <= maxTransfers);
}

int main(int argc, char* argv[])
{
  PublicTestSuite suite("Q6 - Fastest Journey with Limited Transfers (extra)");

  suite.add("Empty planner answers every journey query with an empty result", [] {
    BKMove b;
    CHECK(!b.addStop(""));

    JourneyResult j = b.findBestJourney("A", "B", 0);
    CHECK(!j.reachable());
    CHECK(j.totalMinutes == -1);
    CHECK(j.stopIds.empty());
    CHECK(j.routeIds.empty());

    CHECK(b.findBestJourney("A", "A", 3).totalMinutes == -1);
    CHECK(b.findBestJourney("", "", 5).totalMinutes == -1);
  });

  suite.add("Invalid endpoints and negative transfer budgets give -1", [] {
    BKMove b;
    addStopAll(b, {"A", "B"});
    CHECK(b.addConnection("A", "B", 4, 0));

    CHECK(b.findBestJourney("A", "Q", 0).totalMinutes == -1);
    CHECK(b.findBestJourney("Q", "B", 0).totalMinutes == -1);
    CHECK(b.findBestJourney("A", "B", -1).totalMinutes == -1);
    CHECK(b.findBestJourney("A", "A", -1).totalMinutes == -1);
    CHECK(b.findBestJourney("A", "A", -1).stopIds.empty());

    JourneyResult ok = b.findBestJourney("A", "B", 0);
    CHECK(ok.stopIds == std::vector<std::string>({"A", "B"}));
    CHECK(ok.totalMinutes == 4);
  });

  suite.add("Source equal to target is a zero-minute journey", [] {
    BKMove b;
    addStopAll(b, {"A", "B"});
    CHECK(b.addConnection("A", "B", 7, 0));
    CHECK(b.addConnection("B", "A", 7, 0));

    JourneyResult j = b.findBestJourney("A", "A", 0);
    CHECK(j.stopIds == std::vector<std::string>({"A"}));
    CHECK(j.routeIds.empty());
    CHECK(j.totalMinutes == 0);

    CHECK(b.findBestJourney("A", "A", 9).totalMinutes == 0);
  });

  suite.add("A direct edge carries exactly one route id", [] {
    BKMove b;
    addStopAll(b, {"A", "B"});
    CHECK(b.addConnection("A", "B", 9, 4));

    JourneyResult j = b.findBestJourney("A", "B", 0);
    CHECK(j.stopIds == std::vector<std::string>({"A", "B"}));
    CHECK(j.routeIds == std::vector<int>({4}));
    CHECK(j.totalMinutes == 9);
  });

  suite.add("Zero transfers forces one route across the whole journey", [] {
    BKMove b;
    addStopAll(b, {"A", "B", "C"});
    CHECK(b.addConnection("A", "B", 2, 1));
    CHECK(b.addConnection("B", "C", 3, 1));
    CHECK(b.addConnection("B", "C", 1, 2));

    JourneyResult j = b.findBestJourney("A", "C", 0);
    CHECK(j.totalMinutes == 5);
    CHECK(j.stopIds == std::vector<std::string>({"A", "B", "C"}));
    CHECK(j.routeIds == std::vector<int>({1, 1}));

    JourneyResult k = b.findBestJourney("A", "C", 1);
    CHECK(k.totalMinutes == 3);
    CHECK(k.routeIds == std::vector<int>({1, 2}));
  });

  suite.add("A cheap transfer is refused when the budget is zero", [] {
    BKMove b;
    addStopAll(b, {"A", "B", "D"});
    CHECK(b.addConnection("A", "D", 28, 1));
    CHECK(b.addConnection("A", "B", 6, 2));
    CHECK(b.addConnection("B", "D", 7, 3));

    JourneyResult tight = b.findBestJourney("A", "D", 0);
    CHECK(tight.stopIds == std::vector<std::string>({"A", "D"}));
    CHECK(tight.routeIds == std::vector<int>({1}));
    CHECK(tight.totalMinutes == 28);

    JourneyResult loose = b.findBestJourney("A", "D", 1);
    CHECK(loose.stopIds == std::vector<std::string>({"A", "B", "D"}));
    CHECK(loose.routeIds == std::vector<int>({2, 3}));
    CHECK(loose.totalMinutes == 13);
  });

  suite.add("The state must remember the route, not only the stop", [] {
    BKMove b;
    addStopAll(b, {"A", "B", "D"});
    CHECK(b.addConnection("A", "B", 1, 1));
    CHECK(b.addConnection("A", "B", 2, 2));
    CHECK(b.addConnection("B", "D", 1, 2));

    JourneyResult j = b.findBestJourney("A", "D", 0);
    CHECK(j.stopIds == std::vector<std::string>({"A", "B", "D"}));
    CHECK(j.routeIds == std::vector<int>({2, 2}));
    CHECK(j.totalMinutes == 3);

    JourneyResult free = b.findBestJourney("A", "D", 1);
    CHECK(free.routeIds == std::vector<int>({1, 2}));
    CHECK(free.totalMinutes == 2);
  });

  suite.add("The transfer budget is inclusive at its boundary", [] {
    BKMove b;
    addStopAll(b, {"A", "B", "C", "D"});
    CHECK(b.addConnection("A", "B", 1, 1));
    CHECK(b.addConnection("B", "C", 1, 2));
    CHECK(b.addConnection("C", "D", 1, 3));

    CHECK(b.findBestJourney("A", "D", 1).totalMinutes == -1);

    JourneyResult two = b.findBestJourney("A", "D", 2);
    CHECK(two.totalMinutes == 3);
    CHECK(two.routeIds == std::vector<int>({1, 2, 3}));
    CHECK(b.findBestJourney("A", "D", 3).totalMinutes == 3);
  });

  suite.add("A cheaper arrival on one route may have spent more transfers", [] {
    BKMove b;
    addStopAll(b, {"A", "X", "Y", "B", "T"});
    CHECK(b.addConnection("A", "X", 1, 1));
    CHECK(b.addConnection("X", "B", 1, 2));
    CHECK(b.addConnection("A", "Y", 6, 2));
    CHECK(b.addConnection("Y", "B", 1, 2));
    CHECK(b.addConnection("B", "T", 1, 3));

    JourneyResult tight = b.findBestJourney("A", "T", 1);
    CHECK(tight.stopIds == std::vector<std::string>({"A", "Y", "B", "T"}));
    CHECK(tight.routeIds == std::vector<int>({2, 2, 3}));
    CHECK(tight.totalMinutes == 8);

    JourneyResult loose = b.findBestJourney("A", "T", 2);
    CHECK(loose.stopIds == std::vector<std::string>({"A", "X", "B", "T"}));
    CHECK(loose.routeIds == std::vector<int>({1, 2, 3}));
    CHECK(loose.totalMinutes == 3);
  });

  suite.add("Parallel routes on one pair keep the travelled route", [] {
    BKMove b;
    addStopAll(b, {"A", "B", "D"});
    CHECK(b.addConnection("A", "D", 20, 1));
    CHECK(b.addConnection("A", "B", 1, 1));
    CHECK(b.addConnection("A", "B", 2, 2));
    CHECK(b.addConnection("B", "D", 30, 1));
    CHECK(b.addConnection("B", "D", 2, 2));

    JourneyResult stay = b.findBestJourney("A", "D", 0);
    CHECK(stay.routeIds == std::vector<int>({2, 2}));
    CHECK(stay.totalMinutes == 4);

    JourneyResult swap = b.findBestJourney("A", "D", 1);
    CHECK(swap.routeIds == std::vector<int>({1, 2}));
    CHECK(swap.totalMinutes == 3);
  });

  suite.add("Route ids describe the edges actually travelled", [] {
    BKMove b;
    addStopAll(b, {"S0", "S1", "S2", "S3", "S4"});

    EdgeModel model;
    model[{"S0", "S1"}][1] = 2;
    model[{"S1", "S2"}][1] = 3;
    model[{"S2", "S3"}][2] = 1;
    model[{"S3", "S4"}][2] = 4;
    model[{"S1", "S3"}][3] = 10;

    CHECK(b.addConnection("S0", "S1", 2, 1));
    CHECK(b.addConnection("S1", "S2", 3, 1));
    CHECK(b.addConnection("S2", "S3", 1, 2));
    CHECK(b.addConnection("S3", "S4", 4, 2));
    CHECK(b.addConnection("S1", "S3", 10, 3));

    JourneyResult j = b.findBestJourney("S0", "S4", 1);
    checkJourney(model, j, "S0", "S4", 1);
    CHECK(j.totalMinutes == 10);
    CHECK(j.routeIds == std::vector<int>({1, 1, 2, 2}));
  });

  suite.add("Long journeys keep 64-bit totals", [] {
    BKMove b;
    addStopAll(b, {"A", "B", "C", "D"});
    CHECK(b.addConnection("A", "B", 1000000000, 0));
    CHECK(b.addConnection("B", "C", 1000000000, 0));
    CHECK(b.addConnection("C", "D", 1000000000, 0));

    JourneyResult j = b.findBestJourney("A", "D", 0);
    CHECK(j.totalMinutes == 3000000000LL);
    CHECK(j.stopIds.size() == 4);
    CHECK(j.routeIds == std::vector<int>({0, 0, 0}));
  });

  suite.add("Updating a connection changes the best journey", [] {
    BKMove b;
    addStopAll(b, {"A", "B", "D"});
    CHECK(b.addConnection("A", "B", 5, 0));
    CHECK(b.addConnection("B", "D", 5, 0));
    CHECK(b.addConnection("A", "D", 12, 1));

    CHECK(b.findBestJourney("A", "D", 0).totalMinutes == 10);

    CHECK(b.addConnection("A", "D", 9, 1));
    CHECK(b.findBestJourney("A", "D", 0).totalMinutes == 9);

    CHECK(b.addConnection("B", "D", 1, 0));
    CHECK(b.findBestJourney("A", "D", 0).totalMinutes == 6);
  });

  suite.add("A disconnected component stays unreachable and queries repeat", [] {
    BKMove b;
    addStopAll(b, {"A", "B", "C", "D"});
    CHECK(b.addConnection("A", "B", 3, 0));
    CHECK(b.addConnection("C", "D", 4, 0));

    JourneyResult none = b.findBestJourney("A", "D", 5);
    CHECK(!none.reachable());
    CHECK(none.totalMinutes == -1);
    CHECK(none.routeIds.empty());

    JourneyResult first = b.findBestJourney("C", "D", 0);
    JourneyResult second = b.findBestJourney("C", "D", 0);
    CHECK(first.stopIds == second.stopIds);
    CHECK(first.routeIds == second.routeIds);
    CHECK(first.totalMinutes == second.totalMinutes);
  });

  suite.add("More transfer budget never slows the best journey down", [] {
    BKMove b;
    addStopAll(b, {"A", "B", "D", "E"});
    CHECK(b.addConnection("A", "E", 30, 3));
    CHECK(b.addConnection("A", "B", 6, 2));
    CHECK(b.addConnection("B", "D", 7, 3));
    CHECK(b.addConnection("D", "E", 1, 3));

    long long previous = -1;
    for (int budget = 0; budget <= 4; ++budget)
    {
      long long current = b.findBestJourney("A", "E", budget).totalMinutes;
      if (previous >= 0) CHECK(current >= 0 && current <= previous);
      previous = current;
    }

    CHECK(previous >= 0);
    CHECK(b.findBestJourney("A", "E", 0).totalMinutes == 30);
    CHECK(b.findBestJourney("A", "E", 1).totalMinutes == 14);
  });

  suite.add("Differential against a state-space model", [] {
    const int stopCount = 7;
    const int routeCount = 3;
    std::vector<std::string> ids;
    for (int i = 0; i < stopCount; ++i) ids.push_back("S" + std::to_string(i));

    BKMove b(stopCount);
    addStopAll(b, ids);

    std::mt19937 rng(20261212u);
    EdgeModel model;

    for (int step = 0; step < 200; ++step)
    {
      int from = (int)(rng() % stopCount), to = (int)(rng() % stopCount);
      if (from == to) continue;

      int minutes = (int)(rng() % 12) + 1;
      int rid = (int)(rng() % routeCount);
      CHECK(b.addConnection(ids[from], ids[to], minutes, rid));

      model[std::make_pair(ids[from], ids[to])][rid] = minutes;
    }

    for (int query = 0; query < 60; ++query)
    {
      int from = (int)(rng() % stopCount), to = (int)(rng() % stopCount);
      int budget = (int)(rng() % 4);
      long long expected = refBest(model, ids.size(), ids[from], ids[to], budget);
      JourneyResult actual = b.findBestJourney(ids[from], ids[to], budget);

      CHECK(actual.totalMinutes == expected);
      if (expected < 0)
        CHECK(!actual.reachable());
      else
        checkJourney(model, actual, ids[from], ids[to], budget);
    }
  });

  return suite.run(argc, argv);
}
