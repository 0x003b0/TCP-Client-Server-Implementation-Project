#include <stddef.h>
#ifndef AUTHENTICATION_H
#define AUTHENTICATION_H

int logIn(const char *username, const char *password, char *buffer, size_t bufferSize);

#endif