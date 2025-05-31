#include "ticket.h"
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <time.h>
#include <sys/file.h>

char line[5000];
/*-------------------------------RICERCA TICKET-------------------------------------------------------------------------------------------------------------*/
int findTicket(const char *ticket_id, char *buffer, size_t bufferSize) {
    FILE *ticketFile;

    ticketFile = fopen("tickets.txt", "r");
    if (ticketFile == NULL) {
        snprintf(buffer, bufferSize, "\033[1;31m[ERROR]: Error opening tickets file: %s\033[0m", strerror(errno));
        return -1;
    }

    memset(line, 0, sizeof(line));

    while (fgets(line, sizeof(line), ticketFile)) {
        //verifica che la riga inizi proprio con l’ID cercato, seguito dal separatore '|'
        if(strncmp(line, ticket_id, strlen(ticket_id)) == 0 && line[strlen(ticket_id)] == '|') {
            fclose(ticketFile);
            printTicket(line, buffer, bufferSize);
            return 0;
        }
    }
    snprintf(buffer, bufferSize, "\033[1;38;5;208m[INFO]: Ticket with ID '%s' not found.\033[0m\n", ticket_id);
    fclose(ticketFile);
    return -1;
}
/*-------------------------------CREAZIONE TICKET----------------------------------------------------------------------------------------------------------------*/
int createTicket(const char *ticket_title, const char *ticket_description, const int ticket_priority, char *buffer, size_t bufferSize) {
    FILE *ticketFile;
    struct ticketRecord ticket;
    
    ticketFile = fopen("tickets.txt", "a+");
    if (ticketFile == NULL) {
        snprintf(buffer, bufferSize, "Error opening tickets file: %s", strerror(errno));
        return -1;
    }

    if(flock(fileno(ticketFile), LOCK_EX) == -1) {
        snprintf(buffer, bufferSize, "Error locking tickets File: %s", strerror(errno));
        fclose(ticketFile);
        return -1;
    }

    // TICKET ID assegnato dal server
    if(incrementTicketID(&ticket.ticket_id) != 0) {
        snprintf(buffer, bufferSize, "\033[1;31m[ERROR]: Unable to get IDs. Operation canceled.\033[0m\n");
        flock(fileno(ticketFile), LOCK_UN);
        fclose(ticketFile);
        return -1;
    }

    // TITOLO TICKET ricevuto dal client
    snprintf(ticket.ticket_title, sizeof(ticket.ticket_title), "%s", ticket_title);

    // DESCRIZIONE TICKET ricevuta dal client
    snprintf(ticket.ticket_description, sizeof(ticket.ticket_description), "%s", ticket_description);

    // DATA CREAZIONE TICKET assegnata dal server
    if (currentDate(ticket.ticket_creation_date, sizeof(ticket.ticket_creation_date)) != 0) {
        snprintf(buffer, bufferSize, "\033[1;31m[ERROR]: Unable to get current date. Operation canceled.\033[0m\n");
        flock(fileno(ticketFile), LOCK_UN);
        fclose(ticketFile);
        return -1; 
    }

    // PRIORITÀ TICKET ricevuta dal client
    if(assignPriority(ticket_priority, ticket.ticket_priority, sizeof(ticket.ticket_priority)) != 0) {
        snprintf(buffer, bufferSize, "\033[1;31m[ERROR]: Unable to assign priority. Operation canceled.\033[0m\n");
        flock(fileno(ticketFile), LOCK_UN);
        fclose(ticketFile);
        return -1;
    }

    // STATO TICKET DI DEFAULT ALLA CREAZIONE assegnato dal server
    snprintf(ticket.ticket_status, sizeof(ticket.ticket_status), "Open");
    // ASSEGNAZIONE TICKET DI DEFAULT ALLA CREAZIONE assegnato dal server
    snprintf(ticket.ticket_assignedAgent, sizeof(ticket.ticket_assignedAgent), "Unassigned");

    fprintf(ticketFile, "ID-%04d|%s|%s|%s|%s|%s|%s\n",
        ticket.ticket_id,
        ticket.ticket_title,
        ticket.ticket_description,
        ticket.ticket_creation_date,
        ticket.ticket_priority,
        ticket.ticket_status,
        ticket.ticket_assignedAgent
    );

    snprintf(buffer, bufferSize, "\033[1;32m[SUCCESS]: Ticket created successfully with ID: ID-%04d\033[0m", ticket.ticket_id);
    flock(fileno(ticketFile), LOCK_UN);
    fclose(ticketFile);
    return 0;
}
/*-------------------------------CREAZIONE TICKET ID-------------------------------------------------------------------------------------------------------------------*/
int incrementTicketID(int *ticket_id) {
    FILE *idTicketsFile;
    int last_id;

    idTicketsFile = fopen("last_ticket_id", "r+");

    if(idTicketsFile == NULL) {
        idTicketsFile = fopen("last_ticket_id", "w");

        if(idTicketsFile == NULL) {
            return -1;
        }

        if(flock(fileno(idTicketsFile), LOCK_EX) == -1) {
            fclose(idTicketsFile);
            return -1;
        }
    last_id = 1; //assegnazione primo ID 

    } else {
        if(flock(fileno(idTicketsFile), LOCK_EX) == -1) {
            fclose(idTicketsFile);
            return -1;
        }
        fscanf(idTicketsFile, "%d", &last_id); 
        last_id ++;
    }
    fseek(idTicketsFile, 0, SEEK_SET);

    fprintf(idTicketsFile, "%d", last_id);
    flock(fileno(idTicketsFile), LOCK_UN); 
    fclose(idTicketsFile);
    *ticket_id = last_id;
    return 0;
}
/*-------------------------------ASSEGNAZIONE AGENTE AL TICKET----------------------------------------------------------------------------------------------------------*/
int assignTicket(const char *ticket_id_to_find, int agentChosen, char *buffer, size_t bufferSize) {
    FILE *ticketFile;
    FILE *ticketFileUpdated;
    struct ticketRecord ticket;
    char agentName[100]; 
    int found = 0;

    if(getAgentName(agentChosen, agentName, sizeof(agentName)) == 0) {
        ticketFile = fopen("tickets.txt", "r");
        if (ticketFile == NULL) {
            snprintf(buffer, bufferSize, "\033[1;31m[ERROR]: Cannot open tickets.txt for reading: %s\033[0m\n", strerror(errno));
            return -1;
        }

        ticketFileUpdated = fopen("tickets_updated.txt", "w");
        if (ticketFileUpdated == NULL) {
            fclose(ticketFile);
            snprintf(buffer, bufferSize, "\033[1;31m[ERROR]: Cannot open temporary file: %s\033[0m\n", strerror(errno));
            return -1;
        }

        if(flock(fileno(ticketFile), LOCK_EX) == -1) {
            snprintf(buffer, bufferSize, "Error locking tickets File: %s", strerror(errno));
            fclose(ticketFile);
            return -1;
        }
        
        memset(line, 0, sizeof(line));

        while(fgets(line, sizeof(line), ticketFile)) {
            /* 
            Fino a che l'ID cercato non corrisponde a quello presente nella riga esaminiata nel file, 
            verrà copiata l'intera linea nel nuovo file temporaneo.
            Quando trova l'ID cercato, questa linea verrà modificata, ovvero il valore del campo 
            ticket_assignedAgent con il nome dell'agente scelto, poi verrà scritta nel nuovo file temporaneo.
            Se l'operazione ha successo, il file temporaneo sostituisce il file originale mantenendo 
            il registro ticket aggiornato.
            */

            char *fields[7];
            char *token;
            int i = 0;

            char lineCopy[5000];
            memset(lineCopy, 0, sizeof(lineCopy));
            strncpy(lineCopy, line, sizeof(lineCopy));

            token = strtok(lineCopy, "|");
            while (token != NULL && i < 7) {
                fields[i++] = token;
                token = strtok(NULL, "|");
            }

            if(i == 7) {
                sscanf(fields[0], "ID-%d", &ticket.ticket_id); 
                strncpy(ticket.ticket_title, fields[1], sizeof(ticket.ticket_title));
                strncpy(ticket.ticket_description, fields[2], sizeof(ticket.ticket_description));
                strncpy(ticket.ticket_creation_date, fields[3], sizeof(ticket.ticket_creation_date));
                strncpy(ticket.ticket_priority, fields[4], sizeof(ticket.ticket_priority));
                strncpy(ticket.ticket_status, fields[5], sizeof(ticket.ticket_status));
                strncpy(ticket.ticket_assignedAgent, fields[6], sizeof(ticket.ticket_assignedAgent));

                ticket.ticket_assignedAgent[strcspn(ticket.ticket_assignedAgent, "\n")] = '\0';

                if(strcmp(fields[0], ticket_id_to_find) == 0) {
                    strncpy(ticket.ticket_assignedAgent, agentName, sizeof(ticket.ticket_assignedAgent));
                    found = 1;
                }

                fprintf(ticketFileUpdated, "ID-%04d|%s|%s|%s|%s|%s|%s\n",
                ticket.ticket_id,
                ticket.ticket_title,
                ticket.ticket_description,
                ticket.ticket_creation_date,
                ticket.ticket_priority,
                ticket.ticket_status,
                ticket.ticket_assignedAgent);
            } else {
                snprintf(buffer, bufferSize, "\033[1;31m[ERROR]: Unable to assign agent, one ticket record is malformed, ask to Administrator.\033[0m\n");
                flock(fileno(ticketFile), LOCK_UN);
                fclose(ticketFile);
                fclose(ticketFileUpdated);
                remove("tickets_updated.txt");
                return -1;
            }
        }

        if(found == 0) {
            snprintf(buffer, bufferSize, "\033[1;31m[ERROR]: Unable to assign agent, the ticket doesn not exists.\033[0m\n");
            flock(fileno(ticketFile), LOCK_UN);
            fclose(ticketFile);
            fclose(ticketFileUpdated);
            remove("tickets_updated.txt");
            return 1;
        }

        snprintf(buffer, bufferSize, "\033[1;32m[SUCCESS]: Ticket file updated successfully: Agent assigned.\033[0m");
        flock(fileno(ticketFile), LOCK_UN);
        fclose(ticketFile);
        fclose(ticketFileUpdated);
        remove("tickets.txt");
        rename("tickets_updated.txt", "tickets.txt");
        return 0;
    }
    snprintf(buffer, bufferSize, "\033[1;31m[ERROR]: Invalid agent selection.\033[0m");
    return -1;
}
/*-------------------------------MODIFICA TICKET------------------------------------------------------------------------------------------------------------------*/
int modifyData(const char *ticketIDToFind, int fieldToModify, int valueChosen, char *buffer, size_t bufferSize) {
    FILE *ticketFile;
    FILE *ticketFileUpdated;
    struct ticketRecord ticket;
    char prioritytName[20];
    char statustName[20]; 
    int found = 0;

    ticketFile = fopen("tickets.txt", "r");
    if (ticketFile == NULL) {
        snprintf(buffer, bufferSize, "\033[1;31m[ERROR]: Cannot open tickets.txt for reading: %s\033[0m\n", strerror(errno));
        return -1;
    }

    ticketFileUpdated = fopen("tickets_updated.txt", "w");
    if (ticketFileUpdated == NULL) {
        fclose(ticketFile);
        snprintf(buffer, bufferSize, "\033[1;31m[ERROR]: Cannot open temporary file: %s\033[0m\n", strerror(errno));
        return -1;
    }

    if(flock(fileno(ticketFile), LOCK_EX) == -1) {
        snprintf(buffer, bufferSize, "Error locking tickets File: %s", strerror(errno));
        fclose(ticketFile);
        return -1;
    }
        
    memset(line, 0, sizeof(line)); 
    
    while(fgets(line, sizeof(line), ticketFile)) {
        /* 
        Fino a che l'ID cercato non corrisponde a quello presente nella riga esaminiata nel file, 
        verrà copiata l'intera linea nel nuovo file temporaneo.
        Quando trova l'ID cercato, questa linea verrà modificata, ovvero il valore del campo 
        scelto con il valore scelto, poi verrà scritta nel nuovo file temporaneo.
        Se l'operazione ha successo, il file temporaneo sostituisce il file originale mantenendo 
        il registro ticket aggiornato.
        */
        char *fields[7];
        char *token;
        int i = 0;

        char lineCopy[5000];
        memset(lineCopy, 0, sizeof(lineCopy));
        strncpy(lineCopy, line, sizeof(lineCopy));

        token = strtok(lineCopy, "|");
        while (token != NULL && i < 7) {
            fields[i++] = token;
            token = strtok(NULL, "|");
        }

        if(i == 7) {
            sscanf(fields[0], "ID-%d", &ticket.ticket_id); 
            strncpy(ticket.ticket_title, fields[1], sizeof(ticket.ticket_title));
            strncpy(ticket.ticket_description, fields[2], sizeof(ticket.ticket_description));
            strncpy(ticket.ticket_creation_date, fields[3], sizeof(ticket.ticket_creation_date));
            strncpy(ticket.ticket_priority, fields[4], sizeof(ticket.ticket_priority));
            strncpy(ticket.ticket_status, fields[5], sizeof(ticket.ticket_status));
            strncpy(ticket.ticket_assignedAgent, fields[6], sizeof(ticket.ticket_assignedAgent));

            ticket.ticket_assignedAgent[strcspn(ticket.ticket_assignedAgent, "\n")] = '\0';

            if(strcmp(fields[0], ticketIDToFind) == 0) {
                if(fieldToModify == 1) {
                    assignPriority(valueChosen, prioritytName, sizeof(prioritytName)); 
                    strncpy(ticket.ticket_priority, prioritytName, sizeof(ticket.ticket_priority));
                    found = 1;
                } else if (fieldToModify == 2) {
                    assignStatus(valueChosen, statustName, sizeof(statustName)); 
                    strncpy(ticket.ticket_status, statustName, sizeof(ticket.ticket_status));
                    found = 1;
                } else {
                    snprintf(buffer, bufferSize, "\033[1;31m[ERROR]: Unable to read the modify chosen field. Repeat the modify operation from main menu.\033[0m\n");
                    flock(fileno(ticketFile), LOCK_UN);
                    fclose(ticketFile);
                    fclose(ticketFileUpdated);
                    remove("tickets_updated.txt");
                    return -1;
                }
            }

            //Scrive nel nuovo file
            fprintf(ticketFileUpdated, "ID-%04d|%s|%s|%s|%s|%s|%s\n",
                ticket.ticket_id,
                ticket.ticket_title,
                ticket.ticket_description,
                ticket.ticket_creation_date,
                ticket.ticket_priority,
                ticket.ticket_status,
                ticket.ticket_assignedAgent
            );

        } else {
            snprintf(buffer, bufferSize, "\033[1;31m[ERROR]: Unable to modify ticket, one ticket record is malformed, ask to Administrator.\033[0m\n");
            flock(fileno(ticketFile), LOCK_UN);
            fclose(ticketFile);
            fclose(ticketFileUpdated);
            remove("tickets_updated.txt");
            return -1;
        }
    }
    if (found == 0) {
        snprintf(buffer, bufferSize, "\033[1;31m[ERROR]: Unable to modify data, the ticket doesn not exists.\033[0m\n");
        flock(fileno(ticketFile), LOCK_UN);
        fclose(ticketFile);
        fclose(ticketFileUpdated);
        remove("tickets_updated.txt");
        return 1;
    }
    snprintf(buffer, bufferSize, "\033[1;32m[SUCCESS]: Ticket file updated successfully: \033[0m");
    flock(fileno(ticketFile), LOCK_UN);
    fclose(ticketFile);
    fclose(ticketFileUpdated);
    remove("tickets.txt");
    rename("tickets_updated.txt", "tickets.txt");
    return 0;
}
/*-------------------------------STAMPA INFORMAZIONI TICKET------------------------------------------------------------------------------------------------------*/
int printTicket(const char *ticketLine, char *buffer, size_t bufferSize) {
    char receivedLine[5000], *fields[7];
    int i = 0;

    snprintf(receivedLine, sizeof(receivedLine), "%s", ticketLine);

    char *field = strtok(receivedLine, "|");
    while (field != NULL && i < 7) {
        fields[i++] = field;
        field = strtok(NULL, "|");
    }

    /* 
    Il ciclo while() sopra farà quanto segue:
    receivedLine = "<ID>|<Titolo>|<Descrizione>|<gg-mm-aaaa>|<Priorità>|<Stato>|<Agente>"
    fields[0] = "<ID>"
    fields[1] = "<Titolo>"
    fields[2] = "<Descrizione>"
    fields[3] = "<gg-mm-aaaa>"
    fields[4] = "<Priorità>"
    fields[5] = "<Stato>"
    fields[6] = "<Agente>"
    */

    if (i != 7) {
        snprintf(buffer, bufferSize, "\033[1;31m[ERROR]: Malformed ticket data.\033[0m\n");
        return -1;
    }

    snprintf(buffer, bufferSize,
    "\033[1;34m[Ticket ID]:\033[0m %s\n"
    "\033[1;34m[Ticket Title]:\033[0m %s\n"
    "\033[1;34m[Ticket Description]:\033[0m %s\n"
    "\033[1;34m[Ticket Creation Date]:\033[0m %s\n"
    "\033[1;34m[Ticket Priority]:\033[0m %s\n"
    "\033[1;34m[Ticket Status]:\033[0m %s\n"
    "\033[1;34m[Ticket Assigned Agent]:\033[0m %s",
    fields[0], fields[1], fields[2], fields[3],
    fields[4], fields[5], fields[6]);

    return 0;
}
/*-------------------------------STAMPA AGENTI------------------------------------------------------------------------------------------------------------------------*/
int printAgents(char *buffer, size_t bufferSize) {
    FILE *ticketAgents;
    char fileLine[100];
    size_t currentLength = 0;
    int agentNumber = 1;
    
    /* Nel file agents.txt ogni linea è un agente e sono salvati come segue:
    Mario|Rossi
    Giulia|Bianchi
    Francesco|Neri
    Lucrezia|Verdi
    
    Se l'operaziona successo e non ci sono errori, invierà al client:
    Available Agents:
    [1] Mario Rossi
    [2] Giulia Bianchi
    [3] Francesco Neri
    [4] Lucrezia Verdi
    */

    ticketAgents = fopen("agents.txt", "r");
    if(ticketAgents == NULL) {
        snprintf(buffer, bufferSize, "\033[1;31m[ERROR]: Error opening agents file: %s\033[0m", strerror(errno));
        return -1;
    }

    currentLength += snprintf(buffer + currentLength, bufferSize - currentLength, "\033[1;34mAvailable Agents:\033[0m\n");

    while(fgets(fileLine, sizeof(fileLine), ticketAgents)) {
        fileLine[strcspn(fileLine, "\n")] = 0;
        char *agentName = strtok(fileLine, "|");
        char *agentSurname = strtok(NULL, "|");

        if(agentName == NULL || agentSurname == NULL) {
            snprintf(buffer, bufferSize, "\033[1;31m[ERROR]: Malformed agents data.\033[0m\n");
            fclose(ticketAgents);
            return -1;
        }
        currentLength += snprintf(buffer + currentLength, bufferSize - currentLength, "[%d] %s %s\n", agentNumber++, agentName, agentSurname);
    }
    fclose(ticketAgents);
    return 0; 
}
/*-------------------------------DATA CORRENTE--------------------------------------------------------------------------------------------------------------*/
int currentDate(char *bufferCurrentDate, size_t bufferDateSize) {
    time_t rawTime;
    struct tm *timeInfo;

    time(&rawTime);
    timeInfo = localtime(&rawTime);

    if(strftime(bufferCurrentDate, bufferDateSize, "%d-%m-%Y", timeInfo) == 0) {
        return -1;
    }
    return 0;
}
/*-------------------------------PRIORITÀ TICKET---------------------------------------------------------------------------------------------------------------------------------*/
int assignPriority(int priorityChosen, char *bufferPriority, size_t bufferPrioritySize) {
    switch (priorityChosen) {
    case 1:
        snprintf(bufferPriority, bufferPrioritySize, "Critical");
        break;
    case 2:
        snprintf(bufferPriority, bufferPrioritySize, "High");
        break;

    case 3:
        snprintf(bufferPriority, bufferPrioritySize, "Medium");
        break;
    
    case 4:
        snprintf(bufferPriority, bufferPrioritySize, "Low");
        break;
    }
return 0;
}
/*-------------------------------NOMINATIVO AGENTE-------------------------------------------------------------------------------------------------------------------------*/
int getAgentName(int agentChosen, char *bufferAgentName, size_t bufferAgentNameSize) {
    FILE *ticketAgents;
    char fileLine[100];
    int currentAgent = 1;

    ticketAgents = fopen("agents.txt", "r");
    if(ticketAgents == NULL) {
        snprintf(bufferAgentName, bufferAgentNameSize, "\033[1;31m[ERROR]: Error opening agents file: %s\033[0m", strerror(errno));
        return -1;
    }

    while(fgets(fileLine, sizeof(fileLine), ticketAgents)) {
        fileLine[strcspn(fileLine, "\n")] = 0;

        if(currentAgent == agentChosen) {
            char *removeCharPipe = strchr(fileLine, '|');
            if (removeCharPipe != NULL) {
                *removeCharPipe = ' '; // Sostituisce '|' con spazio
            }

            snprintf(bufferAgentName, bufferAgentNameSize, "%s", fileLine);
            fclose(ticketAgents);
            return 0;
        }
        currentAgent++;
    }
    fclose(ticketAgents);
    return -1;
}
/*-------------------------------STATO TICKET-------------------------------------------------------------------------------------------------------------------------*/
int assignStatus(int statusChosen, char *bufferStatus, size_t bufferStatusSize) {
    switch (statusChosen) {
    case 1:
        snprintf(bufferStatus, bufferStatusSize, "In Progress");
        break;
    case 2:
        snprintf(bufferStatus, bufferStatusSize, "Resolved");
        break;

    case 3:
        snprintf(bufferStatus, bufferStatusSize, "Closed");
        break;
    }
return 0;
}