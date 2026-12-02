#include <utility>
using namespace std;

template <typename T>
class Heap
{
protected:
  T* elements;
  int capacity;
  int count;

public:
  void push(T item);

private:
  void ensureCapacity(int minCapacity);
  void reheapUp(int position);
};

template <class T>
void Heap<T>::push(T item)
{
  ensureCapacity(count + 1);
  elements[count] = item;
  reheapUp(count++);
}

template <class T>
void Heap<T>::ensureCapacity(int minCapacity)
{
  if (minCapacity <= capacity) return;

  int newCapacity = capacity * 2;
  if (newCapacity < minCapacity) newCapacity = minCapacity;

  T* newElements = new T[newCapacity];
  for (int i = 0; i < count; i++) newElements[i] = elements[i];

  delete[] elements;
  elements = newElements;
  capacity = newCapacity;
}

template <class T>
void Heap<T>::reheapUp(int position)
{
  if (position <= 0) return;

  while (position > 0)
  {
    int parent = (position - 1) / 2;
    if (elements[position] <= elements[parent]) break;

    swap(elements[position], elements[parent]);
    position = parent;
  }
}

template class Heap<int>;
