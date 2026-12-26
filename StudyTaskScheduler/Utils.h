#ifndef UTILS_H
#define UTILS_H
#include <string>
#include <vector>

std::string trim(const std::string& s);
int displayWidth(const std::string& s);
std::string padRight(const std::string& s, int width);
std::string truncateToWidth(const std::string& s, int width);
std::vector<std::string> split(const std::string& s, char delim);
bool parseInt(const std::string& s, int& out);

#endif
