#include "registration.h"
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <sys/file.h>

//char line[150];

int addUser(const char *username, const char *password, char *buffer, size_t bufferSize) {
    FILE *usersFile;
    struct userRecord user;

    if ((checkExistingUser(username, buffer, bufferSize)) == 0) {

        usersFile = fopen("users.txt", "a+");
        if (usersFile == NULL) {
            snprintf(buffer, bufferSize, "\033[1;31m[ERROR]: Error opening users file: %s\033[0m", strerror(errno));
            return -1;
        }

        if(flock(fileno(usersFile), LOCK_EX) == -1) {
            snprintf(buffer, bufferSize, "Error locking users File: %s", strerror(errno));
            fclose(usersFile);
            return -1;
        }

        snprintf(user.username, sizeof(user.username), "%s", username);
        snprintf(user.password, sizeof(user.password), "%s", password);
        fprintf(usersFile, "%s|%s\n", user.username, user.password);
        snprintf(buffer, bufferSize, "\033[1;32m[SUCCESS]: New user registrated successfully.\033[0m");
        flock(fileno(usersFile), LOCK_UN);
        fclose(usersFile);
        return 0;
    }
    return 1;
}

int checkExistingUser(const char *username, char *bufferCheckUser, size_t bufferCheckUserSize) {
    FILE *usersFile;
    char line[200];

    usersFile = fopen("users.txt", "r");
    if (usersFile == NULL) {
        snprintf(bufferCheckUser, bufferCheckUserSize, "\033[1;31m[ERROR]: Error opening users file: %s\033[0m", strerror(errno));
        return -1;
    }
    
    while (fgets(line, sizeof(line), usersFile)) {
        //verifica che la riga inizi proprio con l’user cercato, seguito dal separatore '|'
        if(strncmp(line, username, strlen(username)) == 0 && line[strlen(username)] == '|') {
            fclose(usersFile);
            snprintf(bufferCheckUser, bufferCheckUserSize, "\033[1;33m[INFO]: User already exists.\033[0m");
            return 1;
        }
    }
    fclose(usersFile);
    return 0;
}