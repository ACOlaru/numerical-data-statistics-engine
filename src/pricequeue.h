#include <queue>
#include <mutex>
#include <condition_variable>

class PriceQueue {
    std::queue<double> q;
    std::mutex mtx;
    std::condition_variable cv;
    bool done = false;

public:
    void push(double p) {
        std::lock_guard<std::mutex> lock(mtx);
        q.push(p);
        cv.notify_one();
    }

    bool pop(double &p) {
        std::unique_lock<std::mutex> lock(mtx);
        cv.wait(lock, [&]{ return !q.empty() || done; });
        if (q.empty()) return false;
        p = q.front();
        q.pop();
        return true;
    }

    void setDone() {
        std::lock_guard<std::mutex> lock(mtx);
        done = true;
        cv.notify_all();
    }

    bool empty() {
        return q.empty();
    }
};
