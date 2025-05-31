#include "commands.h"
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <unistd.h>

char ticket_title[50], ticket_ID[10], ticket_description[200], ticket_priority[3], ticket_status[10], ticket_assignedAgent[10];
char bufferSendDataToServer[2024];
char bufferReceivedDataFromServer[5000];

int exitFlag = 0;
int isAdmin = 0;
int chosenFieldToModify;

void handleClientCommands(int clientSocketFd) {
    char bufferInputFromUser[100];

    while (!exitFlag) {
        menu();
        int userChoice = controlInputFromUser(bufferInputFromUser);
        memset(bufferInputFromUser, 0, sizeof(bufferInputFromUser));

        if (userChoice <= 0) {
            continue;
        }

        switch (userChoice) {
        case 1:
            findTicket(clientSocketFd, userChoice);
            break;
        case 2:
            createTicket(clientSocketFd, userChoice);
            break;
        case 3:
            assignTicket(clientSocketFd, userChoice);
            break;
        case 4:
            modifyTicket(clientSocketFd, userChoice);
            break;
        case 5:
            registerUser(clientSocketFd, userChoice);
            break;
        case 6:
            exitFlag = 1;
            printf("\033[1;32m[INFO]: Exiting the program...\033[0m\n");
            sleep(1);
            break;
        }
        memset(bufferSendDataToServer, 0, sizeof(bufferSendDataToServer));
        memset(bufferReceivedDataFromServer, 0, sizeof(bufferReceivedDataFromServer));
    }
}
/*-------------------------------MENU---------------------------------------------------------------------------------------------------------------------------------*/
void menu()
{
    printf("\n");
    printf("=================================================\n");
    printf("|               TICKETING SYSTEM                |\n");
    printf("=================================================\n");
    printf("Please choose the operation you want to perform:\n\n");
    printf("  [1] Consult a ticket\n");
    printf("  [2] Create a new ticket\n");
    printf("  [3] Assign a ticket\n");
    printf("  [4] Modify a ticket\n");
    printf("  [5] Register a new user\n");
    printf("  [6] Exit\n");
    printf("-------------------------------------------------\n");
    printf("\033[1m> Please select an option:\033[0m ");
}
/*-------------------------------CONTROLLO INPUT UTENTE-----------------------------------------------------------------------------------------------------------------*/
int controlInputFromUser(char *inputBuffer) {
    if(fgets(inputBuffer, sizeof(inputBuffer), stdin) != NULL) {

        //pulizia del buffer stdin
        if (strchr(inputBuffer, '\n') == NULL) {
            int ch;
            while ((ch = getchar()) != '\n' && ch != EOF);
        }

        inputBuffer[strcspn(inputBuffer, "\n")] = '\0';

        if(isNumber(inputBuffer)) {
            int inputNumber =  atoi(inputBuffer);
            if(inputNumber >=1 && inputNumber <= 6) {
                return inputNumber;
            } else {
                printf("\033[1;31m[ERROR]: Invalid input. Please enter a number between 1 and 6.\033[0m\n");
                return -1;
            }
        } else {
            printf("\033[1;31m[ERROR]: Invalid input. Please enter a number.\033[0m\n");
            return -1;
        }
    }
    return 0;
}
/*-------------------------------[1] CERCA TICKET-------------------------------------------------------------------------------------------------------------------------*/
void findTicket(int clientSocketFd, int userChoice) {
    printf("\n");
    printf("=================================================\n");
    printf("|                   FIND TICKET                 |\n");
    printf("=================================================\n");
    printf("|      Press [0] to cancel the operation and    |\n");
    printf("|              return to main menu              |\n");
    printf("=================================================\n");

    do {
        printf("Ticket ID Format: <ID-[4 digit number]> (e.g., ID-0007, ID-0010, ...)\n");
        printf("\033[1m> Enter Ticket ID:\033[0m ");

        memset(ticket_ID, 0, sizeof(ticket_ID)); 
        fgets(ticket_ID, sizeof(ticket_ID), stdin);
        ticket_ID[strcspn(ticket_ID, "\n")] = 0;

        if (strcmp(ticket_ID, CANCEL_OPERATION_COMMAND) == 0) {
            memset(ticket_ID, 0, sizeof(ticket_ID));
            backToMainMenu();
            return;
        }
        
        if (strlen(ticket_ID) != 0) {
            if(ticket_ID[0] != 'I' || ticket_ID[1] != 'D' || ticket_ID[2] != '-') {
                printf("\033[1;31m[ERROR]: Ticket ID must start with 'ID-'.\033[0m\n");
                continue;
            }

            if(strlen(ticket_ID) != 7) {
                printf("\033[1;31m[ERROR]: Ticket ID must be exactly 7 characters long (example: ID-0001).\033[0m\n");
                continue;
            }

            char numberPart[5];
            strncpy(numberPart, ticket_ID + 3, 4);
            numberPart[4] = '\0';

            if(!isNumber(numberPart)) {
                printf("\033[1;31m[ERROR]: The last 4 characters must be digits.\033[0m\n");
                continue;
            }
            break;
        }

        printf("\033[1;31m[ERROR]: Ticket ID cannot be empty.\033[0m\n");
    } while (1);

    snprintf(bufferSendDataToServer, sizeof(bufferSendDataToServer), "%d|%s", userChoice, ticket_ID); 
    send(clientSocketFd, bufferSendDataToServer, strlen(bufferSendDataToServer), 0);
    recv(clientSocketFd, bufferReceivedDataFromServer, sizeof(bufferReceivedDataFromServer), 0);
    printf("\n%s", bufferReceivedDataFromServer);
}
/*-------------------------------[2] CREA NUOVO TICKET--------------------------------------------------------------------------------------------------------------------*/
/*
[Ticket ID]: -- questo deve essere assegnato automaticamente dal server, il client non lo vedrà
[Ticket Title]:
[Ticket Description]:
[Ticket Creation Date]: -- questo deve essere assegnato automaticamente alla data odierna, il client non lo vedrà
[Ticket Priority]:
[Ticket Status]: -- questo deve essere assegnato automaticamente a "Open", il client in realtà non lo vedrà
[Ticket Assigned Agent]: -- questo deve essere assegnato automaticamente al valore "Unassigned", il client non lo vedrà */

void createTicket(int clientSocketFd, int userChoice) {
    printf("\n");
    printf("=================================================\n");
    printf("|               CREATE NEW TICKET               |\n");
    printf("=================================================\n");
    printf("|      Press [0] to cancel the operation and    |\n");
    printf("|              return to main menu              |\n");
    printf("=================================================\n");

    // TITOLO TICKET
    do {
        printf("\033[1m> Enter Ticket Title:\033[0m ");
        fgets(ticket_title, sizeof(ticket_title), stdin);
        ticket_title[strcspn(ticket_title, "\n")] = 0;

        if (strcmp(ticket_title, CANCEL_OPERATION_COMMAND) == 0) {
            memset(ticket_title, 0, sizeof(ticket_title));
            backToMainMenu();
            return;
        }

        //utente inserisce dato, esce dal ciclo per richiedere il seguente campo
        if (strlen(ticket_title) != 0) {
            break;
        }

        printf("\033[1;31m[ERROR]: Ticket title cannot be empty.\033[0m\n");
    } while (1);

    // DESCRIZIONE TICKET
    do {
        printf("\033[1m> Enter Ticket Description:\033[0m ");
        fgets(ticket_description, sizeof(ticket_description), stdin);
        ticket_description[strcspn(ticket_description, "\n")] = 0; 

        if (strcmp(ticket_description, CANCEL_OPERATION_COMMAND) == 0) {
            memset(ticket_description, 0, sizeof(ticket_description)); 
            backToMainMenu();
            return;
        }

        if (strlen(ticket_description) != 0){
            break;
        }

        printf("\033[1;31m[ERROR]: Ticket description cannot be empty.\033[0m\n");
    } while (1);

    // PRIORITÀ TICKET
    int priorityChosen;
    do {
        printf("Choose a Ticket Priority:\n");
        printf("[1] Critical / [2] High / [3] Medium / [4] Low\n");
        printf("\033[1m> Enter Ticket Priority:\033[0m ");

        memset(ticket_priority, 0, sizeof(ticket_priority));
        fgets(ticket_priority, sizeof(ticket_priority), stdin);
        ticket_priority[strcspn(ticket_priority, "\n")] = 0;

        if (strcmp(ticket_priority, CANCEL_OPERATION_COMMAND) == 0) {
            memset(ticket_priority, 0, sizeof(ticket_priority)); 
            backToMainMenu();
            return;
        }

        if (strlen(ticket_priority) == 0) {
            printf("\033[1;31m[ERROR]: Ticket priority cannot be empty.\033[0m\n");
            continue;
        }

        if (!isNumber(ticket_priority)) {
            printf("\033[1;31m[ERROR]: Please enter a valid number (1-4).\033[0m\n");
            continue;
        }

        priorityChosen = atoi(ticket_priority);

        if (priorityChosen < 1 || priorityChosen > 4) {
            printf("\033[1;31m[ERROR]: Invalid choice. Please select 1, 2, 3, or 4.\033[0m\n");
        } else {
            break;
        }
    } while (1);

    snprintf(bufferSendDataToServer, sizeof(bufferSendDataToServer), "%d|%s|%s|%d", userChoice, ticket_title, ticket_description, priorityChosen);
    send(clientSocketFd, bufferSendDataToServer, strlen(bufferSendDataToServer), 0);
    recv(clientSocketFd, bufferReceivedDataFromServer, sizeof(bufferReceivedDataFromServer), 0);
    printf("\n%s\n", bufferReceivedDataFromServer);
}
/*-------------------------------[3] ASSEGNA UN TICKET AD UN AGENTE/DIPENDENTE-----------------------------------------------------------------------------------------*/
void assignTicket(int clientSocketFd, int userChoice) {

    if(authenticateUser(clientSocketFd, userChoice, bufferReceivedDataFromServer, sizeof(bufferReceivedDataFromServer)) == 0) {
        printf("\n");
        printf("=================================================\n");
        printf("|                 ASSIGN A TICKET               |\n");
        printf("=================================================\n");
        printf("|      Press [0] to cancel the operation and    |\n");
        printf("|              return to main menu              |\n");
        printf("=================================================\n");

        // TICKET ID
        do {
            printf("Ticket ID Format: <ID-[4 digit number]> (e.g., ID-0007, ID-0010, ...)\n");
            printf("\033[1m> To Assign an Agent, First Enter Ticket ID:\033[0m ");

            memset(ticket_ID, 0, sizeof(ticket_ID));
            fgets(ticket_ID, sizeof(ticket_ID), stdin);
            ticket_ID[strcspn(ticket_ID, "\n")] = 0; 

            if (strcmp(ticket_ID, CANCEL_OPERATION_COMMAND) == 0) {
                memset(ticket_ID, 0, sizeof(ticket_ID));
                backToMainMenu();
                return;
            }
        
            if (strlen(ticket_ID) != 0) {
                if(ticket_ID[0] != 'I' || ticket_ID[1] != 'D' || ticket_ID[2] != '-') {
                    printf("\033[1;31m[ERROR]: Ticket ID must start with 'ID-'.\033[0m\n");
                    continue;
                }

                if(strlen(ticket_ID) != 7) {
                    printf("\033[1;31m[ERROR]: Ticket ID must be exactly 7 characters long (example: ID-0001).\033[0m\n");
                    continue;
                }

                char numberPart[5]; 
                strncpy(numberPart, ticket_ID + 3, 4);
                numberPart[4] = '\0'; 

                if(!isNumber(numberPart)) {
                    printf("\033[1;31m[ERROR]: The last 4 characters must be digits.\033[0m\n");
                    continue;
                }
                break;
            }

            printf("\033[1;31m[ERROR]: Ticket ID cannot be empty.\033[0m\n");
        } while (1);

        userChoice = 1;
        snprintf(bufferSendDataToServer, sizeof(bufferSendDataToServer), "%d|%s", userChoice, ticket_ID);
        send(clientSocketFd, bufferSendDataToServer, strlen(bufferSendDataToServer), 0);
        recv(clientSocketFd, bufferReceivedDataFromServer, sizeof(bufferReceivedDataFromServer), 0);
        printf("\n%s\n", bufferReceivedDataFromServer); //server restituisce informazioni ticket se trovato, altrimenti messaggio di errore
        
        //SE TROVATO TICKET ID, ASSEGNA IL TICKET, ALTRIMENTI TORNA AL MENU PRINCIPALE
        if(strstr(bufferReceivedDataFromServer, "[Ticket Title]") != NULL) {
            userChoice = 7;
            memset(bufferSendDataToServer, 0, sizeof(bufferSendDataToServer));
            memset(bufferReceivedDataFromServer, 0, sizeof(bufferReceivedDataFromServer));
            snprintf(bufferSendDataToServer, sizeof(bufferSendDataToServer), "%d", userChoice);
            send(clientSocketFd, bufferSendDataToServer, strlen(bufferSendDataToServer), 0);
            recv(clientSocketFd, bufferReceivedDataFromServer, sizeof(bufferReceivedDataFromServer), 0);
            printf("%s\n", bufferReceivedDataFromServer); //server restituisce lista agenti, altrimenti messaggio di errore

            if(strstr(bufferReceivedDataFromServer, "[ERROR]") != NULL ) {
                return;
            }

            // SCELTA AGENTE
            int agentChosen;
            do {
                printf("\033[1m> Choose an Agent:\033[0m ");

                memset(ticket_assignedAgent, 0, sizeof(ticket_assignedAgent));
                fgets(ticket_assignedAgent, sizeof(ticket_assignedAgent), stdin);
                ticket_assignedAgent[strcspn(ticket_assignedAgent, "\n")] = 0;

                if (strcmp(ticket_assignedAgent, CANCEL_OPERATION_COMMAND) == 0) {
                    memset(ticket_assignedAgent, 0, sizeof(ticket_assignedAgent)); 
                    backToMainMenu(); 
                    return;
                }

                if (strlen(ticket_assignedAgent) == 0) {
                    printf("\033[1;31m[ERROR]: Ticket agent cannot be empty.\033[0m\n");
                    continue;
                }

                if (!isNumber(ticket_assignedAgent)) {
                    printf("\033[1;31m[ERROR]: Please enter a valid number.\033[0m\n");
                    continue;
                }

                agentChosen = atoi(ticket_assignedAgent);
                break;

            } while (1);

            userChoice = 3;
            memset(bufferSendDataToServer, 0, sizeof(bufferSendDataToServer));
            memset(bufferReceivedDataFromServer, 0, sizeof(bufferReceivedDataFromServer));
            snprintf(bufferSendDataToServer, sizeof(bufferSendDataToServer), "%d|%s|%d", userChoice, ticket_ID, agentChosen);
            send(clientSocketFd, bufferSendDataToServer, strlen(bufferSendDataToServer), 0);
            recv(clientSocketFd, bufferReceivedDataFromServer, sizeof(bufferReceivedDataFromServer), 0);
            printf("\n%s\n", bufferReceivedDataFromServer);
        } else {
            return;
        }
    } else {
    printf("\033[1;31m[ERROR]: Permission denied. Ticket assignation is restricted to authenticated accounts only.\033[0m\n");
    return;      
    }
}
/*-------------------------------[4] MODIFICA UN TICKET-----------------------------------------------------------------------------------------------------------------*/
void modifyTicket(int clientSocketFd, int userChoice) {

    if(authenticateUser(clientSocketFd, userChoice, bufferReceivedDataFromServer, sizeof(bufferReceivedDataFromServer)) == 0) {
        printf("\n");
        printf("=================================================\n");
        printf("|                 MODIFY A TICKET               |\n");
        printf("=================================================\n");
        printf("|      Press [0] to cancel the operation and    |\n");
        printf("|              return to main menu              |\n");
        printf("=================================================\n");

        // TICKET ID
        do {
            printf("Ticket ID Format: <ID-[4 digit number]> (e.g., ID-0007, ID-0010, ...)\n");
            printf("\033[1m> To Modify a Ticket, First Enter Ticket ID:\033[0m ");

            memset(ticket_ID, 0, sizeof(ticket_ID));
            fgets(ticket_ID, sizeof(ticket_ID), stdin);
            ticket_ID[strcspn(ticket_ID, "\n")] = 0; 

            if (strcmp(ticket_ID, CANCEL_OPERATION_COMMAND) == 0) {
                memset(ticket_ID, 0, sizeof(ticket_ID));
                backToMainMenu();
                return;
            }
        
            if (strlen(ticket_ID) != 0) {
                if(ticket_ID[0] != 'I' || ticket_ID[1] != 'D' || ticket_ID[2] != '-') {
                    printf("\033[1;31m[ERROR]: Ticket ID must start with 'ID-'.\033[0m\n");
                    continue;
                }

                if(strlen(ticket_ID) != 7) {
                    printf("\033[1;31m[ERROR]: Ticket ID must be exactly 7 characters long (example: ID-0001).\033[0m\n");
                    continue;
                }

                char numberPart[5]; 
                strncpy(numberPart, ticket_ID + 3, 4);
                numberPart[4] = '\0'; 

                if(!isNumber(numberPart)) {
                    printf("\033[1;31m[ERROR]: The last 4 characters must be digits.\033[0m\n");
                    continue;
                }
                break;
            }

            printf("\033[1;31m[ERROR]: Ticket ID cannot be empty.\033[0m\n");
        } while (1);

        userChoice = 1;
        snprintf(bufferSendDataToServer, sizeof(bufferSendDataToServer), "%d|%s", userChoice, ticket_ID);
        send(clientSocketFd, bufferSendDataToServer, strlen(bufferSendDataToServer), 0);
        recv(clientSocketFd, bufferReceivedDataFromServer, sizeof(bufferReceivedDataFromServer), 0);
        printf("\n%s\n", bufferReceivedDataFromServer); //server restituisce informazioni ticket se trovato, altrimenti messaggio di errore

        //SE TROVATO TICKET ID, MODIFICA IL TICKET, ALTRIMENTI TORNA AL MENU PRINCIPALE
        if(strstr(bufferReceivedDataFromServer, "[Ticket Title]") != NULL) {
            char modifyOption[3];
            int modifyChosen;

            do {
                printf("Select the field to modify:\n");
                printf("[1] Priority\n");
                printf("[2] Status\n");
                printf("\033[1m> Enter your choice:\033[0m ");

                memset(modifyOption, 0, sizeof(modifyOption));
                fgets(modifyOption, sizeof(modifyOption), stdin);
                modifyOption[strcspn(modifyOption, "\n")] = 0;

                if (strcmp(modifyOption, CANCEL_OPERATION_COMMAND) == 0) {
                    memset(modifyOption, 0, sizeof(modifyOption)); 
                    backToMainMenu();
                    return;
                }

                if (strlen(modifyOption) == 0) {
                    printf("\033[1;31m[ERROR]: Field selection cannot be empty.\033[0m\n");
                    continue;
                }

                if (!isNumber(modifyOption)) {
                    printf("\033[1;31m[ERROR]: Please enter a valid number (1-2).\033[0m\n");
                    continue;
                }
                modifyChosen = atoi(modifyOption);

                if(modifyChosen == 1) {
                    modifyPriority(clientSocketFd, userChoice, modifyChosen, bufferSendDataToServer, sizeof(bufferSendDataToServer));
                    return;

                } else if (modifyChosen == 2) {
                    modifyStatus(clientSocketFd, userChoice, modifyChosen, bufferSendDataToServer, sizeof(bufferSendDataToServer));
                    return; 
                }
                printf("\033[1;31m[ERROR]: Invalid option selected.\033[0m\n");
                continue;
            } while(1);
        } else {
            return;
        }
    } else {
    printf("\033[1;31m[ERROR]: Permission denied. Ticket modification is restricted to authenticated accounts only.\033[0m\n");
    return;      
    }
}
/*-------------------------------TORNA AL MENU PRINCIPALE-----------------------------------------------------------------------------------------------------------------*/
void backToMainMenu() {
    printf("\033[1;32m[INFO]: Operation canceled. Returning to main menu...\033[0m\n");
    sleep(1);
}
/*-------------------------------CONTROLLA SE È UN NUMERO-----------------------------------------------------------------------------------------------------------------*/
int isNumber(const char *str) {
    for (int i = 0; str[i] != '\0'; i++) {
        if (!isdigit((unsigned char)str[i])) {
            return 0;  //trova carattere non numerico, allora non è un numero [0 = false in questo caso]
        }
    }
    return 1; //tutti i caratteri sono numeri [1 = true, in questo caso]
}
/*-------------------------------[5] REGISTRAZIONE UTENTE------------------------------------------------------------------------------------------------------------------*/
void registerUser(int clientSocketFd, int userChoice) {
    char username[50], password[100];

    //per poter registrare un nuovo utente, colui che inserisce le credenziali deve essere un amministratore (admin)
    if((authenticateUser(clientSocketFd, userChoice, bufferReceivedDataFromServer, sizeof(bufferReceivedDataFromServer)) == 0) && isAdmin == 1) {
    printf("\n");
    printf("=================================================\n");
    printf("|             NEW USER REGISTRATION             |\n");
    printf("=================================================\n");
    printf("|      Press [0] to cancel the operation and    |\n");
    printf("|              return to main menu              |\n");
    printf("=================================================\n");

    do {
        printf("\033[1m> Enter New Username:\033[0m ");
        fgets(username, sizeof(username), stdin);
        username[strcspn(username, "\n")] = 0;

        if (strcmp(username, CANCEL_OPERATION_COMMAND) == 0) {
            memset(username, 0, sizeof(username));
            backToMainMenu();
            return;
        }

        if (strlen(username) != 0) {
            break;
        }

        printf("\033[1;31m[ERROR]: Username field cannot be empty.\033[0m\n");
    } while (1);

    do {
        printf("\033[1m> Enter New Password:\033[0m ");
        fgets(password, sizeof(password), stdin);
        password[strcspn(password, "\n")] = 0;

        if (strcmp(password, CANCEL_OPERATION_COMMAND) == 0) {
            memset(password, 0, sizeof(password));
            backToMainMenu();
            return;
        }

        if (strlen(password) != 0) {
            break;
        }

        printf("\033[1;31m[ERROR]: Password field cannot be empty.\033[0m\n");
    } while (1);

        snprintf(bufferSendDataToServer, sizeof(bufferSendDataToServer), "%d|%s|%s", userChoice, username, password);
        send(clientSocketFd, bufferSendDataToServer, strlen(bufferSendDataToServer), 0);
        recv(clientSocketFd, bufferReceivedDataFromServer, sizeof(bufferReceivedDataFromServer), 0);
        isAdmin = 0;
        printf("\n%s\n", bufferReceivedDataFromServer);
    } else {
    printf("\033[1;31m[ERROR]: Permission denied. User registration is restricted to Administrator account only.\033[0m\n");
    return;       
    }
}
/*-------------------------------AUTENTICAZIONE UTENTE------------------------------------------------------------------------------------------------------------------*/
int authenticateUser(int clientSocketFd, int userChoice, char *buffer, size_t bufferSize) {
    char username[50], password[100];
    char bufferAuthentication[256];

    printf("\n");
    printf("=================================================\n");
    printf("|              USER AUTHENTICATION              |\n");
    printf("=================================================\n");
    printf("|      Press [0] to cancel the operation and    |\n");
    printf("|              return to main menu              |\n");
    printf("=================================================\n");

    do {
        printf("\033[1m> Enter Username:\033[0m ");
        fgets(username, sizeof(username), stdin);
        username[strcspn(username, "\n")] = 0;

        if (strcmp(username, CANCEL_OPERATION_COMMAND) == 0) {
            memset(username, 0, sizeof(username));
            return 1;
        }

        if (strlen(username) != 0) {
            break;
        }

        printf("\033[1;31m[ERROR]: Username field cannot be empty.\033[0m\n");
    } while (1);

    do {
        printf("\033[1m> Enter Password:\033[0m ");
        fgets(password, sizeof(password), stdin);
        password[strcspn(password, "\n")] = 0;

        if (strcmp(password, CANCEL_OPERATION_COMMAND) == 0) {
            memset(password, 0, sizeof(password));
            return 1;
        }

        if (strlen(password) != 0) {
            break;
        }

        printf("\033[1;31m[ERROR]: Password field cannot be empty.\033[0m\n");
    } while (1);

    userChoice = 6;
    snprintf(bufferAuthentication, sizeof(bufferAuthentication), "%d|%s|%s", userChoice, username, password);
    send(clientSocketFd, bufferAuthentication, strlen(bufferAuthentication), 0);
    recv(clientSocketFd, buffer, bufferSize, 0);
    printf("\n%s\n", buffer);

    if(strstr(buffer, "[SUCCESS]: User authenticated successfully.") == NULL) {
        memset(buffer, 0, bufferSize);
        memset(bufferAuthentication, 0, sizeof(bufferAuthentication));
        return 1;
    }

    if(strcmp(username, "admin") == 0) {
        isAdmin = 1;
    }

    memset(buffer, 0, bufferSize);
    memset(bufferAuthentication, 0, sizeof(bufferAuthentication));
    return 0;
}
/*-------------------------------MODIFICA PRIORITÀ TICKET---------------------------------------------------------------------------------------------------------------*/
void modifyPriority(int clientSocketFd, int userChoice, int modifyChosen, char *buffer, size_t bufferSize) {
    int priorityChosen;

    do {
        printf("\033[1;34mAvailable Priorities:\033[0m\n");
        printf("[1] Critical\n");
        printf("[2] High\n");
        printf("[3] Medium\n");
        printf("[4] Low\n");
        printf("\033[1m> Enter priority:\033[0m ");

        memset(ticket_priority, 0, sizeof(ticket_priority));
        fgets(ticket_priority, sizeof(ticket_priority), stdin);
        ticket_priority[strcspn(ticket_priority, "\n")] = 0;

        if (strcmp(ticket_priority, CANCEL_OPERATION_COMMAND) == 0) {
            memset(ticket_priority, 0, sizeof(ticket_priority)); 
            backToMainMenu();
            return;
        }

        if (strlen(ticket_priority) == 0) {
            printf("\033[1;31m[ERROR]: Ticket priority cannot be empty.\033[0m\n");
            continue;
        }

        if (!isNumber(ticket_priority)) {
            printf("\033[1;31m[ERROR]: Please enter a valid number (1-4).\033[0m\n");
            continue;
        }
        priorityChosen = atoi(ticket_priority);

        if (priorityChosen < 1 || priorityChosen > 4) {
            printf("\033[1;31m[ERROR]: Invalid choice. Please select 1, 2, 3, or 4.\033[0m\n");
        } else {
            break;
        }
    } while(1);

    userChoice = 4;
    snprintf(buffer, bufferSize, "%d|%d|%s|%d", userChoice, modifyChosen, ticket_ID, priorityChosen);
    send(clientSocketFd, buffer, strlen(buffer), 0);
    recv(clientSocketFd, buffer, bufferSize, 0);

    if(strstr(buffer, "[SUCCESS]: Ticket file updated successfully:") == NULL) {
        memset(buffer, 0, bufferSize);
        return;
    } 
    printf("[SERVER RESPONSE]: \n%s\033[1;32mPriority modified.\033[0m\n", buffer);
    return;
}
/*-------------------------------MODIFICA STATO TICKET---------------------------------------------------------------------------------------------------------------------------------*/
void modifyStatus(int clientSocketFd, int userChoice, int modifyChosen, char *buffer, size_t bufferSize) {
    int statusChosen;

    do {
        printf("\033[1;34mAvailable Status:\033[0m\n");
        printf("[1] In Progress\n");
        printf("[2] Resolved\n");
        printf("[3] Closed\n");
        printf("\033[1m> Enter status:\033[0m ");

        memset(ticket_status, 0, sizeof(ticket_status));
        fgets(ticket_status, sizeof(ticket_status), stdin);
        ticket_status[strcspn(ticket_status, "\n")] = 0;

        if (strcmp(ticket_status, CANCEL_OPERATION_COMMAND) == 0) {
            memset(ticket_status, 0, sizeof(ticket_status)); 
            backToMainMenu();
            return;
        }

        if (strlen(ticket_status) == 0) {
            printf("\033[1;31m[ERROR]: Ticket status cannot be empty.\033[0m\n");
            continue;
        }

        if (!isNumber(ticket_status)) {
            printf("\033[1;31m[ERROR]: Please enter a valid number (1-3).\033[0m\n");
            continue;
        }
        statusChosen = atoi(ticket_status);

        if (statusChosen < 1 || statusChosen > 3) {
            printf("\033[1;31m[ERROR]: Invalid choice. Please select 1, 2 or 3.\033[0m\n");
        } else {
            break;
        }
    } while(1);

    userChoice = 4;
    snprintf(buffer, bufferSize, "%d|%d|%s|%d", userChoice, modifyChosen, ticket_ID, statusChosen);
    send(clientSocketFd, buffer, strlen(buffer), 0);
    recv(clientSocketFd, buffer, bufferSize, 0);
    
    if(strstr(buffer, "[SUCCESS]: Ticket file updated successfully:") == NULL) {
        memset(buffer, 0, bufferSize);
        return;
    } 
    printf("[SERVER RESPONSE]: \n%s\033[1;32mStatus modified.\033[0m\n", buffer);
    return;
}