#include <iostream>
#include <string>
#include <utility>
using namespace std;

class PrinterQueue
{
  struct Request
  {
    int priority;
    int order;
    string fileName;
    bool operator<(const Request& other) const
    {
      if (priority == other.priority) return order > other.order;
      return priority < other.priority;
    }
  };

  Request heap[1005];
  int count = 0;
  int counter = 0;

  void reheapUp(int index)
  {
    while (index > 0)
    {
      int par = (index - 1) / 2;
      if (heap[index] < heap[par]) break;
      swap(heap[index], heap[par]);
      index = par;
    }
  }

  void reheapDown(int index)
  {
    while (2 * index + 1 < count)
    {
      int largest = index * 2 + 1;
      int right = index * 2 + 2;

      if (right < count && heap[largest] < heap[right]) largest = right;
      if (!(heap[index] < heap[largest])) break;

      swap(heap[index], heap[largest]);
      index = largest;
    }
  }

public:
  void addNewRequest(int priority, string fileName)
  {
    heap[count] = {priority, counter++, fileName};
    reheapUp(count++);
  }

  void print()
  {
    if (!count)
    {
      cout << "No file to print" << endl;
      return;
    }

    cout << heap[0].fileName << endl;
    heap[0] = heap[--count];
    if (count > 0) reheapDown(0);
  }
};
