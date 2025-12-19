#ifndef UTILS_H
#define UTILS_H

#include <iostream>
#include <string>
#include <vector>
#include <sstream>
#include <fstream>
#include <algorithm>
#include <ctime>
#include <iomanip>

namespace Utils {

    // Trim whitespace from start and end
    inline std::string trim(const std::string& str) {
        size_t first = str.find_first_not_of(' ');
        if (std::string::npos == first) {
            return str;
        }
        size_t last = str.find_last_not_of(' ');
        return str.substr(first, (last - first + 1));
    }

    // Split string by delimiter
    inline std::vector<std::string> split(const std::string& s, char delimiter) {
        std::vector<std::string> tokens;
        std::string token;
        std::istringstream tokenStream(s);
        while (std::getline(tokenStream, token, delimiter)) {
            tokens.push_back(trim(token));
        }
        return tokens;
    }

    // Simple deterministic hash for demo (Sum of ASCII)
    inline size_t hashPassword(const std::string& password) {
        size_t hash = 0;
        for (char c : password) {
            hash += (size_t)c;
        }
        return hash;
    }

    // Get current time as string YYYY-MM-DD HH:MM
    inline std::string getCurrentTime() {
        time_t now = time(0);
        struct tm tstruct;
        char buf[80];
        tstruct = *localtime(&now);
        strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M", &tstruct);
        return std::string(buf);
    }
}

#endif // UTILS_H
