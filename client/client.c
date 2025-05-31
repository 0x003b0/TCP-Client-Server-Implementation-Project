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

    if ((clientSocketFd = socket(AF_INET, SOCK_STREAM, 0)) == -1) {
        perror("[ERROR]: Socket client creation failed.");
        return EXIT_FAILURE;
    }
    memset(serverAddrPtr, 0, serverAddrLen);

    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(port);
    int convertIPStringToBinary = inet_pton(AF_INET, argv[1], &serverAddr.sin_addr);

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