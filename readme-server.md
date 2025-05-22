# PROGETTO SO:
Realizzare tramite socket del dominio AF INET, una infrastruttura per:
- la realizzazione 
- gestione 
- consultazione  

di un sistema di richieste di supporto (Sistema di ticketing - Help Desk).

![alt text](https://www.codequoi.com/images/socket-c/sockets-en.drawio.png)

## Server: 
Si occupa di accettare connessioni da parte di client e di gestire le relative richieste di supporto (ticket) mediante un sistema di ticketing.
Ogni ticket è rappresentato da un record che contiene i seguenti campi:
| Ticket |  |
| --- | --- |
| Titolo | [Titolo del ticket] |
| Descrizione | [Descrizione del ticket] |
| Data di Creazione | [YYYY-MM-GG] |
| Priorità | [Critica / Alta / Media / Bassa] |
| Stato | [Aperto / In Corso / Chiuso] |
| Agente Assegnato | [Agente Assegnato] |

Il Server gestisce inoltre l'autenticazione degli utenti tramite login. 
Solo gli agenti di supporto autorizzati possono modificare i ticket (modificare lo stato, modificare/assegnare la priorità, ecc.), mentre i client standard possono esclusivamente inviare nuove richieste e visualizzare lo stato delle richieste inviate.


## Client: 
Si connette al server e interagisce con il sistema di ticketing.
Vi sono 2 tipologie di utenti: 
| Cliente Standard | Agente di Supporto Autenticato |
| --- | --- |
| Creare nuovi ticket | Assegnare ticket ad agenti |
| Consultare ticket esistenti (tramite ricerca per campi) | Modificare lo stato di un ticket (in corso, chiuso) e la priorità |
 
Il funzionamento di base del software sarà dunque il seguente: viene mandato in esecuzione il server, che rimane in attesa di informazioni da parte dei client. Vengono poi avviati alcuni processi client che richiedono la connessione al server. I client, una volta avviati, si connettono al server e scelgono l’operazione da effettuare mediante un menu interattivo: per inviare, consultare e modificare i ticket (in particolare, la modifica necessita di autenticazione).
Si gestiscano inoltre alcune situazioni di errore che si possono verificare più frequentemente, quali ad esempio: uso di una sintassi scorretta, ricerca di record inesistenti, errori di rete, tentativi di accesso non autorizzato, ecc.
Si considerino anche eventuali estensioni della descrizione di base di cui sopra, come ad esempio: la gestione delle priorità della coda dei ticket, l’utilizzo di una interfaccia grafica, ecc.

FUNZIONAMENTO:
1) Partenza del server che rimane in attesa di connessioni da parte dei client.
2) Avvio di uno o più client che si connettono al server.
3) Appena connesso, il client attraverso un menu interattivo può scegliere 
l’operazione da effettuare (in modo che il server capisca cosa voglia fare il client):
TICKETING SYSTEM:
Please choose the operation you want to perform:
[1] Consult a ticket
[2] Create a new ticket
[3] Assign a ticket 
[4] Modify a ticket
[5] Register a new user
[6] Exit

------------------------------------------------------------------------------------------------------------------------------------
-----------> ** Se pigiato [1], il client vorrà consultare un ticket tramite il suo ID:
Verrà restituito al client:
CONSULT A TICKET:
Please insert the ticket ID:
[Ticket ID]: ID010120231

Il server riceverà il valore dell'ID nel buffer con ```recv()``` e lo salverà in una variabile. Il server cercerà l'ID nel file di testo o json e se lo trova, dovrà immaganizzare i dati del ticket in una struttura e restituirli al client tramite buffer con ```send()```:

Il buffer dovrà contenere i seguenti dati ovviamente richiamando una funzione tipo printTickets():
[Ticket ID]: ID010120231
[Ticket Title]: {valore corrispondenti al ticket ID}
[Ticket Description]: {valore corrispondenti al ticket ID}
[Ticket Creation Date]: {valore corrispondenti al ticket ID}
[Ticket Priority]: {valore corrispondenti al ticket ID}
[Ticket Status]: {valore corrispondenti al ticket ID}
[Ticket Assigned Agent]: {valore corrispondenti al ticket ID}

{[valore] dovrà avere valore verde]}

**nota: azzera il buffer e le variabili**

-->Se il ID non esiste (quindi il server avrà cercato l'ID nel file di testo o json), il SERVER restituirà tramite buffer con send():
❌ [INFO]: Ticket with ID [valore immesso dal client] not found. {Marcato in rosso!} 

**nota: azzera il buffer ogni volta che invii una richiesta al client**
------------------------------------------------------------------------------------------------------------------------------------
-----------> ** Se pigiato [2], il client vorrà creare un ticket:
Verrà restituito al client:
[Ticket ID]: -- questo deve essere assegnato automaticamente dal server, il client non lo vedrà
[Ticket Title]:
[Ticket Description]:
[Ticket Creation Date]: -- questo deve essere assegnato automaticamente alla data odierna, il client non lo vedrà
[Ticket Priority]:
[Ticket Status]: -- questo deve essere assegnato automaticamente a "Open", il client in realtà non lo vedrà
[Ticket Assigned Agent]: -- questo deve essere assegnato automaticamente al valore "Unassigned", il client non lo vedrà 

quindi alla fine il client vedrà solo:
CREATE A TICKET: [or press [0] to cancel the operation (e torna al menu principale)]
[Ticket Title]:
[Ticket Description]:
[Ticket Priority]:

**Quindi il server riceverà i seguenti dati nel buffer con recv():**
[Ticket ID]: ID{ggmmaaaan} (ID-gg-mmaaaa-numero progressivo) -- questo lo assegna il server, dovrà concatenare la data odierna e un numero progressivo al ID
[Ticket Title]: {input ricevuto dal client}
[Ticket Description]: {input ricevuto dal client}
[Ticket Creation Date]: {data odierna} -- questo lo assegna il server con la funzione "strftime()"
[Ticket Priority]: {input ricevuto dal client}
[Ticket Status]: Open -- assegnato dal server, deve essere sempre "Open"
[Ticket Assigned Agent]: Unassigned -- assegnato dal server, deve essere sempre "Unassigned"

Il server dovrà scrivere i seguenti campi nel file di testo o json:
[Ticket ID]: ID{ggmmaaaan} (ID-gg-mmaaaa-numero progressivo) -- questo lo assegna il server, dovrà concatenare la data odierna e un numero progressivo al ID
[Ticket Title]: {input ricevuto dal client}
[Ticket Description]: {input ricevuto dal client}
[Ticket Creation Date]: {data odierna} -- questo lo assegna il server con la funzione "strftime()"
[Ticket Priority]: {input ricevuto dal client}
[Ticket Status]: Open -- assegnato dal server, deve essere sempre "Open"
[Ticket Assigned Agent]: Unassigned -- assegnato dal server, deve essere sempre "Unassigned"

Dopo aver scritto il ticket nel file di testo o json, il server restituirà tramite buffer con send():
✅ [SUCCESS]: Ticket with ID [ID] created successfully. {Marcato in verde!}
**nota: azzera il buffer ogni volta che invii una richiesta al client e anche le variabili**
------------------------------------------------------------------------------------------------------------------------------------
-----------> ** Se pigiato [3], il client vorrà assegnare un ticket:
Qui è importante che il client sia un agente autorizzato, altrimenti non potrà procedere.
Verrà restituito al client:
Please Authenticate yourself for ticket assignment or press [0] to cancel the operation (e il client torna al menu principale):
[Username]:
[Password]:

Il server riceverà il valore dell'username e password nel buffer con recv() e lo salverà in una variabile. Il server cercherà l'username e password nel file di testo o json e se lo trova, dovrà restituire al client tramite buffer con send():
✅ [SUCCESS]: Authenticated successfully. {Marcato in verde!}
**nota : azzera il buffer ogni volta che invii una richiesta al client e anche le variabili**

Il client inserirà il ticket ID e pigiando invio, il server restituirà :
Il server riceverà il valore dell'ID nel buffer con recv() e lo salverà in una variabile. Il server cercerà l'ID nel file di testo o json e se lo trova, dovrà immaganizzare i dati del ticket in una struttura e restituirli al client tramite buffer con send():

Il buffer dovrà contenere i seguenti dati ovviamente richiamando una funzione tipo printTickets():
[Ticket ID]: ID010120231
[Ticket Title]: {valore corrispondenti al ticket ID}
[Ticket Description]: {valore corrispondenti al ticket ID}
[Ticket Creation Date]: {valore corrispondenti al ticket ID}
[Ticket Priority]: {valore corrispondenti al ticket ID}
[Ticket Status]: {valore corrispondenti al ticket ID}
[Ticket Assigned Agent]: {valore corrispondenti al ticket ID}             <---------------------------------------|
                                                                                                                  |
{[valore] dovrà avere valore verde]}                                                                              |
**nota : azzera il buffer ogni volta che invii una richiesta al client e anche le variabili**                     |
                                                                                                                  |
--> Se il ID non esiste, il server restituirà al client tramite buffer con send():                                |
❌ [INFO]: Ticket with ID [ID] not found. {Marcato in rosso!} e torna al menu principale                          |
                                                                                                                  |
-->La seguente opzione verrà mostrata al client solo se l'ID esiste, quindi verrà stampata subito dopo questo ----|
Il client dovrà inserire il nome dell'agente a cui assegnare il ticket e il client visualizzerà:
ASSIGN A TICKET:
Please chose the agent to assign the ticket:
[1] Agent 1
[2] Agent 2
[3] Agent 3
[4] Agent 4
[5] Agent 5

Una volta che il server riceve nel buffer la scelta del client con recv() e la salva in una variabile, il server dovrà sovrascrivere
il campo "Ticket Assigned Agent" con il valore scelto dal client e poi restituirà al client tramite buffer con send():
✅ [SUCCESS]: Ticket with ID [ID] assigned to [Agent]. {Marcato in verde!} e restituisce il ticket aggiornato con la funzione printTickets():
[Ticket ID]: 
[Ticket Title]:
[Ticket Description]:
[Ticket Creation Date]:
[Ticket Priority]:
[Ticket Status]:
[Ticket Assigned Agent]:

{[valore] dovrà avere valore verde!}
**nota : azzera il buffer ogni volta che invii una richiesta al client e anche le variabili**
**nota anche se il ticket è già assegnato ad un agente, il client potrà comunque assegnarlo ad un altro agente.**
------------------------------------------------------------------------------------------------------------------------------------
-----------> ** Se pigiato [4], il client vorrà modificare un ticket:
Please Authenticate yourself for ticket assignment or press [0] to cancel the operation (e il client torna al menu principale):
[Username]:
[Password]:

Il server riceverà il valore dell'username e password nel buffer con recv() e lo salverà in una variabile. Il server cercherà l'username e password nel file di testo o json e se lo trova, dovrà restituire al client tramite buffer con send():
✅ [SUCCESS]: Authenticated successfully. {Marcato in verde!}
**nota : azzera il buffer ogni volta che invii una richiesta al client e anche le variabili**

MODIFY A TICKET: [or press [0] to cancel the operation (e torna al menu principale prima dell'autenticazione)]
Please insert the ticket ID:
[Ticket ID]:

--> Se il ID esiste, il server restituirà con la funzione printTickets():
[Ticket ID]: 
[Ticket Title]:
[Ticket Description]:
[Ticket Creation Date]:
[Ticket Priority]:  
[Ticket Status]:
[Ticket Assigned Agent]:

{[valore] dovrà avere valore verde!}

**nota : azzera il buffer ogni volta che invii una richiesta al client e anche le variabili**

-->La seguente opzione verrà mostrata al client solo se l'ID esiste, quindi verrà stampata subito dopo il ticket completo
A questo punto il client potrà modificare il ticket, quindi il client visualizzerà:
Please choose the field to modify or press [0] to cancel the operation:
[1] Ticket Priority
[2] Ticket Status

-> Se il client sceglie [1]: il client visualizzerà:
Please choose the new ticket priority or press [0] to cancel the operation (e torna al menu precedente, non al menu principale):
[1] Low
[2] Medium
[3] High
[4] Urgent
[5] Critical

a questo punto il server riceverà la scelta e sovrascriverà la priorià del ticket ID corrispondente e poi il server restituirà:
✅ [SUCCESS]: Ticket priority updated successfully. {Marcato in verde!} e restituisce il ticket aggiornato:
[Ticket ID]: ID010120231
[Ticket Title]: Analyze Phishing Mail
[Ticket Description]: CEO has been receiving phishing emails, please analyze them
[Ticket Creation Date]: 2023-01-01
[Ticket Priority]: Critical
[Ticket Status]: In Progress
[Ticket Assigned Agent]: Agent 3

{[Ticket Priority] dovrà avere valore verde! mentre gli altri valori dovranno essere bianchi!}

**nota: azzera il buffer e le variabili dopo averlo inviato al client**

-> Se il client sceglie [2]: il client visualizzerà:
Please insert the new ticket status or press [0] to cancel the operation (e torna al menu precedente, non al menu principale):
[1] Open
[2] In Progress
[3] Closed

a questo punto il server riceverà la scelta e sovrascriverà lo stato del ticket ID corrispondente e poi il server restituirà:
✅ [SUCCESS]: Ticket status updated successfully. {Marcato in verde!} e restituisce il ticket aggiornato:
TICKET UPDATED:
[Ticket ID]: ID010120231
[Ticket Title]: Analyze Phishing Mail
[Ticket Description]: CEO has been receiving phishing emails, please analyze them
[Ticket Creation Date]: 2023-01-01
[Ticket Priority]: Critical
[Ticket Status]: Closed
[Ticket Assigned Agent]: Agent 1

{[Ticket Status] dovrà avere valore verde! mentre gli altri valori dovranno essere bianchi!}

**nota: azzera il buffer e le variabili dopo averlo inviato al client**
------------------------------------------------------------------------------------------------------------------------------------
-----------> ** Se pigiato [5], il client vorrà registrare un nuovo utente (però dovrà farlo solo un amministratore (basta eseguire il server con un utente amministratore e non con un utente normale):
Il client visualizzerà:
Please register a new user or press [0] to cancel the operation (e torna al menu principale):
[Username]:
[Password]:

il server riceverà il valore dell'username e password nel buffer con recv() e lo salverà in una variabile. Il server inserirà l'username nel file di testo o json, dovrà restituire al client tramite buffer con send() al client:

✅ [SUCCESS]: User registered successfully. {Marcato in verde!} e torna al menu principale
------------------------------------------------------------------------------------------------------------------------------------
------------------------------------------------------------------------------------------------------------------------------------
-----------> ** Se pigiato [6], il client vorrà uscire:
Il client visualizzerà:
Are you sure you want to exit? (y/n):

Dopo che il client ha scelto, il server restituirà:
-->Se selezionato "y", il server stamperà:
✅ [SUCCESS]: Client [IP_Address] Exiting the application. {Marcato in verde!} 
------------------------------------------------------------------------------------------------------------------------------------
------------------------------------------------------------------------------------------------------------------------------------


4) Il client invia la richiesta al server (tramite numero) in un buffer tramite send()
**nota: pulisci buffer ogni volta che invii una richiesta al server**

5) Il server riceve la richiesta tramite buffer e la legge con recv()
È importante che il server sia sempre in ascolto sul buffer, quindi deve controllare che i byte nel buffer siano > 0
**nota: pulisci buffer ogni volta che ricevi una richiesta dal client**

------------------------------------------------------------------------------------------------------------------------------------
------------------------------------------------------------------------------------------------------------------------------------
6) Il server elabora la richiesta:
-----------> Se il client ha scelto [1], il server leggerà anche l'ID immesso dal client (a parte la scelta del menu) e restituirà tramite buffer con send():
il ticket ID, titolo, descrizione, data di creazione, priorità, stato e agente assegnato, per esempio:
[Ticket ID]: ID010120231 (ID-gg-mmaaaa-numero progressivo)
[Ticket Title]: Malware Detection
[Ticket Description]: Has been detected a malware on the client system
[Ticket Creation Date]: 2023-01-01
[Ticket Priority]: High
[Ticket Status]: Open
[Ticket Assigned Agent]: Agent 1

{[valore] dovrà avere valore verde!}

**nota: questo dovrà essere letto da un file di testo o json, non so quale sia meglio, ma l'importante è che sia persistente e che il server possa leggere i ticket anche dopo un riavvio.**

Se l'ID non esiste, il server restituirà tramite buffer con send():
❌ [INFO]: Ticket with ID [ID] not found. {Marcato in rosso!} 

-----------> Se il client ha scelto [2], il server aggiungerà un nuovo ticket in un file json o txt:
In questo caso il buffer in ascolto del server ricvedrà i seguenti dati:
[Ticket Title]: Malware Detection
[Ticket Description]: Has been detected a malware on the client system
[Ticket Priority]: High

e quindi il server andrà a creare un nuovo ticket con i seguenti dati:
[Ticket ID]: ID010120231 (ID-gg-mmaaaa-numero progressivo)
[Ticket Title]: Malware Detection
[Ticket Description]: Has been detected a malware on the client system
[Ticket Creation Date]: 2023-01-01
[Ticket Priority]: High
[Ticket Status]: Open
[Ticket Assigned Agent]: Unassigned

**nota: il server riceve 3 campi su 7 compilati dal client:**
**- "Ticket ID" (assegnato automaticamente dal server)**
**- "Ticket Title" (input ricevuto dal client)**
**- "Ticket Description" (input ricevuto dal client)**
**- "Ticket Creation Date" (assegnato automaticamente dal server)**
**- "Ticket Priority" (input ricevuto dal client)**
**- "Ticket Status" (assegnato automaticamente dal server)**
**- "Ticket Assigned Agent" (assegnato automaticamente dal server)**

**e andrà a scrivere il ticket in un file json o txt, quindi il ticket deve essere una struttura! in modo che il server possa leggere i ticket anche dopo un riavvio.**

e restituirà tramite buffer con send():
✅ [SUCCESS]: Ticket with ID [ID] created successfully. {Marcato in verde!} e basta 


- Se il client ha scelto [3], il server restituirà il ticket ID, titolo, descrizione, data di creazione, priorità, stato e agente assegnato
- Se il client ha scelto [4], il server restituirà il ticket ID, titolo, descrizione, data di creazione, priorità, stato e agente assegnato
- Se il client ha scelto [5], il server restituirà il messaggio di uscita e chiuderà il client

7) Il server invia la risposta al client tramite send()



