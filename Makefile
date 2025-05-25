PROJECT_DIR = $(abspath .)

#prima tutti i file .c
USER-REGISTRATION-MANAGEMENT_SRC = $(PROJECT_DIR)/server/users-management/user-registration/registration.c
USER-AUTHENTICATION-MANAGEMENT_SRC = $(PROJECT_DIR)/server/users-management/user-authentication/authentication.c
TICKET-MANAGEMENT_SRC = $(PROJECT_DIR)/server/ticket-management/ticket.c
#ovviamente metti server.c e client.c per ultimi (perchè server e client dipendono da quei file)
SERVER_SRC = $(PROJECT_DIR)/server/server.c
SERVER_COMMANDS_SRC = $(PROJECT_DIR)/server/commands.c
CLIENT_SRC = $(PROJECT_DIR)/client/client.c
CLIENT_COMMANDS_SRC = $(PROJECT_DIR)/client/commands.c

# File oggetto
USER-REGISTRATION-MANAGEMENT_OBJ = $(PROJECT_DIR)/server/users-management/user-registration/registration.o
USER-AUTHENTICATION-MANAGEMENT_OBJ = $(PROJECT_DIR)/server/users-management/user-authentication/authentication.o
TICKET-MANAGEMENT_OBJ = $(PROJECT_DIR)/server/ticket-management/ticket.o
SERVER_COMMANDS_OBJ = $(PROJECT_DIR)/server/commands.o
SERVER_OBJ = $(PROJECT_DIR)/server/server.o
CLIENT_COMMANDS_OBJ = $(PROJECT_DIR)/client/commands.o
CLIENT_OBJ = $(PROJECT_DIR)/client/client.o

#ESEGUIBILI FINALI
SERVER_EXECUTABLE = $(PROJECT_DIR)/server/serverExe
CLIENT_EXECUTABLE = $(PROJECT_DIR)/client/clientExe

#variabili di compilazione
CC = gcc
CFLAGS = -Wall

#1)Compilazione dei file oggetto
#crea registation.o
$(USER-REGISTRATION-MANAGEMENT_OBJ): $(USER-REGISTRATION-MANAGEMENT_SRC)
	$(CC) $(CFLAGS) -c $(USER-REGISTRATION-MANAGEMENT_SRC) -o $(USER-REGISTRATION-MANAGEMENT_OBJ)
#crea authentication.o
$(USER-AUTHENTICATION-MANAGEMENT_OBJ): $(USER-AUTHENTICATION-MANAGEMENT_SRC)
	$(CC) $(CFLAGS) -c $(USER-AUTHENTICATION-MANAGEMENT_SRC) -o $(USER-AUTHENTICATION-MANAGEMENT_OBJ)
# crea "ticket.o"
$(TICKET-MANAGEMENT_OBJ): $(TICKET-MANAGEMENT_SRC)
	$(CC) $(CFLAGS) -c $(TICKET-MANAGEMENT_SRC) -o $(TICKET-MANAGEMENT_OBJ)
# crea "server.o"
$(SERVER_OBJ): $(SERVER_SRC)
	$(CC) $(CFLAGS) -c $(SERVER_SRC) -o $(SERVER_OBJ)
# crea "commands.o" di server
$(SERVER_COMMANDS_OBJ): $(SERVER_COMMANDS_SRC)
	$(CC) $(CFLAGS) -c $(SERVER_COMMANDS_SRC) -o $(SERVER_COMMANDS_OBJ)
# crea "client.o"
$(CLIENT_OBJ): $(CLIENT_SRC)
	$(CC) $(CFLAGS) -c $(CLIENT_SRC) -o $(CLIENT_OBJ)
# crea "commands.o" di client
$(CLIENT_COMMANDS_OBJ): $(CLIENT_COMMANDS_SRC)
	$(CC) $(CFLAGS) -c $(CLIENT_COMMANDS_SRC) -o $(CLIENT_COMMANDS_OBJ)

#2)Creazione degli eseguibili
#nella seconda riga ($(CC) ...) prima metti prima i file che dipendono, poi quelli da cui dipendono
$(SERVER_EXECUTABLE): $(SERVER_OBJ) $(SERVER_COMMANDS_OBJ) $(TICKET-MANAGEMENT_OBJ) $(USER-REGISTRATION-MANAGEMENT_OBJ) $(USER-AUTHENTICATION-MANAGEMENT_OBJ)
	$(CC) $(CFLAGS) $(SERVER_OBJ) $(SERVER_COMMANDS_OBJ) $(TICKET-MANAGEMENT_OBJ) $(USER-REGISTRATION-MANAGEMENT_OBJ) $(USER-AUTHENTICATION-MANAGEMENT_OBJ) -o $(SERVER_EXECUTABLE)

$(CLIENT_EXECUTABLE): $(CLIENT_OBJ) $(CLIENT_COMMANDS_OBJ)
	$(CC) $(CFLAGS) $(CLIENT_OBJ) $(CLIENT_COMMANDS_OBJ) -o $(CLIENT_EXECUTABLE)

#3)Pulizia dei file oggetto e degli eseguibili
clean:
	rm -f $(SERVER_OBJ) $(SERVER_COMMANDS_OBJ) $(CLIENT_OBJ) $(CLIENT_COMMANDS_OBJ) $(TICKET-MANAGEMENT_OBJ) $(USER-REGISTRATION-MANAGEMENT_OBJ) $(USER-AUTHENTICATION-MANAGEMENT_OBJ)
	rm -f $(SERVER_EXECUTABLE) $(CLIENT_EXECUTABLE)

# Regola principale
all: $(SERVER_EXECUTABLE) $(CLIENT_EXECUTABLE)
	@echo "Compilazione completata!"
	@echo "Esegui il server con: ./server/serverExe <PORT> oppure con il comando make run-server PORT=<PORT>"
	@echo "Esegui il client con: ./client/clientExe <IP_SERVER> <PORT> oppure con il comando make run-client IP_SERVER=<IP> PORT=<PORT>"

# Esecuzione automatizzata server e client con IP_SERVER e PORT configurabili
PORT ?= 1704
IP_SERVER ?= 127.0.0.1

run-server: $(SERVER_EXECUTABLE)
	./server/serverExe $(PORT)

run-client: $(CLIENT_EXECUTABLE)
	./client/clientExe $(IP_SERVER) $(PORT)

#make run-server          # usa la porta di default 1704
#make run-client          # usa 127.0.0.1 e 1704

# oppure valori personalizzati:
#make run-server PORT=3000
#make run-client IP_SERVER=192.168.1.5 PORT=3000