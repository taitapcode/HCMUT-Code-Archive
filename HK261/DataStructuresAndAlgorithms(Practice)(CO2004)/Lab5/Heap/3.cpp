#include <utility>
using namespace std;

void reheapDown(int maxHeap[], int numberOfElements, int index)
{
  if (index < 0) return;
  while (2 * index + 1 < numberOfElements)
  {
    int largest = 2 * index + 1, right = 2 * index + 2;
    if (right < numberOfElements && maxHeap[right] > maxHeap[largest]) largest = right;
    if (maxHeap[index] >= maxHeap[largest]) return;
    swap(maxHeap[index], maxHeap[largest]);
    index = largest;
  }
}

void reheapUp(int maxHeap[], int numberOfElements, int index)
{
  if (index <= 0) return;

  while (index > 0)
  {
    int parent = (index - 1) / 2;
    if (maxHeap[index] <= maxHeap[parent]) break;

    swap(maxHeap[index], maxHeap[parent]);
    index = parent;
  }
}
