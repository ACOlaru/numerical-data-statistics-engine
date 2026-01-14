#include "StatisticsEngine.h"
#include <cmath>
#include <mutex>
#include <numeric> 
#include <iostream>

StatisticsEngine::StatisticsEngine(
    size_t window_size,
    const std::set<StatType>& stats_to_compute)
    : window_size_(window_size),
      enabled_stats_(stats_to_compute),
      emaAlpha_(2.0 / (window_size + 1)) {}

void StatisticsEngine::addPrice(double price) {
    std::lock_guard<std::mutex> lock(mtx_);

    bool needWindow =
        enabled_stats_.count(StatType::MovingAverage) ||
        enabled_stats_.count(StatType::Min) ||
        enabled_stats_.count(StatType::Max) ||
        enabled_stats_.count(StatType::RollingVolatility) ||
        enabled_stats_.count(StatType::VWAP) ||
        enabled_stats_.count(StatType::ZScore);

    double leaving = 0.0;
    bool windowFull = false;

    // --- Maintain sliding window ---
    if (needWindow) {
        window_.push_back(price);
        // std::cout<<price<<"in \n";

        if (window_.size() > window_size_) {
            leaving = window_.front();
            // std::cout<<leaving<<" out \n";
            window_.pop_front();
            windowFull = true;
        }
    }

    // --- Moving Average ---
    if (enabled_stats_.count(StatType::MovingAverage)) {
        sum_ += price;
        if (windowFull) {
            sum_ -= leaving;
        } 
        results_[static_cast<size_t>(StatType::MovingAverage)] =
            window_.empty() ? 0.0 : sum_ / window_.size();
    }

    // --- EMA ---
    if (enabled_stats_.count(StatType::EMA)) {
        if (!emaInitialized_) {
            ema_ = price;
            emaInitialized_ = true;
        } else {
            ema_ = emaAlpha_ * price + (1.0 - emaAlpha_) * ema_;
        }
        results_[static_cast<size_t>(StatType::EMA)] = ema_;
    }

    // --- Min / Max ---
    if (enabled_stats_.count(StatType::Min) || enabled_stats_.count(StatType::Max)) {
        updateSlidingMinMax(price, windowFull, leaving);
    }

    // --- Volatility (all prices so far) ---
    if (enabled_stats_.count(StatType::Volatility)) {
        count_++;
        double delta = price - mean_;
        mean_ += delta / count_;
        M2_ += delta * (price - mean_);
        results_[static_cast<size_t>(StatType::Volatility)] =
            (count_ < 2) ? 0.0 : std::sqrt(M2_ / (count_ - 1)); // sample SD
    }

    // --- Rolling Volatility (window only) ---
    if (enabled_stats_.count(StatType::RollingVolatility) && window_.size() >= 2) {
        double windowMean = std::accumulate(window_.begin(), window_.end(), 0.0) / window_.size();
        double var = 0.0;
        for (double v : window_) var += (v - windowMean) * (v - windowMean);
        var /= window_.size(); // population SD for rolling
        results_[static_cast<size_t>(StatType::RollingVolatility)] = std::sqrt(var);
    }

    // --- VWAP (assume volume=1 per price) ---
    if (enabled_stats_.count(StatType::VWAP) && !window_.empty()) {
        double sumPrice = std::accumulate(window_.begin(), window_.end(), 0.0);
        results_[static_cast<size_t>(StatType::VWAP)] = sumPrice / window_.size();
    }

    // --- ZScore ---
    if (enabled_stats_.count(StatType::ZScore) && window_.size() >= 2) {
        double ma = results_[static_cast<size_t>(StatType::MovingAverage)];
        double rv = results_[static_cast<size_t>(StatType::RollingVolatility)];
        results_[static_cast<size_t>(StatType::ZScore)] = rv > 0.0 ? (price - ma) / rv : 0.0;
    }
}

void StatisticsEngine::updateSlidingMinMax(double price, bool windowFull, double leaving) {
    // --- Min ---
    if (enabled_stats_.count(StatType::Min)) {
        while (!minDeque_.empty() && minDeque_.back() > price) minDeque_.pop_back();
        minDeque_.push_back(price);

        if (windowFull && minDeque_.front() == leaving) minDeque_.pop_front();
        results_[static_cast<size_t>(StatType::Min)] = minDeque_.front();
    }

    // --- Max ---
    if (enabled_stats_.count(StatType::Max)) {
        while (!maxDeque_.empty() && maxDeque_.back() < price) maxDeque_.pop_back();
        maxDeque_.push_back(price);

        if (windowFull && maxDeque_.front() == leaving) maxDeque_.pop_front();
        results_[static_cast<size_t>(StatType::Max)] = maxDeque_.front();
    }
}

double StatisticsEngine::getStatistic(StatType type) const {
    std::lock_guard<std::mutex> lock(mtx_);
    return results_[static_cast<size_t>(type)];
}

void StatisticsEngine::reset() {
    std::lock_guard<std::mutex> lock(mtx_);
    window_.clear();
    minDeque_.clear();
    maxDeque_.clear();
    sum_ = 0.0;
    mean_ = 0.0;
    M2_ = 0.0;
    count_ = 0;
    ema_ = 0.0;
    emaInitialized_ = false;
    results_.fill(0.0);
}
