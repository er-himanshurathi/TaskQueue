#include <iostream>
#include <vector>
#include <set>
#include <unordered_map>
#include <mutex>
#include <chrono>
#include <string>
#include <cassert>
#include <thread>

using namespace std;
struct Task {
    std::string id;
    int priority;
    std::chrono::system_clock::time_point timestamp;

    bool operator<(const Task& other) const {
        // Higher priority value comes first (e.g., 10 > 5)
        if (priority != other.priority) {
            return priority > other.priority;
        }
        // If priorities match, earlier timestamp comes first.
        if (timestamp != other.timestamp) {
            return timestamp < other.timestamp;
        }
        // ID is case above two fails. 
        return id < other.id;
    }
};

class TaskQueue {
private:
    // std::set keeps tasks sorted automatically based on operator<
    std::set<Task> tasks;
    // unordered_map allows O(1) lookup to find a task's metadata by ID
    std::unordered_map<std::string, Task> id_map;
    // Mutex protects from race conditions
    std::mutex mtx;

public:
    // Adds a task: O(log N) for set insertion, O(1) for map insertion
    void addTask(const std::string& id, int priority) {
        std::lock_guard<std::mutex> lock(mtx); // Automatic unlock when out of scope

        auto now = std::chrono::system_clock::now();
        Task newTask{ id, priority, now };

        tasks.insert(newTask);
        id_map[id] = newTask;
    }

    // Fetches and removes the next task. Returns false if empty.
    bool fetchNext(Task& outTask) {
        std::lock_guard<std::mutex> lock(mtx);

        if (tasks.empty()) {
            return false; // false if task is empty.
        }

        auto it = tasks.begin();
        outTask = *it;

        // Clean up both tracking containers
        id_map.erase(outTask.id);
        tasks.erase(it);

        return true;
    }

    // Removes a specific task by ID: O(log N)
    bool removeById(const std::string& id) {
        std::lock_guard<std::mutex> lock(mtx);

        auto it = id_map.find(id);
        if (it == id_map.end()) {
            return false; // Task ID not found
        }

        tasks.erase(it->second);
        // Erase from the ID index
        id_map.erase(it);

        return true;
    }
};


void runTests() {
    TaskQueue tq;
    Task result;

    // 1. Test Retrieval Order (Priority)
    tq.addTask("low", 10);
    tq.addTask("high", 50);
    assert(tq.fetchNext(result) == true);
    assert(result.id == "high");
    std::cout << "Priority test: Passed\n";

    // 2. Test Tie-breaking (Timestamp)
    tq.addTask("first", 100);
    std::this_thread::sleep_for(std::chrono::milliseconds(2)); // Ensure clock tick
    tq.addTask("second", 100);

    tq.fetchNext(result);
    assert(result.id == "first");
    std::cout << "Timestamp tie-break: Passed\n";

    // 3. Test Manual Removal
    tq.addTask("to-be-deleted", 500);
    assert(tq.removeById("to-be-deleted") == true);
    tq.fetchNext(result);
    assert(result.id == "second"); // Should skip deleted and get the next one
    std::cout << "Removal by ID: Passed\n";

    // 4. Test Concurrency
    // Multiple threads hammering the queue
    std::vector<std::thread> workers;
    for (int i = 0; i < 50; ++i) {
        workers.emplace_back([&tq, i]() {
            tq.addTask("concurrent-" + std::to_string(i), i);
            });
    }

    for (auto& w : workers) w.join();

    int count = 0;
    while (tq.fetchNext(result)) { count++; }
    // We expect 50 tasks from the loop plus any leftovers from previous tests
    assert(count >= 50);
    std::cout << "Basic concurrency: Passed\n";
}

int main() {
    runTests();
    return 0;
}