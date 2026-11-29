#include "LinearProbingHashTable.h"
#include "tests/TestUtils.h"

#include <chrono>
#include <climits>
#include <cstddef>
#include <map>
#include <random>
#include <string>

int main(int argc, char* argv[])
{
  PublicTestSuite suite("Q1 - Linear Probing Hash Table (extra)");

  suite.add("Default capacity accepts 101 keys and rejects the 102nd", [] {
    LinearProbingHashTable h;
    for (int i = 0; i < 101; ++i) CHECK(h.insert("D" + std::to_string(i), i));
    CHECK(!h.insert("D101", 101));
    int value = -1;
    for (int i = 100; i >= 0; --i)
    {
      CHECK(h.find("D" + std::to_string(i), value));
      CHECK(value == i);
    }
    CHECK(!h.find("D101", value));
  });

  suite.add("Repeated duplicate insert does not consume a slot", [] {
    LinearProbingHashTable h(3);
    CHECK(h.insert("A", 1));
    CHECK(h.insert("B", 2));
    for (int i = 0; i < 5; ++i) CHECK(!h.insert("A", 99));
    CHECK(h.insert("C", 3));
    int value = 0;
    CHECK(h.find("A", value));
    CHECK(value == 1);
    CHECK(!h.insert("D", 4));
  });

  suite.add("Empty key never takes a slot", [] {
    LinearProbingHashTable h(2);
    for (int i = 0; i < 5; ++i) CHECK(!h.insert("", i));
    CHECK(h.insert("A", 1));
    CHECK(h.insert("B", 2));
    int value = 7;
    CHECK(!h.find("", value));
    CHECK(value == 7);
  });

  suite.add("Capacity zero behaves as a one-slot table", [] {
    LinearProbingHashTable h(0);
    int value = 99;
    CHECK(!h.find("A", value));
    CHECK(value == 99);
    CHECK(h.insert("A", 5));
    CHECK(!h.insert("A", 6));
    CHECK(!h.insert("B", 7));
    CHECK(h.find("A", value));
    CHECK(value == 5);
    CHECK(!h.find("B", value));
    CHECK(value == 5);
  });

  suite.add("Miss after a collision chain leaves the output untouched", [] {
    LinearProbingHashTable h(11);
    for (int i = 0; i < 10; ++i) CHECK(h.insert("K" + std::to_string(i), i));
    int value = INT_MIN;
    CHECK(!h.find("ABSENT", value));
    CHECK(value == INT_MIN);
  });

  suite.add("Full table keeps every key and every miss is clean", [] {
    LinearProbingHashTable h(7);
    for (int i = 0; i < 7; ++i) CHECK(h.insert("F" + std::to_string(i), i * 10));
    CHECK(!h.insert("F7", 70));
    int value = INT_MAX;
    CHECK(!h.find("F7", value));
    CHECK(value == INT_MAX);
    for (int i = 6; i >= 0; --i)
    {
      CHECK(h.find("F" + std::to_string(i), value));
      CHECK(value == i * 10);
    }
  });

  suite.add("Values at the int extremes survive", [] {
    LinearProbingHashTable h(4);
    CHECK(h.insert("MIN", INT_MIN));
    CHECK(h.insert("MAX", INT_MAX));
    CHECK(h.insert("ZERO", 0));
    int value = 12345;
    CHECK(h.find("MIN", value));
    CHECK(value == INT_MIN);
    CHECK(h.find("MAX", value));
    CHECK(value == INT_MAX);
    CHECK(h.find("ZERO", value));
    CHECK(value == 0);
  });

  suite.add("Long keys sharing a prefix stay distinct", [] {
    LinearProbingHashTable h(5);
    const std::string base(4000, 'x');
    CHECK(h.insert(base + "a", 1));
    CHECK(h.insert(base + "b", 2));
    CHECK(h.insert(base, 3));
    int value = -1;
    CHECK(h.find(base + "a", value));
    CHECK(value == 1);
    CHECK(h.find(base + "b", value));
    CHECK(value == 2);
    CHECK(h.find(base, value));
    CHECK(value == 3);
    CHECK(!h.find(base + "c", value));
    CHECK(value == 3);
  });

  suite.add("UTF-8 keys with high-bit bytes stay distinct", [] {
    LinearProbingHashTable h(6);
    const char* keys[] = {"Nguyễn", "Nguyên", "Nguyễn Văn", "Trần", "Lê", "Phạm"};
    for (int i = 0; i < 6; ++i) CHECK(h.insert(keys[i], i));
    for (int i = 0; i < 6; ++i)
    {
      int value = -1;
      CHECK(h.find(keys[i], value));
      CHECK(value == i);
    }
    int value = 42;
    CHECK(!h.find("Nguyễ", value));
    CHECK(value == 42);
  });

  suite.add("Keys with an embedded NUL byte stay distinct", [] {
    LinearProbingHashTable h(3);
    const std::string a("A\0B", 3), b("A\0C", 3), c("A", 1);
    CHECK(h.insert(a, 1));
    CHECK(h.insert(b, 2));
    CHECK(h.insert(c, 3));
    int value = -1;
    CHECK(h.find(a, value));
    CHECK(value == 1);
    CHECK(h.find(b, value));
    CHECK(value == 2);
    CHECK(h.find(c, value));
    CHECK(value == 3);
    CHECK(!h.find(std::string("A\0B\0", 4), value));
    CHECK(value == 3);
  });

  suite.add("find is callable through a const reference", [] {
    LinearProbingHashTable h(3);
    CHECK(h.insert("A", 11));
    const LinearProbingHashTable& view = h;
    int value = -1;
    CHECK(view.find("A", value));
    CHECK(value == 11);
  });

  suite.add("Two tables with the same keys stay independent", [] {
    LinearProbingHashTable h1(4), h2(4);
    CHECK(h1.insert("A", 1));
    CHECK(h2.insert("A", 2));
    int value = -1;
    CHECK(h1.find("A", value));
    CHECK(value == 1);
    CHECK(h2.find("A", value));
    CHECK(value == 2);
    CHECK(!h1.find("B", value));
  });

  suite.add("Randomized differential against a std::map model", [] {
    const std::size_t capacity = 23;
    LinearProbingHashTable h(capacity);
    std::map<std::string, int> model;
    std::mt19937 rng(20261129u);
    for (int step = 0; step < 4000; ++step)
    {
      std::string key = "S" + std::to_string(rng() % 40);
      if (rng() % 5 == 0) key.clear();
      if (rng() % 2 == 0)
      {
        const int value = static_cast<int>(rng() % 1000);
        const bool expected = !key.empty() && model.size() < capacity && model.find(key) == model.end();
        CHECK(h.insert(key, value) == expected);
        if (expected) model[key] = value;
      }
      else
      {
        int value = -7;
        const bool expected = model.find(key) != model.end();
        CHECK(h.find(key, value) == expected);
        if (expected) CHECK(value == model[key]);
        else CHECK(value == -7);
      }
    }
    int value = -1;
    for (std::map<std::string, int>::const_iterator it = model.begin(); it != model.end(); ++it)
    {
      CHECK(h.find(it->first, value));
      CHECK(value == it->second);
    }
    for (int i = 0; i < 40; ++i)
    {
      const std::string key = "S" + std::to_string(i);
      int probe = -3;
      const bool expected = model.find(key) != model.end();
      CHECK(h.find(key, probe) == expected);
      if (expected) CHECK(probe == model[key]);
      else CHECK(probe == -3);
    }
  });

  suite.add("100000 inserts keep average cost constant", [] {
    const std::size_t capacity = 200003;
    LinearProbingHashTable h(capacity);
    const auto start = std::chrono::steady_clock::now();
    for (std::size_t i = 0; i < 100000; ++i)
      CHECK(h.insert("B" + std::to_string(i), static_cast<int>(i)));
    const auto elapsed = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
    int value = -1;
    for (std::size_t i = 0; i < 100000; i += 997)
    {
      CHECK(h.find("B" + std::to_string(i), value));
      CHECK(value == static_cast<int>(i));
    }
    CHECK(!h.insert("B0", 1));
    CHECK(elapsed < 3000.0);
  });

  return suite.run(argc, argv);
}
