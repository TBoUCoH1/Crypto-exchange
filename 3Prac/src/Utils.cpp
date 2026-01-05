#include "Utils.h"
#include "Map.h"
#include <sys/stat.h>
#include <cctype>
#include <algorithm>
#include <sstream>
#include <iomanip>


using namespace std;


Vector<string> split(const string& str, char delimiter) {
    Vector<string> tokens;
    size_t start = 0;
    size_t end = str.find(delimiter);
    while (end != string::npos) {
        tokens.push_back(trim(str.substr(start, end - start)));
        start = end + 1;
        end = str.find(delimiter, start);
    }
    tokens.push_back(trim(str.substr(start)));
    return tokens;
}

Vector<string> split(const string& str, const string& delimiter) {
    Vector<string> tokens;
    size_t start = 0;
    size_t end = str.find(delimiter);
    while (end != string::npos) {
        tokens.push_back(trim(str.substr(start, end - start)));
        start = end + delimiter.length();
        end = str.find(delimiter, start);
    }
    tokens.push_back(trim(str.substr(start, end)));
    return tokens;
}


string trim(const string& str) {
    size_t first = str.find_first_not_of(" \t\n\r");
    if (string::npos == first) return str;
    size_t last = str.find_last_not_of(" \t\n\r");
    return str.substr(first, (last - first + 1));
}


bool fileExists(const string& path) {
    struct stat buffer;
    return (stat(path.c_str(), &buffer) == 0);
}


string toUpper(const string& str) {
    string result = str;
    transform(result.begin(), result.end(), result.begin(), ::toupper);
    return result;
}


string join(const Vector<string>& vec, const string& delimiter) {
    string result = "";
    for (size_t i = 0; i < vec.size(); ++i) {
        result += vec[i];
        if (i < vec.size() - 1) {
            result += delimiter;
        }
    }
    return result;
}

string escapeSql(const string& str) {
    string result;
    for (char c : str) {
        if (c == '\'') {
            result += "''";
        } else {
            result += c;
        }
    }
    return result;
}

string SqlSecurity::escapeString(const string& str) {
    string escaped;
    for (char c : str) {
        if (c == '\'') {
            escaped += "''";
        } else if (c == ',') {
            continue;
        } else {
            escaped += c;
        }
    }
    return "'" + escaped + "'";
}

string SqlSecurity::escapeNumber(const string& numStr) {
    for (char c : numStr) {
        if (!isdigit(c) && c != '.' && c != '-') {
            return "0"; 
        }
    }
    return numStr;
}

string SqlSecurity::escapeNumber(int num) {
    return to_string(num);
}

string SqlSecurity::escapeNumber(double num) {
    ostringstream oss;
    oss << fixed << setprecision(8) << num;
    return oss.str();
}

string serializeRow(const Map& row) {
    string res;
    for (Map::Iterator it = row.begin(); it != row.end(); ++it) {
        res += it->key + ":" + it->value + ";";
    }
    return res;
}

Map deserializeRow(const string& str) {
    Map row;
    istringstream rowStream(str);
    string pairSeg;
    
    while (getline(rowStream, pairSeg, ';')) {
        if (pairSeg.empty() || 
            pairSeg.find_first_not_of(" \t\n\r") == string::npos) {
            continue;
        }
        
        istringstream pairStream(pairSeg);
        string key, value;
        
        if (getline(pairStream, key, ':')) {
            getline(pairStream, value);   
            row[trim(key)] = trim(value);
        }
    }
    return row;
}

Map csvToMap(const string& csvLine, const Vector<string>& columns) {
    Map row;
    Vector<string> values = split(csvLine, ',');
    for (size_t i = 0; i < columns.size() && i < values.size(); ++i) {
        row[columns[i]] = values[i];
    }
    return row;
}
