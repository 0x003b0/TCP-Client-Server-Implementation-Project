#include "ticket.h"
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <time.h>

#include <sys/file.h> //per lock

char line[5000];

/*-------------------------------FIND TICKET---------------------------------------------------------------------------------------------------------------------------------*/
int findTicket(const char *ticket_id, char *buffer, size_t bufferSize) {
    FILE *ticketFile;

    ticketFile = fopen("tickets.txt", "r");
    if (ticketFile == NULL) {
        snprintf(buffer, bufferSize, "\033[1;31m[ERROR]: Error opening tickets file: %s\033[0m", strerror(errno));
        return -1;
    }

    memset(line, 0, sizeof(line));

    while (fgets(line, sizeof(line), ticketFile)) {
        //Controlla se l’inizio della riga corrisponde a ticket_id, e che dopo ci sia un "|"
        if(strncmp(line, ticket_id, strlen(ticket_id)) == 0 && line[strlen(ticket_id)] == '|') {
            //se lo trova:
            fclose(ticketFile);
            printTicket(line, buffer, bufferSize);
            return 0;
        }
    }
    snprintf(buffer, bufferSize, "\033[1;38;5;208m[INFO]: Ticket with ID '%s' not found.\033[0m\n", ticket_id);
    fclose(ticketFile);
    return -1;
}
/*-------------------------------CREATE TICKET---------------------------------------------------------------------------------------------------------------------------------*/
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

    //TICKET_ID assegnato dal server
    if(incrementTicketID(&ticket.ticket_id) != 0) {
        snprintf(buffer, bufferSize, "\033[1;31m[ERROR]: Unable to get IDs. Operation canceled.\033[0m\n");
        //qui chiudo il file ticket.txt perchè se incrementTicketID fallisce, resta aperto! 
        flock(fileno(ticketFile), LOCK_UN);
        fclose(ticketFile);
        return -1;
    }

    //TICKET_TITLE ricevuto dal client
    snprintf(ticket.ticket_title, sizeof(ticket.ticket_title), "%s", ticket_title);
    //TICKET_DESCRIPTION ricevuto dal client
    snprintf(ticket.ticket_description, sizeof(ticket.ticket_description), "%s", ticket_description);

    //TICKET_CREATION_DATE assegnato dal server
    if (currentDate(ticket.ticket_creation_date, sizeof(ticket.ticket_creation_date)) != 0) {
        snprintf(buffer, bufferSize, "\033[1;31m[ERROR]: Unable to get current date. Operation canceled.\033[0m\n");
        flock(fileno(ticketFile), LOCK_UN);
        fclose(ticketFile);
        return -1; 
    }

    //TICKET_PRIORITY ricevuto dal client [ma riceve un intero tra 1 e 4 e il server lo deve gestire, funzione con assignPriority() che prende l'intero del client
    //e lo trasforma in base a quello che ha messo il client in "Critical", "High", "Medium", "Low"]

    if(assignPriority(ticket_priority, ticket.ticket_priority, sizeof(ticket.ticket_priority)) != 0) {
        snprintf(buffer, bufferSize, "\033[1;31m[ERROR]: Unable to assign priority. Operation canceled.\033[0m\n");
        flock(fileno(ticketFile), LOCK_UN);
        fclose(ticketFile);
        return -1;
    }

    snprintf(ticket.ticket_status, sizeof(ticket.ticket_status), "Open");
    snprintf(ticket.ticket_assignedAgent, sizeof(ticket.ticket_assignedAgent), "Unassigned");

    //aggiunge dati nel file ticket.txt cosi: 
    //ID-0001|Malware Found|A malware has been found...|01-12-2025|High|Open|Unassigned
    fprintf(ticketFile, "ID-%04d|%s|%s|%s|%s|%s|%s\n",
        ticket.ticket_id,
        ticket.ticket_title,
        ticket.ticket_description,
        ticket.ticket_creation_date,
        ticket.ticket_priority,
        ticket.ticket_status,
        ticket.ticket_assignedAgent);

    //questo va rinviato al client
    snprintf(buffer, bufferSize, "\033[1;32m[SUCCESS]: Ticket created successfully with ID: ID-%04d\033[0m\n", ticket.ticket_id);
    flock(fileno(ticketFile), LOCK_UN);
    fclose(ticketFile);
    return 0; //per convenzione è return 0; (0 è per success)
}
/*-------------------------------CREATE ID TICKET---------------------------------------------------------------------------------------------------------------------------------*/
int incrementTicketID(int *ticket_id) {
    FILE *idTicketsFile;
    char idBuffer[16];
    int last_id;

    //apertura file che contiene ultimo ID
    idTicketsFile = fopen("last_ticket_id", "r+");

    if(idTicketsFile == NULL) {
        //se il file non esiste lo creiamo e inizializziamo l'id a 1
        idTicketsFile = fopen("last_ticket_id", "w");

        if(idTicketsFile == NULL) {
            //errore di creazione file
            return -1;
        }

        //lockare il file appena creato:
        if(flock(fileno(idTicketsFile), LOCK_EX) == -1) {
            fclose(idTicketsFile);
            return -1;
        }
    last_id = 1; //assegno primo ID 

    } else {
        //se il file esiste, allora:

        if(flock(fileno(idTicketsFile), LOCK_EX) == -1) {
            fclose(idTicketsFile);
            return -1;
        }
        //leggere valore che c'è nel file prima di incrementarlo
        fscanf(idTicketsFile, "%d", &last_id); 
        last_id ++;
    }
    //torno all'inizio del file per sovrascrivere:
    fseek(idTicketsFile, 0, SEEK_SET);

    //scrivo nuovo id nel file: 
    fprintf(idTicketsFile, "%d", last_id);
    flock(fileno(idTicketsFile), LOCK_UN); //sblocco file
    fclose(idTicketsFile);
    *ticket_id = last_id;  // Aggiorniamo il valore del ticket_id passato dalla funzione chiamante

    return 0;
}
/*-------------------------------ASSIGN AGENT TO TICKET---------------------------------------------------------------------------------------------------------------------------------*/
int assignTicket(const char *ticket_id_to_find, int agentChosen, char *buffer, size_t bufferSize) {
    FILE *ticketFile;
    FILE *ticketFileUpdated;
    struct ticketRecord ticket;
    char agentName[100]; 
    int found = 0;

    if(getAgentName(agentChosen, agentName, sizeof(agentName)) == 0) {
        //vuol dire che ha trovato l'agente e ha il nome
    
        ticketFile = fopen("tickets.txt", "r");
        if (ticketFile == NULL) {
            snprintf(buffer, bufferSize, "\033[1;31m[ERROR]: Cannot open tickets.txt for reading: %s\033[0m\n", strerror(errno));
            return -1;
        }

        // File temporaneo dove riscriveremo tutto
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
            finchè l'ID cercato non corrisponde a quello nel file, verrà copiata l'intera linea nel nuovo file ticketFileUpdated
            quando trova l'ID cercato, questa linea verrà modificata, ovvero il valore del campo ticket_assignedAgent con agentName, poi verrà copiata (scritta) nel nuovo file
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

                ticket.ticket_assignedAgent[strcspn(ticket.ticket_assignedAgent, "\n")] = '\0'; // Rimuove newline finale da agent name (se presente)

                if(strcmp(fields[0], ticket_id_to_find) == 0) {
                    strncpy(ticket.ticket_assignedAgent, agentName, sizeof(ticket.ticket_assignedAgent));
                    found = 1;
                }

                //Scrive nel nuovo file
                fprintf(ticketFileUpdated, "ID-%04d|%s|%s|%s|%s|%s|%s\n",
                ticket.ticket_id,
                ticket.ticket_title,
                ticket.ticket_description,
                ticket.ticket_creation_date,
                ticket.ticket_priority,
                ticket.ticket_status,
                ticket.ticket_assignedAgent);
            } else {
                //Se la riga è malformata, annullo l'operazione, annullo tutto e dico all'utente di parlare con un amministratore:
                snprintf(buffer, bufferSize, "\033[1;31m[ERROR]: Unable to assign agent, one ticket record is malformed, ask to Administrator.\033[0m\n");
                flock(fileno(ticketFile), LOCK_UN);
                fclose(ticketFile);
                fclose(ticketFileUpdated);
                remove("tickets_updated.txt");
                return -1; //o return 1;?
            }
        }
        //arriva qui quando ha copiato tutte le righe
        if(found == 0) {
            //se non ha trovato il ticket e allora:
            snprintf(buffer, bufferSize, "\033[1;31m[ERROR]: Unable to assign agent, the ticket doesn not exists.\033[0m\n");
            flock(fileno(ticketFile), LOCK_UN);
            fclose(ticketFile);
            fclose(ticketFileUpdated);
            remove("tickets_updated.txt");
            return 1; //insuccesso
        }

        //se arrivato qui invece, il ticket è stato trovato e modificato
        snprintf(buffer, bufferSize, "\033[1;32m[SUCCESS]: Ticket file updated successfully: Agent assigned.\033[0m\n");
        flock(fileno(ticketFile), LOCK_UN);
        fclose(ticketFile);
        fclose(ticketFileUpdated);
        remove("tickets.txt");
        rename("tickets_updated.txt", "tickets.txt");
        return 0; //successo
    }
    snprintf(buffer, bufferSize, "\033[1;31m[ERROR]: Invalid agent selection.\033[0m\n");
    return -1;
}
/*-------------------------------MODIFY TICKET---------------------------------------------------------------------------------------------------------------------------------*/
//in realtà seguendo il ragionamento che facevo 
//int modifyPriority();
//int modifyStatus();
/*
Li posso mettere insieme!
int modifyData(const char *ticket_id_to_find, int chosen_field_to_modify, const char *modifyField, char *buffer, size_t bufferSize);
*/

/*
PER METTERLI INSIEME QUESTO È IL RAGIONAMENTO:
1) Apri il file tickets.txt
2) cerca l'ID e nel mentre copia tutta la linea se non ha ID corrispondente nel nuovo file
3) quando trovi ID: compare param modifyField [questo param è presente nella funzione]:
    Se: 
    - se chosen_field_to_modify == 1 allora modifica il la priorità
        dato che nella funzione viene passato un numero (ovvero la sceltà di priorità da 1 a 4 inclusi), 
        all'interno di questa funzione bisognerà chiamarne un altra che trasforma il numero in parola, 
        ovvero assignPriority().
        Assegnare il valore ad un buffer char chiamato "priorityName"

    - se chosen_field_to_modify == 2 allora modifica lo status
        dato che nella funzione viene passato un numero (ovvero la sceltà di status da 1 a 3 inclusi):
        [1] In Progress
        [2] Resolved
        [3] Closed
        all'interno di questa funzione bisognerà chiamarne un altra che trasforma il numero in parola, 
        ovvero assignStatus().
        Assegnare il valore ad un buffer char chiamato "statusName"

    dopo, che sia chosen_field_to_modify == 1 o chosen_field_to_modify == 2, sovrascrive il valore scelto da modificare e poi 
    riscrive l'intera linea nel nuovo file

Tutto questo lo riprendo da assignTicket() ma con le leggeri modifiche
*/
//TODO:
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

    // File temporaneo dove riscriveremo tutto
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
        finchè l'ID cercato non corrisponde a quello nel file, verrà copiata l'intera linea nel nuovo file ticketFileUpdated
        quando trova l'ID cercato, questa linea verrà modificata, ovvero il valore del campo ticket_assignedAgent con agentName, poi verrà copiata (scritta) nel nuovo file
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

            ticket.ticket_assignedAgent[strcspn(ticket.ticket_assignedAgent, "\n")] = '\0'; // Rimuove newline finale da agent name (se presente)

            //QUESTA È LA LOGICA GIUSTA:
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
                    //so bene che il valore di fieldToModify è 1 o 2. Però dato che potrebbe succedere qualche problema,
                    //non mi fido e metto cmq gestione errore, o è ridondante? come vedi ho copiato qui sotto ciò che era scritto tra else {} dopo
                    //in realtá basta found? però qui ci troviamo davanti ad un altro tipo di errore...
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
            //Se la riga è malformata, annullo l'operazione, annullo tutto e dico all'utente di parlare con un amministratore:
            snprintf(buffer, bufferSize, "\033[1;31m[ERROR]: Unable to modify ticket, one ticket record is malformed, ask to Administrator.\033[0m\n");
            flock(fileno(ticketFile), LOCK_UN);
            fclose(ticketFile);
            fclose(ticketFileUpdated);
            remove("tickets_updated.txt");
            return -1; //o return 1;? io qui metterei 1 non -1...
        }
    }
    //arriva qui quando ha copiato tutte le righe
    if (found == 0) {
        //se non ha trovato il ticket e allora:
        snprintf(buffer, bufferSize, "\033[1;31m[ERROR]: Unable to assign agent, the ticket doesn not exists.\033[0m\n");
        flock(fileno(ticketFile), LOCK_UN);
        fclose(ticketFile);
        fclose(ticketFileUpdated);
        remove("tickets_updated.txt");
        return 1; //insuccesso
    }
    //se arrivato qui invece, il ticket è stato trovato e modificato
    snprintf(buffer, bufferSize, "\033[1;32m[SUCCESS]: Ticket file updated successfully: \033[0m\n");
    flock(fileno(ticketFile), LOCK_UN);
    fclose(ticketFile);
    fclose(ticketFileUpdated);
    remove("tickets.txt");
    rename("tickets_updated.txt", "tickets.txt");
    return 0; //successo
}
/*-------------------------------PRINT INFO TICKET---------------------------------------------------------------------------------------------------------------------------------*/
//questa funzione serve per findTicket() sopra
int printTicket(const char *ticketLine, char *buffer, size_t bufferSize) {
    //questa funzione deve stampare solo e soltanto la linea dell'ID trovato (ovvero la riga nel formato, come segue è un esempio):
    char receivedLine[5000], *fields[7]; //7 campi nel ticket
    int i = 0;

    //riceve una riga:
    //faccio una copia della riga ricevuta da findTicket() (ticketLine) dentro receivedLine, per non toccare l’originale
    snprintf(receivedLine, sizeof(receivedLine), "%s", ticketLine);

    //spezza la riga ricevuto in campi 
    char *field = strtok(receivedLine, "|"); //prende il primo campo prima del carattere "|""
    while (field != NULL && i < 7) {
        fields[i++] = field;
        field = strtok(NULL, "|");
    }

    /*codice sopra (ciclo farà questo):
    ticketLine = "ID-0001|Crash app|Errore su login|2024-01-01|Alta|Aperto|Marco"
    → fields[0] = "ID-0001"
    → fields[1] = "Crash app"
    → fields[2] = "Errore su login"
    → fields[3] = "2024-01-01"
    → fields[4] = "Alta"
    → fields[5] = "Aperto"
    → fields[6] = "Marco"
    */

    if (i != 7) {
        snprintf(buffer, bufferSize, "\033[1;31m[ERROR]: Malformed ticket data.\033[0m\n");
        return -1;
    }

    //snprintf(buffer, bufferSize, "\033[1;32m[SUCCESS]: Ticket created successfully with ID: ID-%04d\033[0m\n", ticket.ticket_id);

    snprintf(buffer, bufferSize,
    "\033[1;34m[Ticket ID]:\033[0m %s\n"
    "\033[1;34m[Ticket Title]:\033[0m %s\n"
    "\033[1;34m[Ticket Description]:\033[0m %s\n"
    "\033[1;34m[Ticket Creation Date]:\033[0m %s\n"
    "\033[1;34m[Ticket Priority]:\033[0m %s\n"
    "\033[1;34m[Ticket Status]:\033[0m %s\n"
    "\033[1;34m[Ticket Assigned Agent]:\033[0m %s\n",
    fields[0], fields[1], fields[2], fields[3],
    fields[4], fields[5], fields[6]);

    return 0;
}
/*-------------------------------PRINT AGENTS---------------------------------------------------------------------------------------------------------------------------------*/
int printAgents(char *buffer, size_t bufferSize) {
    FILE *ticketAgents; //puntatore al file
    char fileLine[100];
    size_t currentLength = 0; //Tiene traccia di quanti caratteri ha già scritto nel buffer, serve per sapere dove continuare a scrivere
    int agentNumber = 1; //Serve per stampare [1], [2], ecc. prima del nome dell’agente; Lo incrementi a ogni riga
    /*nel file agents.txt ogni linea è un agente e sono salvati cosi nel file:

    Mario|Rossi
    Giulia|Bianchi
    Francesco|Neri
    Lucrezia|Verdi
    
    bene, io voglio che li mandi cosi al client:
    Available Agents:
    [1] Mario Rossi
    [2] Giulia Bianchi
    [3] Francesco Neri
    [4] Lucrezia Verdi

    con questo colore \033[1;34m
    */

    ticketAgents = fopen("agents.txt", "r");
    if(ticketAgents == NULL) {
        snprintf(buffer, bufferSize, "\033[1;31m[ERROR]: Error opening agents file: %s\033[0m", strerror(errno));
        return -1;
    }

    // Intestazione:
    //aggiorno il valore di currentLength sommando quello che ritorna snprintf
    /*
    La funzione snprintf restituisce il numero di caratteri (byte) che ha scritto nel buffer, escluso il carattere di terminazione \0.
    Sommando (currentLength + snprintf), aggiorniamo sempre la posizione di scrittura successiva nel buffer, così i pezzi si concatenano correttamente.
    */
    currentLength += snprintf(buffer + currentLength, bufferSize - currentLength, "\033[1;34mAvailable Agents:\033[0m\n");

    while(fgets(fileLine, sizeof(fileLine), ticketAgents)) {
        fileLine[strcspn(fileLine, "\n")] = 0;         //Rimuovi newline
        //dividi nome e cognome (sono puntatori) con strtok
        char *agentName = strtok(fileLine, "|");
        char *agentSurname = strtok(NULL, "|");

        if(agentName == NULL || agentSurname == NULL) {
            snprintf(buffer, bufferSize, "\033[1;31m[ERROR]: Malformed agents data.\033[0m\n");
            fclose(ticketAgents);
            return -1;
        }
        currentLength += snprintf(buffer + currentLength, bufferSize - currentLength, "[%d] %s %s\n", agentNumber++, agentName, agentSurname);
    }

    /*e conseguentemente, invia questo al client:
    Available Agents:
    [1] Mario Rossi
    [2] Giulia Bianchi
    [3] Francesco Neri
    [4] Lucrezia Verdi
    */
    fclose(ticketAgents);
    return 0; 
}
/*-------------------------------CURRENT DATE FOR CREATING TICKET---------------------------------------------------------------------------------------------------------------------------------*/
int currentDate(char *bufferCurrentDate, size_t bufferDateSize) {
    time_t rawTime;
    struct tm *timeInfo;

    time(&rawTime); //ottieni tempo attuale, uso & perché la funzione time modifica il contenuto della variabile
    timeInfo = localtime(&rawTime); //Converti il tempo grezzo (rawTime) in data leggibile (timeInfo)

    //format "GG-MM-AAAA"
    if(strftime(bufferCurrentDate, bufferDateSize, "%d-%m-%Y", timeInfo) == 0) {
        return -1;
    }
    return 0; ///per convenzione è return 0; (0 è per success); non return 1; 
}
/*-------------------------------PRIORITY TICKET---------------------------------------------------------------------------------------------------------------------------------*/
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
/*-------------------------------AGENT NAME---------------------------------------------------------------------------------------------------------------------------------*/
int getAgentName(int agentChosen, char *bufferAgentName, size_t bufferAgentNameSize) {
    FILE *ticketAgents;
    char fileLine[100];
    int currentAgent = 1;

    ticketAgents = fopen("agents.txt", "r");
    if(ticketAgents == NULL) {
        snprintf(bufferAgentName, bufferAgentNameSize, "\033[1;31m[ERROR]: Error opening agents file: %s\033[0m", strerror(errno));
        return -1;
    }

    /*
    nel file i record saranno cosi:
    Mario|Rossi
    Giulia|Bianchi
    Francesco|Neri
    Lucrezia|Verdi
    */

    while(fgets(fileLine, sizeof(fileLine), ticketAgents)) {
        fileLine[strcspn(fileLine, "\n")] = 0; // Rimuove il \n finale se presente

        if(currentAgent == agentChosen) {
            //qui prende, per esempio "Mario|Rossi" che è il valore dentro fileLine e voglio farlo diventare "Mario Rossi" prima di scriverlo nel bufferAgentName, come fare? 
            // Trova il carattere '|' e lo sostituisce con uno spazio
            char *removeCharPipe = strchr(fileLine, '|'); //questo simbolo | è anche chiamato "Pipe"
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
    return -1; //agente non trovato o meglio return 1;?
}
/*-------------------------------STATUS TICKET---------------------------------------------------------------------------------------------------------------------------------*/
int assignStatus(int statusChosen, char *bufferStatus, size_t bufferStatusSize) {
    switch (statusChosen) {
    case 1:
        snprintf(bufferStatus, bufferStatusSize, "Critical");
        break;
    case 2:
        snprintf(bufferStatus, bufferStatusSize, "High");
        break;

    case 3:
        snprintf(bufferStatus, bufferStatusSize, "Medium");
        break;
    
    case 4:
        snprintf(bufferStatus, bufferStatusSize, "Low");
        break;
    }
return 0;
}