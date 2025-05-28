#include <stddef.h>

#ifndef COMMANDS_H
#define COMMANDS_H
#define CANCEL_OPERATION_COMMAND "0"

void handleClientCommands(int clientSocketFd);
void menu();
int controlInputFromUser(char *bufferInputFromUser);
void findTicket(int clientSocketFd, int userChoice);
void createTicket(int clientSocketFd, int userChoice);
void assignTicket(int clientSocketFd, int userChoice);
void modifyTicket(int clientSocketFd, int userChoice);
void backToMainMenu();
int isNumber(const char *str);
void registerUser(int clientSocketFd, int userChoice);
int authenticateUser(int clientSocketFd, int userChoice, char *buffer, size_t bufferSize);
void modifyPriority(int clientSocketFd, int userChoice, int modifyChosen, char *buffer, size_t bufferSize);
void modifyStatus(int clientSocketFd, int userChoice, int modifyChosen, char *buffer, size_t bufferSize);
#endif