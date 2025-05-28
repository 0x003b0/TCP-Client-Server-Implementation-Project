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
    int ticket_id;
    char ticket_title[50];
    char ticket_description[200];
    char ticket_creation_date[11];
    char ticket_priority[10];
    char ticket_status[15];
    char ticket_assignedAgent[50];
};


//LE FACCIO DI TIPO int PER GESTIRE MEGLIO GLI ERRORI

int findTicket(const char *ticket_id, char *buffer, size_t bufferSize);
int createTicket(const char *ticket_title, const char *ticket_description, const int ticket_priority, char *buffer, size_t bufferSize);
int assignTicket(const char *ticket_id, int agentChosen, char *buffer, size_t bufferSize);
int modifyData(const char *ticketIDToFind, int fieldToModify, int valueChosen, char *buffer, size_t bufferSize);
int printTicket(const char *ticketLine, char *buffer, size_t bufferSize);
int printAgents(char *buffer, size_t bufferSize);
int incrementTicketID(int *ticket_id);
int currentDate(char *bufferCurrentDate, size_t bufferDateSize);
int assignPriority(int priorityInt, char *bufferPriority, size_t bufferPrioritySize);
int assignStatus(int statusChosen, char *bufferStatus, size_t bufferStatusSize);
int getAgentName(int agentChosen, char *bufferAgentName, size_t bufferAgentNameSize);

#endif