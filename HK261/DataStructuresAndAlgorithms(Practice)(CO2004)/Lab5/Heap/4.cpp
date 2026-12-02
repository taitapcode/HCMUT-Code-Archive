template <class T>
class Heap
{
protected:
  T* elements;
  int capacity;
  int count;

public:
  void push(T item);
  int getItem(T item);
  void remove(T item);
  void clear();

private:
  void ensureCapacity(int minCapacity);
  void reheapUp(int position);
  void reheapDown(int position);
};

template <class T>
int Heap<T>::getItem(T item)
{
  // TODO: return the index of item in heap
  for (int i = 0; i < count; i++)
    if (elements[i] == item) return i;

  return -1;
}

template <class T>
void Heap<T>::remove(T item)
{
  // TODO: remove the element with value equal to item
  int idx = getItem(item);
  if (idx < 0) return;
  elements[idx] = elements[--count];

  if (idx >= count) return;
  if (idx > 0 && elements[idx] > elements[(idx - 1) / 2]) return reheapUp(idx);
  reheapDown(idx);
}

template <class T>
void Heap<T>::clear()
{
  delete[] elements;
  capacity = 10;
  count = 0;
  elements = new T[capacity];
}
