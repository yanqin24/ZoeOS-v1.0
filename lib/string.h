#ifndef ZOEOS_STRING_H
#define ZOEOS_STRING_H

#include "types.h"

size_t strlen(const char* s);
int    strcmp(const char* a, const char* b);
int    strncmp(const char* a, const char* b, size_t n);
char*  strcpy(char* dst, const char* src);
char*  strncpy(char* dst, const char* src, size_t n);
char*  strcat(char* dst, const char* src);
void*  memset(void* ptr, int value, size_t num);
void*  memcpy(void* dst, const void* src, size_t num);
char*  strchr(const char* s, int c);
void   itoa(int value, char* buf, int base);

#endif
