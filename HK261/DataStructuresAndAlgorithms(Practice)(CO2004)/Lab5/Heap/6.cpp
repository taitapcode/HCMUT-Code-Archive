#include <functional>
#include <queue>
#include <vector>
using namespace std;

int leastAfter(vector<int>& nums, int k)
{
  // STUDENT ANSWER
  priority_queue<int, vector<int>, greater<int>> minHeap(nums.begin(), nums.end());

  while (k--)
  {
    int top = minHeap.top();
    minHeap.pop();
    minHeap.push(top * 2);
  }

  return minHeap.top();
}
