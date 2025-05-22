1) Compila server
gcc server.c -o server

2) Compila client
gcc client.c -o client

//questo perchè hai solo due file, poi quando avrai command.c e command.h dei rispettivi file, dovrai compilare prima quelli e poi linkarli a server e client finali

client.c        // contiene il main()
commands.c      // contiene funzioni chiamate da client.c
commands.h      // dichiarazioni delle funzioni


