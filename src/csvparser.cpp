#include "csvparser.h"
#include <sstream>
#include <iostream>
#include <limits>
#include <algorithm>

CSVParser::CSVParser(const std::string& filename)
    : input_(&file_), file_(filename)
{
    if (!file_.is_open()) {
        input_ = nullptr;
        std::cerr << "Error: Cannot open file " << filename << std::endl;
    }
}

CSVParser::CSVParser(std::istream& input)
    : input_(&input)
{
}


bool CSVParser::isOpen() const {
    return input_ && !input_->fail();
}


bool CSVParser::readNext(double& price) {
    if (!isOpen()) return false;

    std::string line;

    while (std::getline(*input_, line)) {
        if (!headerSkipped_) {
            headerSkipped_ = true;
            if (std::any_of(line.begin(), line.end(), ::isalpha)) {
                continue;
            }
        }

        if (parseLine(line, price)) {
            return true; 
        }
    }

    return false; 
}

bool CSVParser::parseLine(const std::string& line, double& price) {
    std::stringstream ss(line);
    ss >> price;

    if (ss.fail() || !ss.eof()) {
        return false;
    }

    return true;
}
