#ifndef ENCODING_H
#define ENCODING_H
// MSVC: force narrow string literals to be emitted as UTF-8.
// Combined with SetConsoleOutputCP(65001) in main(), Chinese text displays correctly.
#ifdef _MSC_VER
#pragma execution_character_set("utf-8")
#endif
#endif
