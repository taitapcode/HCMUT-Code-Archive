#include <utility>
using namespace std;

template <class T>
class Sorting
{
public:
  /* Function to print an array */
  static void printArray(T* start, T* end);

  // Helping functions go here
  static void reheapDown(T* maxHeap, int n, int i)
  {
    if (i < 0) return;
    while (2 * i + 1 < n)
    {
      int largest = 2 * i + 1, right = 2 * i + 2;
      if (right < n && maxHeap[right] > maxHeap[largest]) largest = right;
      if (maxHeap[i] >= maxHeap[largest]) return;
      swap(maxHeap[i], maxHeap[largest]);
      i = largest;
    }
  }

  static void heapSort(T* start, T* end)
  {
    // TODO
    int n = end - start;
    if (!n) return;
    if (n == 1) return Sorting<T>::printArray(start, end);

    for (int i = n / 2 - 1; i >= 0; i--) reheapDown(start, n, i);
    for (int i = n - 1; i > 0; i--)
    {
      swap(start[0], start[i]);
      reheapDown(start, i, 0);
    }

    Sorting<T>::printArray(start, end);
  }
};
