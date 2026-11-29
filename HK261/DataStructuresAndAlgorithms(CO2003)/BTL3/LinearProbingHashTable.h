#ifndef DSA_LINEAR_PROBING_HASH_TABLE_H
#define DSA_LINEAR_PROBING_HASH_TABLE_H
#include <vector>

#include "support/IHashTable.h"

// Q1: fixed-capacity linear probing, without erase or resizing.
// Students choose the private representation and hash function.
class LinearProbingHashTable : public IHashTable
{
private:
  // TODO Q1: slots, occupancy, hash function and private helpers.
  struct Slot
  {
    std::string key;
    int value;
  };

  std::vector<Slot> slots;
  std::size_t count;

  static std::size_t hash(const std::string& key)
  {
    std::size_t h = 5381;
    for (unsigned char c : key) h = h * 33 + c;
    return h;
  }

public:
  explicit LinearProbingHashTable(std::size_t capacity = 101) : slots(capacity ? capacity : 1), count(0) {}
  bool insert(const std::string& key, int value) override
  {
    if (key.empty() || count == slots.size()) return false;

    const std::size_t capacity = slots.size();
    std::size_t idx = hash(key) % capacity;

    for (std::size_t step = 0; step < capacity; step++)
    {
      if (slots[idx].key == key) return false;
      if (slots[idx].key.empty())
      {
        slots[idx].key = key;
        slots[idx].value = value;
        count++;
        return true;
      }
      idx = (idx + 1) % capacity;
    }

    return false;
  }
  bool find(const std::string& key, int& value) const override
  {
    if (key.empty()) return false;

    const std::size_t capacity = slots.size();
    std::size_t idx = hash(key) % capacity;

    for (std::size_t step = 0; step < capacity; step++)
    {
      if (slots[idx].key == key)
      {
        value = slots[idx].value;
        return true;
      }
      if (slots[idx].key.empty()) return false;
      idx = (idx + 1) % capacity;
    }

    return false;
  }
};
#endif
