#include <iostream>
#include <vector>
#include <thread>
#include <atomic>
#include <set>

#include "Entry.h"
#include "entryqueue.h"
#include "StatisticsEngine.h"
#include "csvparser.h"

int main() {
    CSVParser parser("data/entries.csv");

    std::vector<Entry> allEntries;
    double value;
    while (parser.readNext(value)) {
        allEntries.emplace_back(value);
    }

    std::set<StatType> stats = {
        StatType::MovingAverage, StatType::EMA, StatType::Min,
        StatType::Max, StatType::Volatility, StatType::RollingVolatility,
        StatType::VWAP, StatType::ZScore
    };

    StatisticsEngine engine(5, stats);
    EntryQueue queue;
    std::atomic<bool> done(false);

    // Consumer thread
    std::thread consumer([&]() {
        Entry e(0);
        while (!done || !queue.empty()) {
            if (queue.pop(e)) {
                engine.addValue(e);
            }
        }
    });

    // Producer threads
    size_t numThreads = std::thread::hardware_concurrency();
    if (numThreads == 0) numThreads = 2;
    numThreads = std::min(numThreads, allEntries.size());
    std::vector<std::thread> producers;
    size_t chunkSize = allEntries.size() / numThreads;

    for (size_t i = 0; i < numThreads; ++i) {
        size_t start = i * chunkSize;
        size_t end = (i == numThreads - 1) ? allEntries.size() : start + chunkSize;

        producers.emplace_back([start, end, &allEntries, &queue]() {
            for (size_t j = start; j < end; ++j) {
                queue.push(allEntries[j]);
            }
        });
    }

    for (auto& t : producers) t.join();
    done = true;
    queue.setDone();
    consumer.join();

    std::cout << "Moving Average: " << engine.getStatistic(StatType::MovingAverage) << "\n";
    std::cout << "EMA: " << engine.getStatistic(StatType::EMA) << "\n";
    std::cout << "Min: " << engine.getStatistic(StatType::Min) << "\n";
    std::cout << "Max: " << engine.getStatistic(StatType::Max) << "\n";
    std::cout << "Volatility: " << engine.getStatistic(StatType::Volatility) << "\n";
    std::cout << "RollingVolatility: " << engine.getStatistic(StatType::RollingVolatility) << "\n";
    std::cout << "VWAP: " << engine.getStatistic(StatType::VWAP) << "\n";
    std::cout << "ZScore: " << engine.getStatistic(StatType::ZScore) << "\n";

    return 0;
}
