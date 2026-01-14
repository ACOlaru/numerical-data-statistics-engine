#include <iostream>
#include <vector>
#include <thread>
#include <queue>
#include <mutex>
#include <condition_variable>
#include <atomic>
#include <set>

#include "price.h"
#include "csvparser.h"
#include "StatisticsEngine.h"
#include "pricequeue.h"

int main() {
    std::string filename = "data/prices.csv";
    CSVParser parser(filename);

    std::vector<double> allPrices;
    double price;
    while (parser.readNext(price)) {
        allPrices.push_back(price);
    }

    std::set<StatType> stats = { StatType::MovingAverage, StatType::EMA,
                                 StatType::Min, StatType::Max,
                                 StatType::Volatility, StatType::RollingVolatility,
                                 StatType::VWAP, StatType::ZScore };

    StatisticsEngine engine(5, stats);
    PriceQueue priceQueue;
    std::atomic<bool> doneProducing(false);

    std::thread consumer([&]() {
        double p;
        while (!doneProducing || !priceQueue.empty()) {
            if (priceQueue.pop(p)) {
                engine.addPrice(p); 
            }
        }
    });

    auto producer = [&](const std::vector<double>& prices) {
        for (double p : prices) {
            priceQueue.push(p);
        }
    };

    size_t numThreads = std::thread::hardware_concurrency();
    if(numThreads == 0) numThreads = 2;
    numThreads = std::min(numThreads, allPrices.size());

    std::vector<std::thread> producers;
    size_t chunkSize = allPrices.size() / numThreads;

    for(size_t i = 0; i < numThreads; ++i) {
        size_t start = i * chunkSize;
        size_t end = (i == numThreads - 1) ? allPrices.size() : start + chunkSize;

        producers.emplace_back([start, end, &allPrices, &priceQueue](){
            for(size_t j = start; j < end; ++j) {
                priceQueue.push(allPrices[j]);
            }
        });
    }

    for(auto& t : producers) t.join();
    doneProducing = true;

    priceQueue.setDone();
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

