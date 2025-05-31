#include "authentication.h"
#include <stdio.h>
#include <string.h>     
#include <errno.h>  

char lineFile[200];

int logIn(const char *username, const char *password, char *buffer, size_t bufferSize) {
    FILE *usersFile;
    char *fileUsername, *filePassword;

    if(strcmp(username, "admin") == 0) {
        usersFile = fopen("admin-credentials.txt", "r");
    } else {
        usersFile = fopen("users.txt", "r");
    }

    if (usersFile == NULL) {
        snprintf(buffer, bufferSize, "\033[1;31m[ERROR]: Error opening users authentication file: %s\033[0m", strerror(errno));
        return -1;
    }

    while (fgets(lineFile, sizeof(lineFile), usersFile)) {
        lineFile[strcspn(lineFile, "\n")] = 0;

        fileUsername = strtok(lineFile, "|");
        filePassword = strtok(NULL, "|"); 

        if(fileUsername && filePassword && strcmp(fileUsername, username) == 0 && strcmp(filePassword, password) == 0) {
            fclose(usersFile);
            snprintf(buffer, bufferSize, "\033[1;32m[SUCCESS]: User authenticated successfully.\033[0m");
            return 0;
        }
    }
    snprintf(buffer, bufferSize, "\033[1;38;5;208m[INFO]: User not found.\033[0m");
    fclose(usersFile);
    return 1;
}