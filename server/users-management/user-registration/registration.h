#include <stddef.h>
#ifndef REGISTRATION_H
#define REGISTRATION_H

#define MAX_USERNAME_LEN 50
#define MAX_PASSWORD_LEN 100

struct userRecord {
    char username[MAX_USERNAME_LEN];
    char password[MAX_PASSWORD_LEN];
};

int addUser(const char *username, const char *password, char *buffer, size_t bufferSize);
int checkExistingUser(const char *username, char *buffer, size_t bufferSize);

#endif