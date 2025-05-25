#include "registration.h"
#include <stdio.h>
#include <string.h>     // per strerror()
#include <errno.h>      // per errno
#include <unistd.h>     // per getuid()

char line[150];

int addUser(const char *username, const char *password, char *buffer, size_t bufferSize) {

    if (getuid() != 0) {
    snprintf(buffer, bufferSize, "\033[1;31m[ERROR]: Only root can register new users.\033[0m\n");
    return -1;
    }

    FILE *usersFile;
    struct userRecord user;

    usersFile = fopen("users.txt", "a+");
    if (usersFile == NULL) {
        snprintf(buffer, bufferSize, "\033[1;31m[ERROR]: Error opening users file: %s\033[0m", strerror(errno));
        return -1;
    }

    /*
    TODO: CONTROLLARE SE L'USER ESISTE GIÀ
    */

    //Quindi andrà ad aggiungere username password in una riga, come farlo?
    //USERNAME ricevuto dal client
    snprintf(user.username, sizeof(user.username), "%s", username);
    //PASSWORD ricevuto dal client
    snprintf(user.password, sizeof(user.password), "%s", password);

    //aggiunge dati nel file users.txt cosi: 
    //username|password
    fprintf(usersFile, "%s|%s\n", user.username, user.password);

    //invia dati al client:
    snprintf(buffer, bufferSize, "\033[1;32m[SUCCESS]: New user registrated successfully.\033[0m\n");
    fclose(usersFile);
    return 0; //0 sta per success
}