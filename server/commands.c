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
        //Pulisco il buffer di ricezione prima di ricevere nuovi dati
        memset(bufferReceivedDataFromClient, 0, sizeof(bufferReceivedDataFromClient));
        // Legge dati dal client, Ricevo dati dal client (lascio spazio per il '\0' ecco perchè il -1)
        int byteReceivedFromClient = recv(clientSocketFd, bufferReceivedDataFromClient, sizeof(bufferReceivedDataFromClient) - 1, 0);
        char ticket_title[50],ticket_ID[10], ticket_description[200], ticket_status[10], ticket_assignedAgent[20];
        char username[50], password[100];
        int ticket_priority;
        int agentNumberChosen;
        int modifyFieldChosen;
        int valueChosen;

        if (byteReceivedFromClient <= 0) {
            printf("[INFO]: One client has been disconnected.\n"); 
            break;
        }

        bufferReceivedDataFromClient[byteReceivedFromClient] = '\0'; // questo perché recv non aggiunge il terminatore di stringa e serve per funzione come: strlen, strcmp, etc.
        printf("\033[1;32m[INFO]: Received command from client: %s\033[0m\n", bufferReceivedDataFromClient); // Debug

        int clientOption = bufferReceivedDataFromClient[0] - '0'; // Convert char to int 

        switch (clientOption) {
        case 1: {
            //FIND TICKET
            // il server in questo caso riceverà i dati cosi: sceltanumero|idticketdacercare
            //divido dati usando strtok()
            char *extractData = strtok(bufferReceivedDataFromClient, "|"); //extractData = sceltanumero
            extractData = strtok(NULL, "|"); //extractData = dato1 che sarebbe l'id
            snprintf(ticket_ID, sizeof(ticket_ID), "%s", extractData); //copio il valore di extractData=dato1 in ticket_ID

            printf("[DEBUG]: ticket_ID='%s'\n", ticket_ID); //debug
            
            findTicket(ticket_ID, bufferSendDataToClient, sizeof(bufferSendDataToClient));
            send(clientSocketFd, bufferSendDataToClient, strlen(bufferSendDataToClient), 0);
            
            memset(bufferReceivedDataFromClient, 0, sizeof(bufferReceivedDataFromClient));
            memset(bufferSendDataToClient, 0, sizeof(bufferSendDataToClient));
            memset(ticket_ID, 0, sizeof(ticket_ID));
            break;
        }
        case 2: {
            //CREATE TICKET
            //il server in questo caso riceverà i dati cosi: sceltanumero|titoloticket|descrizioneticket|numeropriorità
            //divido dati usando strtok()
            char *extractData = strtok(bufferReceivedDataFromClient, "|"); //extractData = sceltanumero
            extractData = strtok(NULL, "|"); //extractData = dato1
            snprintf(ticket_title, sizeof(ticket_title), "%s", extractData); //copio il valore di extractData=dato1 in ticket_title
            extractData = strtok(NULL, "|"); //extractData = dato2
            snprintf(ticket_description, sizeof(ticket_description), "%s", extractData);
            extractData = strtok(NULL, "|"); //extractData = numeropriorità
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
            //ASSIGN TICKET
            // lo riceve cosi il server: 3|ID-NNNN|agent_chosen_number
            char *extractData = strtok(bufferReceivedDataFromClient, "|"); //extractData = sceltanumero
            extractData = strtok(NULL, "|"); //extractData = ID-NNNN
            snprintf(ticket_ID, sizeof(ticket_ID), "%s", extractData); //copio il valore di extractData=ID-NNNN in ticket_ID
            extractData = strtok(NULL, "|"); //extractData = agent_chosen_number
            agentNumberChosen = atoi(extractData);

            assignTicket(ticket_ID, agentNumberChosen, bufferSendDataToClient, sizeof(bufferSendDataToClient));
            send(clientSocketFd, bufferSendDataToClient, strlen(bufferSendDataToClient), 0);
            
            memset(bufferReceivedDataFromClient, 0, sizeof(bufferReceivedDataFromClient));
            memset(bufferSendDataToClient, 0, sizeof(bufferSendDataToClient));
            memset(ticket_ID, 0, sizeof(ticket_ID));
            break;
        }
        case 4: { //TODO:
            //MODIFY PRIORITY TICKET
            // lo riceve cosi il server: 4|1|ID-NNNN|priority_chosen_number   oppure
            // lo riceve cosi il server: 4|2|ID-NNNN|status_chosen_number
            char *extractData = strtok(bufferReceivedDataFromClient, "|"); //extractData = sceltanumero
            extractData = strtok(NULL, "|"); //extractData = 1 / 2
            modifyFieldChosen = atoi(extractData);
            extractData = strtok(NULL, "|"); //extractData = ID-NNNN
            snprintf(ticket_ID, sizeof(ticket_ID), "%s", extractData); //copio il valore di extractData=ID-NNNN in ticket_ID
            extractData = strtok(NULL, "|"); //extractData = priority_chosen_number / status_chosen_number
            valueChosen = atoi(extractData);

            modifyData(ticket_ID, modifyFieldChosen, valueChosen, bufferSendDataToClient, sizeof(bufferSendDataToClient));
            send(clientSocketFd, bufferSendDataToClient, strlen(bufferSendDataToClient), 0);
            
            memset(bufferReceivedDataFromClient, 0, sizeof(bufferReceivedDataFromClient));
            memset(bufferSendDataToClient, 0, sizeof(bufferSendDataToClient));
            memset(ticket_ID, 0, sizeof(ticket_ID));
            break;
        }
        case 5: {
            //CREATE NEW USER 
            // lo riceve cosi il server: 5|username_value|passw_value
            char *extractData = strtok(bufferReceivedDataFromClient, "|"); //extractData = sceltanumero
            extractData = strtok(NULL, "|"); //extractData = username
            snprintf(username, sizeof(username), "%s", extractData); //copio il valore di extractData=username in username
            extractData = strtok(NULL, "|"); //extractData = password
            snprintf(password, sizeof(password), "%s", extractData); //copio il valore di extractData=password in password

            addUser(username, password, bufferSendDataToClient, sizeof(bufferSendDataToClient));
            send(clientSocketFd, bufferSendDataToClient, strlen(bufferSendDataToClient), 0);
            
            memset(bufferReceivedDataFromClient, 0, sizeof(bufferReceivedDataFromClient));
            memset(bufferSendDataToClient, 0, sizeof(bufferSendDataToClient));
            memset(username, 0, sizeof(username));
            memset(password, 0, sizeof(password));
            break;
        }
        case 6: {
            //AUTHENTICATION USER 
            // lo riceve cosi il server: 6|username_value_auth|passw_value_auth
            char *extractData = strtok(bufferReceivedDataFromClient, "|"); //extractData = sceltanumero
            extractData = strtok(NULL, "|"); //extractData = username
            snprintf(username, sizeof(username), "%s", extractData); //copio il valore di extractData=username in username
            extractData = strtok(NULL, "|"); //extractData = password
            snprintf(password, sizeof(password), "%s", extractData); //copio il valore di extractData=password in password

            logIn(username, password, bufferSendDataToClient, sizeof(bufferSendDataToClient));
            send(clientSocketFd, bufferSendDataToClient, strlen(bufferSendDataToClient), 0);
            
            memset(bufferReceivedDataFromClient, 0, sizeof(bufferReceivedDataFromClient));
            memset(bufferSendDataToClient, 0, sizeof(bufferSendDataToClient));
            memset(username, 0, sizeof(username));
            memset(password, 0, sizeof(password));
            break;
        }
        case 7: {
            //PRINT AGENTS/EMPLOYEE
            // lo riceve cosi il server: 7
            printAgents(bufferSendDataToClient, sizeof(bufferSendDataToClient));
            send(clientSocketFd, bufferSendDataToClient, strlen(bufferSendDataToClient), 0);
            memset(bufferReceivedDataFromClient, 0, sizeof(bufferReceivedDataFromClient));
            memset(bufferSendDataToClient, 0, sizeof(bufferSendDataToClient));
        }
        }
    }
}