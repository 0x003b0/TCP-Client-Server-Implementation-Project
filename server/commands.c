#include "commands.h"
#include "ticket-management/ticket.h"
#include "users-management/user-registration/registration.h"
#include "users-management/user-authentication/authentication.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>

void handleClientCommunications(int clientSocketFd) {
    char bufferReceivedDataFromClient[2024];
    char bufferSendDataToClient[5000];

    while (1) {
        memset(bufferReceivedDataFromClient, 0, sizeof(bufferReceivedDataFromClient));
        int byteReceivedFromClient = recv(clientSocketFd, bufferReceivedDataFromClient, sizeof(bufferReceivedDataFromClient) - 1, 0);
        char ticket_title[50],ticket_ID[10], ticket_description[200];
        char username[50], password[100];
        int ticket_priority;
        int agentNumberChosen;
        int modifyFieldChosen;
        int valueChosen;

        if (byteReceivedFromClient <= 0) {
            printf("[INFO]: One client has been disconnected.\n"); 
            break;
        }

        bufferReceivedDataFromClient[byteReceivedFromClient] = '\0';
        int clientOption = bufferReceivedDataFromClient[0] - '0';

        switch (clientOption) {
        case 1: {
            // CERCA TICKET
            // Server riceverà i dati come segue: sceltanumero|ticketIDdacercare
            char *extractData = strtok(bufferReceivedDataFromClient, "|");
            extractData = strtok(NULL, "|");
            snprintf(ticket_ID, sizeof(ticket_ID), "%s", extractData);
            
            findTicket(ticket_ID, bufferSendDataToClient, sizeof(bufferSendDataToClient));
            send(clientSocketFd, bufferSendDataToClient, strlen(bufferSendDataToClient), 0);
            
            memset(bufferReceivedDataFromClient, 0, sizeof(bufferReceivedDataFromClient));
            memset(bufferSendDataToClient, 0, sizeof(bufferSendDataToClient));
            memset(ticket_ID, 0, sizeof(ticket_ID));
            break;
        }
        case 2: {
            // CREAZIONE TICKET
            // Server riceverà i dati come segue: sceltanumero|titoloticket|descrizioneticket|numeropriorità
            char *extractData = strtok(bufferReceivedDataFromClient, "|");
            extractData = strtok(NULL, "|");
            snprintf(ticket_title, sizeof(ticket_title), "%s", extractData);
            extractData = strtok(NULL, "|");
            snprintf(ticket_description, sizeof(ticket_description), "%s", extractData);
            extractData = strtok(NULL, "|");
            ticket_priority = atoi(extractData);

            createTicket(ticket_title, ticket_description, ticket_priority, bufferSendDataToClient, sizeof(bufferSendDataToClient));
            send(clientSocketFd, bufferSendDataToClient, strlen(bufferSendDataToClient), 0);
            
            memset(bufferReceivedDataFromClient, 0, sizeof(bufferReceivedDataFromClient));
            memset(bufferSendDataToClient, 0, sizeof(bufferSendDataToClient));
            memset(ticket_title, 0, sizeof(ticket_title));
            memset(ticket_description, 0, sizeof(ticket_description));
            ticket_priority = 0;
            break;
        }
        case 3: {
            // ASSEGNAZIONE TICKET
            // Server riceverà i dati come segue: sceltanumero|ticketID|numeroagente
            char *extractData = strtok(bufferReceivedDataFromClient, "|");
            extractData = strtok(NULL, "|");
            snprintf(ticket_ID, sizeof(ticket_ID), "%s", extractData);
            extractData = strtok(NULL, "|");
            agentNumberChosen = atoi(extractData);

            assignTicket(ticket_ID, agentNumberChosen, bufferSendDataToClient, sizeof(bufferSendDataToClient));
            send(clientSocketFd, bufferSendDataToClient, strlen(bufferSendDataToClient), 0);
            
            memset(bufferReceivedDataFromClient, 0, sizeof(bufferReceivedDataFromClient));
            memset(bufferSendDataToClient, 0, sizeof(bufferSendDataToClient));
            memset(ticket_ID, 0, sizeof(ticket_ID));
            break;
        }
        case 4: {
            // MODIFICA PRIORITÀ/STATO TICKET
            // Server riceverà i dati come segue (Priorità): sceltanumero|1|ticketID|numeropriorità   
            // Server riceverà i dati come segue (Stato): sceltanumero|2|ticketID|numerostato
            char *extractData = strtok(bufferReceivedDataFromClient, "|");
            extractData = strtok(NULL, "|");
            modifyFieldChosen = atoi(extractData);
            extractData = strtok(NULL, "|");
            snprintf(ticket_ID, sizeof(ticket_ID), "%s", extractData);
            extractData = strtok(NULL, "|");
            valueChosen = atoi(extractData);

            modifyData(ticket_ID, modifyFieldChosen, valueChosen, bufferSendDataToClient, sizeof(bufferSendDataToClient));
            send(clientSocketFd, bufferSendDataToClient, strlen(bufferSendDataToClient), 0);
            
            memset(bufferReceivedDataFromClient, 0, sizeof(bufferReceivedDataFromClient));
            memset(bufferSendDataToClient, 0, sizeof(bufferSendDataToClient));
            memset(ticket_ID, 0, sizeof(ticket_ID));
            break;
        }
        case 5: {
            // REGISTRAZIONE NUOVO UTENTE 
            // Server riceverà i dati come segue: sceltanumero|username|password
            char *extractData = strtok(bufferReceivedDataFromClient, "|");
            extractData = strtok(NULL, "|");
            snprintf(username, sizeof(username), "%s", extractData);
            extractData = strtok(NULL, "|");
            snprintf(password, sizeof(password), "%s", extractData);

            addUser(username, password, bufferSendDataToClient, sizeof(bufferSendDataToClient));
            send(clientSocketFd, bufferSendDataToClient, strlen(bufferSendDataToClient), 0);
            
            memset(bufferReceivedDataFromClient, 0, sizeof(bufferReceivedDataFromClient));
            memset(bufferSendDataToClient, 0, sizeof(bufferSendDataToClient));
            memset(username, 0, sizeof(username));
            memset(password, 0, sizeof(password));
            break;
        }
        case 6: {
            // AUTENTICAZIONE UTENTE 
            // Server riceverà i dati come segue: sceltanumero|username|password
            char *extractData = strtok(bufferReceivedDataFromClient, "|");
            extractData = strtok(NULL, "|");
            snprintf(username, sizeof(username), "%s", extractData);
            extractData = strtok(NULL, "|");
            snprintf(password, sizeof(password), "%s", extractData);

            logIn(username, password, bufferSendDataToClient, sizeof(bufferSendDataToClient));
            send(clientSocketFd, bufferSendDataToClient, strlen(bufferSendDataToClient), 0);
            
            memset(bufferReceivedDataFromClient, 0, sizeof(bufferReceivedDataFromClient));
            memset(bufferSendDataToClient, 0, sizeof(bufferSendDataToClient));
            memset(username, 0, sizeof(username));
            memset(password, 0, sizeof(password));
            break;
        }
        case 7: {
            // STAMPA AGENTI
            // Server riceverà i dati come segue: sceltanumero
            printAgents(bufferSendDataToClient, sizeof(bufferSendDataToClient));
            send(clientSocketFd, bufferSendDataToClient, strlen(bufferSendDataToClient), 0);
            memset(bufferReceivedDataFromClient, 0, sizeof(bufferReceivedDataFromClient));
            memset(bufferSendDataToClient, 0, sizeof(bufferSendDataToClient));
        }
        }
    }
}