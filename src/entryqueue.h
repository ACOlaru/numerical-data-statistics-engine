#ifndef ENTRYQUEUE_H
#define ENTRYQUEUE_H

#include <queue>
#include <mutex>
#include <condition_variable>
#include "Entry.h"

class EntryQueue {
private:
    std::queue<Entry> q;
    std::mutex mtx;
    std::condition_variable cv;
    bool done = false;

public:
    void push(const Entry& e) {
        std::lock_guard<std::mutex> lock(mtx);
        q.push(e);
        cv.notify_one();
    }

    bool pop(Entry& e) {
        std::unique_lock<std::mutex> lock(mtx);
        cv.wait(lock, [&]{ return !q.empty() || done; });
        if (q.empty()) return false;
        e = q.front();
        q.pop();
        return true;
    }

    void setDone() {
        std::lock_guard<std::mutex> lock(mtx);
        done = true;
        cv.notify_all();
    }

    bool empty() {
        std::lock_guard<std::mutex> lock(mtx);
        return q.empty();
    }
};

#endif
