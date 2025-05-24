#include "commands.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <signal.h>

//per processi zombie 
void handleSigChld(int sig) {
    while (waitpid(-1, NULL, WNOHANG) > 0);
}

int main (int argc, char *argv[]) {
    int serverFd, clientFd;
    int serverLen;
    socklen_t clientLen;
    unsigned short int port;

    struct sockaddr_in serverAddr, clientAddr; //specifico per IPv4
    struct sockaddr *serverAddrPtr = (struct sockaddr *) &serverAddr;
    struct sockaddr *clientAddrPtr = (struct sockaddr *) &clientAddr;

    //dimensione in byte delle due strutture 
    serverLen = sizeof(serverAddr);
    clientLen = sizeof(clientAddr);

    if (argc != 2) {
        printf("[INFO] Usage: %s <port>\n", argv[0]);
        return 1;
    }
    port = atoi(argv[1]);
    if (port < 1024 || port > 65535) {
        printf("[ERROR]: Port number must be between 1024 and 65535\n");
        return 1;
    } else {
        printf("[INFO]: The port number is valid, creation of a server socket in progress...\n");
    }

    //CREAZIONE SOCKET
    /*AF_INET = IPv4, SOCK_STREAM = TCP, 0 = protocollo di default*/
    serverFd = socket(AF_INET, SOCK_STREAM, 0);
    if (serverFd < 0) {
        perror("[ERROR]: Socket server creation failed.\n");
        exit(EXIT_FAILURE);
    }
    bzero(serverAddrPtr, serverLen); //azzera struttura serverAddr riempiendola di zeri per evitare valori spazzatura

    serverAddr.sin_family = AF_INET; //IPv4
    serverAddr.sin_port = htons(port); //conversione in network byte order
    serverAddr.sin_addr.s_addr = htonl(INADDR_ANY); //INADDR_ANY = accetta connessioni da qualsiasi indirizzo IP (da tutte le interfacce di rete disponibili.)

    //BINDING
    /*Associa la socket al numero di porta e all’indirizzo IP locale.*/
    if (bind(serverFd, serverAddrPtr, serverLen) == -1) {
        perror("[ERROR]: Binding failed.\n");
        close(serverFd);
        exit(EXIT_FAILURE);
    } else {
        printf("[INFO]: Binding successful.\n");
    }

    //LISTENING
    /*Il server inizia ad ascoltare le connessioni in entrata. 
    La coda di connessione è limitata a 5 richieste.*/
    if (listen(serverFd, 5) == -1) {
        perror("[ERROR]: Listening failed.\n");
        close(serverFd);
        exit(EXIT_FAILURE);
    } else {
        printf("[INFO]: Listening on port %d...\n", port);
    }

    signal(SIGCHLD, handleSigChld); //Collega il segnale SIGCHLD alla funzione handleSigChld, così da pulire i figli morti (evita zombie).

    // ACCETTA CONNESSIONI ENTRANTI (ciclo infinito)
    /*Il server accetta una connessione in entrata e crea un 
    nuovo socket per comunicare con il client.
    Il socket clientFd è utilizzato per la comunicazione con il client.*/

    while (1) {
        // Accetta una connessione in entrata
        clientFd = accept(serverFd, clientAddrPtr, &clientLen);
        if (clientFd == -1) {
            perror("[ERROR]: Accept failed, server trying again...\n");
            sleep(2); // Attendi 2 secondi prima di riprovare
            continue; // Continua il ciclo per accettare nuove connessioni
        } else {
            printf("[INFO]: Connection accepted from %s:%d\n", inet_ntoa(clientAddr.sin_addr), ntohs(clientAddr.sin_port));
        }

        // Creazione di un processo figlio per gestire la connessione
        pid_t pid = fork();
        if (pid < 0) {
            perror("[ERROR]: Fork failed.\n");
            close(clientFd);
            continue;
        } else if (pid == 0) { // Processo figlio
            close(serverFd); // Il processo figlio non ha bisogno del socket del server
            
            //CODICE PER GESTIRE LA COMUNICAZIONE CON IL CLIENT
            handleClientCommunications(clientFd);
            

            /* char messageToClient[] = "Hello from Server!\n";
            write(clientFd, messageToClient, sizeof(messageToClient)); // Invia un messaggio al client scrivendoli nel buffer
            printf("[SUCCESS]: Message sent to client: %s", messageToClient);
            */

            close(clientFd); // Chiudi il socket del client quando hai finito
            exit(EXIT_SUCCESS); // Termina il processo figlio
        } else { // Processo padre
            close(clientFd); // Il processo padre non ha bisogno del socket del client
        }
    }
}