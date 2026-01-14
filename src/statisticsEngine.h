#ifndef STATISTICS_ENGINE_H
#define STATISTICS_ENGINE_H

#include <set>
#include <deque>
#include <limits>
#include <array>
#include <cstddef>
#include <mutex>   
#include <atomic>  
#include "Entry.h"

enum class StatType {
    MovingAverage,
    EMA,
    Min,
    Max,
    Volatility,
    RollingVolatility,
    VWAP,
    ZScore,
    Count
};

class StatisticsEngine {
private:
    size_t window_size_;
    std::deque<double> window_;
    double sum_ = 0.0;

    double mean_ = 0.0;
    double M2_ = 0.0;
    size_t count_ = 0;

    double ema_ = 0.0;
    bool emaInitialized_ = false;
    double emaAlpha_ = 0.0;

    std::deque<double> minDeque_;
    std::deque<double> maxDeque_;

    std::set<StatType> enabled_stats_;

    std::array<double, static_cast<size_t>(StatType::Count)> results_{};

    mutable std::mutex mtx_;
    void updateSlidingMinMax(double price, bool windowFull, double leaving);
    void updateResults();
public:
    StatisticsEngine(size_t window_size,
                     const std::set<StatType>& stats_to_compute);

    void addValue(const Entry& entry);                
    double getStatistic(StatType type) const;  
    void reset();                              
};

#endif 
