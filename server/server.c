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

void handleSigChld(int sig) {
    while (waitpid(-1, NULL, WNOHANG) > 0);
}

int main (int argc, char *argv[]) {
    int serverFd, clientFd;
    int serverLen;
    socklen_t clientLen;
    unsigned short int port;

    struct sockaddr_in serverAddr, clientAddr;
    struct sockaddr *serverAddrPtr = (struct sockaddr *) &serverAddr;
    struct sockaddr *clientAddrPtr = (struct sockaddr *) &clientAddr;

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

    serverFd = socket(AF_INET, SOCK_STREAM, 0);
    if (serverFd < 0) {
        perror("[ERROR]: Socket server creation failed.\n");
        exit(EXIT_FAILURE);
    }
    bzero(serverAddrPtr, serverLen);

    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(port);
    serverAddr.sin_addr.s_addr = htonl(INADDR_ANY);

    if (bind(serverFd, serverAddrPtr, serverLen) == -1) {
        perror("[ERROR]: Binding failed.\n");
        close(serverFd);
        exit(EXIT_FAILURE);
    } else {
        printf("[INFO]: Binding successful.\n");
    }

    if (listen(serverFd, 5) == -1) {
        perror("[ERROR]: Listening failed.\n");
        close(serverFd);
        exit(EXIT_FAILURE);
    } else {
        printf("[INFO]: Listening on port %d...\n", port);
    }

    signal(SIGCHLD, handleSigChld);

    while (1) {
        clientFd = accept(serverFd, clientAddrPtr, &clientLen);
        if (clientFd == -1) {
            perror("[ERROR]: Accept failed, server trying again...\n");
            sleep(2);
            continue;
        } else {
            printf("[INFO]: Connection accepted from %s:%d\n", inet_ntoa(clientAddr.sin_addr), ntohs(clientAddr.sin_port));
        }

        pid_t pid = fork();
        if (pid < 0) {
            perror("[ERROR]: Fork failed.\n");
            close(clientFd);
            continue;
        } else if (pid == 0) {
            close(serverFd);
            
            handleClientCommunications(clientFd);

            close(clientFd);
            exit(EXIT_SUCCESS);
        } else {
            close(clientFd);
        }
    }
}