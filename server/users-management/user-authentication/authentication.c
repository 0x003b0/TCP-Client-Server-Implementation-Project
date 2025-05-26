#include "authentication.h"
#include <stdio.h>
#include <string.h>     
#include <errno.h>   

char lineFile[150]; //o piu? sapendo che username[50], password[100].

int logIn(const char *username, const char *password, char *buffer, size_t bufferSize) {
    FILE *usersFile;
    //struct userRecord user;

    //se l'utente è normale allora:
    usersFile = fopen("users.txt", "r");
    if (usersFile == NULL) {
        snprintf(buffer, bufferSize, "\033[1;31m[ERROR]: Error opening users file: %s\033[0m", strerror(errno));
        return -1;
    }

    //se l'utente è "admin" allora, devi aprire admin-credentials.txt ma questo è un controllo che va fatto prima.. prima faccio il controllo normale poi dopo vediamo:

    //adesso bisogna comparare username e password.
    //ogni userRecord è in una linea e sono salvati cosi: 
    //username_value1|password_value1
    //username_value2|password_value2
    //username_value3|password_value3
    //...

    while (fgets(lineFile, sizeof(lineFile), usersFile)) {
        //Controlla se l’inizio della riga corrisponde a ticket_id, e che dopo ci sia un "|"
        if(strncmp(lineFile, username, strlen(username)) == 0 && lineFile[strlen(username)] == '|') {
            //come faccio a fare il comparing anche con la password?
            fclose(usersFile);
            printTicket(lineFile, buffer, bufferSize);
            return 0;
        }
    }
    snprintf(buffer, bufferSize, "\033[1;38;5;208m[INFO]: User not found.\033[0m\n");
    fclose(usersFile);
    return -1;
}