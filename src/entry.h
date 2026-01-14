#ifndef ENTRY_H
#define ENTRY_H

class Entry {
private:
    double value_;

public:
    Entry(double value) : value_(value) {};

    double value() const {return value_;}
};

#endif