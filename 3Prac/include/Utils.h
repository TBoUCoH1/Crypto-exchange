#ifndef UTILS_H
#define UTILS_H

#include <string>
#include "Vector.h"
#include "Map.h"

Vector<std::string> split(const std::string& str, char delimiter);
Vector<std::string> split(const std::string& str, const std::string& delimiter);

std::string trim(const std::string& str);
bool fileExists(const std::string& path);
std::string toUpper(const std::string& str);
std::string join(const Vector<std::string>& vec, const std::string& delimiter);
std::string escapeSql(const std::string& str);


class SqlSecurity {
public:
    static std::string escapeString(const std::string& str);
    static std::string escapeNumber(const std::string& numStr);
    static std::string escapeNumber(int num);
    static std::string escapeNumber(double num);
};

std::string serializeRow(const Map& row);
Map deserializeRow(const std::string& str);
Map csvToMap(const std::string& csvLine, const Vector<std::string>& columns);

#endif