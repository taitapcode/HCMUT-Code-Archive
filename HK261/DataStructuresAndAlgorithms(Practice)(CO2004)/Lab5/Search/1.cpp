int binarySearch(int arr[], int left, int right, int x)
{
  int mid = (left + right) / 2;
  if (x == arr[mid]) return mid;
  if (x > arr[mid]) return binarySearch(arr, mid + 1, right, x);
  return binarySearch(arr, left, mid - 1, x);
}
