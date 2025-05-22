#include <stddef.h>
#ifndef TICKET_H
#define TICKET_H

/*
ticketRecord:
[Ticket ID]: ID-NNNN
[Ticket Title]: "Malware Detection"
[Ticket Description]: "Has been detected a malware on the client system"
[Ticket Creation Date]: DD-MM-YYYY
[Ticket Priority]: "Critical/High/Medium/Low"
[Ticket Status]: "Open/In Progress/Closed"
[Ticket Assigned Agent]: "Agent Name"
*/

struct ticketRecord {
    int ticket_id; //ID-NNNN e poi in una funzione metto ID + ticket_id che incrementa..? e poi quando stampo printf("ID-%04d\n", ticket.ticket_id);
    char ticket_title[50]; // titolo del ticket
    char ticket_description[200]; // descrizione del ticket
    char ticket_creation_date[11]; // data di creazione del ticket
    char ticket_priority[10]; // priorità del ticket
    char ticket_status[15]; // stato del ticket
    char ticket_assignedAgent[50]; // agente assegnato al ticket
};

/*
LE FACCIO DI TIPO int PER GESTIRE MEGLIO GLI ERRORI
*/

//TODO: int findTicket(int clientSocketFd, int userChoice);
int createTicket(const char *ticket_title, const char *ticket_description, const int ticket_priority, char *buffer, size_t bufferSize);
//TODO: int assignTicket(int clientSocketFd, int userChoice);
//TODO: int modifyTicket(int clientSocketFd, int userChoice);
//TODO: int registerUser(int clientSocketFd, int userChoice);

int incrementTicketID(int *ticket_id);
int currentDate(char *bufferCurrentDate, size_t bufferDateSize);
int assignPriority(int priorityInt, char *bufferPriority, size_t bufferPrioritySize);

#endif