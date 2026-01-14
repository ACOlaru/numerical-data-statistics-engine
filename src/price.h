#ifndef PRICE_H
#define PRICE_H

class Price {
private:
    double value_;

public:
    Price(double value) : value_(value) {};

    double value() const {return value_;}
};

#endif