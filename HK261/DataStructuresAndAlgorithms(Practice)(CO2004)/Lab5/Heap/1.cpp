template <class T>
class Heap
{
protected:
  T* elements;
  int capacity;
  int count;

public:
  void push(T item);

  bool isEmpty();
  bool contains(T item);
  T peek();
  bool pop();
  int size();

private:
  void ensureCapacity(int minCapacity);
  void reheapUp(int position);
  void reheapDown(int position);
};

template <class T>
int Heap<T>::size()
{
  return count;
}

template <class T>
bool Heap<T>::isEmpty()
{
  return !count;
}

template <class T>
T Heap<T>::peek()
{
  if (isEmpty()) return -1;
  return elements[0];
}

template <class T>
bool Heap<T>::contains(T item)
{
  for (int i = 0; i < count; i++)
    if (elements[i] == item) return true;

  return false;
}

template <class T>
bool Heap<T>::pop()
{
  if (isEmpty()) return false;
  elements[0] = elements[--count];
  if (count) reheapDown(0);
  return true;
}

template class Heap<int>;
