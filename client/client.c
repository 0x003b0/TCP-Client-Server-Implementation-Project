#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include "commands.h"

int main (int argc, char *argv[]) {
    int clientSocketFd;
    socklen_t serverAddrLen;
    unsigned short int port;

    struct sockaddr_in serverAddr;
    struct sockaddr *serverAddrPtr = (struct sockaddr *) &serverAddr;
    serverAddrLen = sizeof(serverAddr);

    if (argc != 3) {
        printf("[INFO]: Usage: %s <IP address> <port>\n", argv[0]);
        return 1;
    } else {
        port = (unsigned short int) atoi(argv[2]);
        if (port < 1024 || port > 65535) {
            printf("[INFO]: Port number must be between 1024 and 65535\n");
            return 1;
        }
    }

    //CREAZIONE SOCKET CLIENT
    if ((clientSocketFd = socket(AF_INET, SOCK_STREAM, 0)) == -1) {
        perror("[ERROR]: Socket client creation failed.");
        return EXIT_FAILURE;
    }
    memset(serverAddrPtr, 0, serverAddrLen); // Inizializza la struttura a zero

    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(port);
    int convertIPStringToBinary = inet_pton(AF_INET, argv[1], &serverAddr.sin_addr); // conversione da stringa a indirizzo IP server (il valore viene immagazzinato in &serverAddr.sin_addr)
    /*
    questo: inet_pton(AF_INET, argv[1], &serverAddr.sin_addr); serve per la conversione da stringa a (binario) indirizzo IP server perché:
    Quando nella terminale faccio: ./client IP_ADDRESS PORT
    il valore argv[1] è una stringa: "127.0.0.1"
    ma il campo serverAddr.sin_addr vuole un numero binario a 32 bit in network byte order, non una stringa [&serverAddr.sin_addr]. (usato in connect() dopo
    che sarebbe serverAddrPtr, vedi secondo argomento della funzione connect).
    */
   //CONTROLLO SULL'INDIRIZZO IP, SE NON E' VALIDO restituisce errore
   if(convertIPStringToBinary != 1) {
       fprintf(stderr, "[ERROR]: Invalid IP address format.\n");
       close(clientSocketFd);
       return EXIT_FAILURE;
   }

    if (connect(clientSocketFd, serverAddrPtr, serverAddrLen) == -1) {
        perror("[ERROR]: Connection to server failed.");
        close(clientSocketFd);
        return EXIT_FAILURE;
    } else {
        printf("[INFO]: Connected to server %s:%d\n", argv[1], port);
        handleClientCommands(clientSocketFd);
        close(clientSocketFd);
        return 0;
    }
}

/*
NOTA: perror() vs fprintf(stderr, ...) 

Nelle SystemCall come:
- socket()
- connect()
si usa perror() per stampare l'errore, perché perror() stampa il messaggio di errore associato all'errno, che viene impostato automaticamente dalle SystemCall in caso di errore.

Nel caso di messaggi di errore personalizzati, come in questo caso, si usa fprintf(stderr, ...) per stampare il messaggio di errore personalizzato.
vedi riga codice
*/