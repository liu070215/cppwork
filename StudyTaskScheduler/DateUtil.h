#ifndef DATEUTIL_H
#define DATEUTIL_H
#include <string>

bool isLeapYear(int year);
int daysInMonth(int year, int month);
bool isValidDate(int year, int month, int day);
bool isValidDateString(const std::string& s);
int dateToSerial(const std::string& s);
std::string systemDateString();

#endif
