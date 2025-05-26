#include <stddef.h>
//questo serve quando voglio includere il file commands.h in più file .c, io lo includo solo in commands.c del client, ma in un futuro potrei volerlo includere in altri file .c
#ifndef COMMANDS_H
#define COMMANDS_H

// Serve per indicare il comando di annullamento dell'operazione
#define CANCEL_OPERATION_COMMAND "0"

void handleClientCommands(int clientSocketFd);

void menu();
int controlInputFromUser(char *bufferInputFromUser);

// Funzioni utili al client per inviare le richieste al server
void findTicket(int clientSocketFd, int userChoice);
void createTicket(int clientSocketFd, int userChoice); //qui userChoise viene passato al server perchè gli serve anche a lui
void assignTicket(int clientSocketFd, int userChoice);
//void modifyTicket(int clientSocketFd);
void backToMainMenu();
int isNumber(const char *str);
void registerUser(int clientSocketFd, int userChoice);
int authenticateUser(int clientSocketFd, int userChoice, char *buffer, size_t bufferSize);

#endif