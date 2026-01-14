# Multithreaded Statistics Engine (C++)

A thread-safe, extensible C++ statistics engine for computing real-time and rolling statistics over a stream of numerical entries.
Designed with modern C++, concurrency, and financial-style analytics in mind, but generic enough to work with any numeric data (prices, metrics, sensor values, signals, etc.).

## Features

- Generic Entry abstraction
- Sliding window analytics
- Online (streaming) statistics
- Multithreaded producer–consumer architecture
- Thread-safe statistics computation

## Supported Statistics

The engine computes the following statistics (enabled selectively):
- Moving Average
- Exponential Moving Average (EMA)
- Minimum
- Maximum
- Volatility (online / full stream)
- Rolling Volatility (window-based)
- VWAP (currently equivalent to average; extensible to real volume support)
- Z-Score

All statistics operate on a stream of generic numeric values.

## Architecture Overview

1️⃣ Entry Abstraction

````
class Entry {
    double value_;
};
````

- Encapsulates a single numeric measurement
- Keeps the engine data-agnostic
- Can represent prices, metrics, signals, sensor values, etc.

2️⃣ Producer–Consumer Model

- Multiple producer threads
    - Read entries from CSV
    - Push entries into a thread-safe queue

- Single consumer thread
    - Pops entries
    - Feeds them into the statistics engine

This design ensures:
- High throughput
- Safe concurrent ingestion
- Deterministic statistics updates

3️⃣ Statistics Engine

- Maintains:
    - Sliding window (std::deque)
    - Online variance (Welford’s algorithm)
    - Deques for efficient min/max
- Computes only enabled statistics to avoid unnecessary work
- Fully thread-safe

## Project Structure

````
src/
├── main.cpp
├── entry.h
├── entryqueue.h
├── statisticsEngine.h
├── statisticsEngine.cpp
├── csvparser.h
├── csvparser.cpp
data/
└── entries.csv
````

## Build & Run

🔹 Requirements
- C++17 compatible compiler
- POSIX threads support

🔹 Compile 
````
g++ -std=c++17 -pthread src/*.cpp -o numerical-data-statisctics-engine
````
🔹 Run
````
./numerical-data-statisctics-engine
````
