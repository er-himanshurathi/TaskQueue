# TaskQueue
Implement a thread-safe in-memory task queue

a brief note describing:
your design choices 
data structures used
how you handled thread safety
any assumptions or trade-offs

Key Design Decisions and data structure used:
set vs priority_queue: A standard priority queue does not allow you to remove an element from the middle of the heap. By using a set, we maintain a balanced BST where removal by value is O(log n).
The id_map: This acts as an index. Without it, removeById would require a linear scan (O(n)) of the set. With the map, we find the exact Task object in O(1)$ and then tell the set to remove that specific object in O(log n).
Thread Safety: We use a std::mutex with std::lock_guard. This ensures that even if one thread is adding while another is fetching, the internal pointers of the set and map remain valid.

Prerequisites
Ensure you have a C++17 compliant compiler installed:
Linux/macOS: g++ 
Windows: Visual Studio 2017+ or MinGW-w64

File Setup:
Save the implementation and the test code into a single file, or download it from GITHUB.

Compile Commands:
LINUX: g++ -std=c++17 -pthread taskQueue1.cpp -o taskQueue1
Windows: g++ -std=c++17 task_queue_test.cpp -o task_queue_test.exe

Run:

Linux: ./taskQueue1
Windows:  taskQueue1.exe

