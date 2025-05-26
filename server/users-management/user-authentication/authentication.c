#include "authentication.h"
#include <stdio.h>
#include <string.h>     
#include <errno.h>   

char lineFile[200]; //o piu? sapendo che username[50], password[100].

int logIn(const char *username, const char *password, char *buffer, size_t bufferSize) {
    FILE *usersFile;
    char *fileUsername, *filePassword;

    //se l'utente è admin apre admin-credentials.txt se invece è normale allora deve aprire users.txt:

    if(strcmp(username, "admin") == 0) {
        usersFile = fopen("admin-credentials.txt", "r");
    } else {
        usersFile = fopen("users.txt", "r");
    }

    if (usersFile == NULL) {
        snprintf(buffer, bufferSize, "\033[1;31m[ERROR]: Error opening users authentication file: %s\033[0m", strerror(errno));
        return -1;
    }

    //se l'utente è "admin" allora, deve aprire admin-credentials.txt:
    

    //adesso bisogna comparare username e password.
    //ogni userRecord è in una linea e sono salvati cosi: 
    //username_value1|password_value1
    //username_value2|password_value2
    //username_value3|password_value3
    //...

    while (fgets(lineFile, sizeof(lineFile), usersFile)) {
        // Rimuove newline alla fine (se presente)
        lineFile[strcspn(lineFile, "\n")] = 0;

        // Spezza la linea in "username" e "password"
        fileUsername = strtok(lineFile, "|");
        filePassword = strtok(NULL, "|"); 

        if(fileUsername && filePassword && strcmp(fileUsername, username) == 0 && strcmp(filePassword, password) == 0) {
            fclose(usersFile);
            snprintf(buffer, bufferSize, "\033[1;32m[SUCCESS]: User authenticated successfully.\033[0m\n");
            return 0;
        }
    }
    snprintf(buffer, bufferSize, "\033[1;38;5;208m[INFO]: User not found.\033[0m\n");
    fclose(usersFile);
    return 1; //qui return 1 perchè l'username non esiste
}