#ifndef CSV_PARSER_H
#define CSV_PARSER_H

#include <string>
#include <vector>
#include <fstream>
#include <istream>

/*
 * Read numeric price data from a CSV file or input stream
 */

class CSVParser {
public:
    explicit CSVParser(const std::string& filename);
    explicit CSVParser(std::istream& input);

    bool readNext(double& price);
    bool isOpen() const;
private:
    std::istream* input_;      
    std::ifstream file_;    
    bool headerSkipped_ = false;
    bool parseLine(const std::string& line, double& price);
};

#endif
