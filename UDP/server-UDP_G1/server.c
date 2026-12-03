#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
typedef SOCKET socket_t;
#define CLOSESOCKET closesocket
#else
#include <sys/types.h>
#include <sys/socket.h>
#include <netdb.h>
#include <unistd.h>
typedef int socket_t;
#define INVALID_SOCKET (-1)
#define SOCKET_ERROR (-1)
#define CLOSESOCKET close
#endif

#define PORT "5001"
#define BUFFER_SIZE 1024

int main() {
#ifdef _WIN32
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        printf("Errore inizializzazione Winsock.\n");
        return 1;
    }
#endif

    socket_t server_socket;
    struct addrinfo hints, *server_info;
    struct sockaddr_storage client;
    socklen_t client_len;
    char buffer[BUFFER_SIZE];
    char host[NI_MAXHOST];
    int ricevuti;

    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_DGRAM;
    hints.ai_flags = AI_PASSIVE;

    if (getaddrinfo(NULL, PORT, &hints, &server_info) != 0) {
        printf("Errore nella configurazione del server.\n");
#ifdef _WIN32
        WSACleanup();
#endif
        return 1;
    }

    server_socket = socket(server_info->ai_family,
                           server_info->ai_socktype,
                           server_info->ai_protocol);

    if (server_socket == INVALID_SOCKET) {
        printf("Errore nella creazione del socket.\n");
        freeaddrinfo(server_info);
#ifdef _WIN32
        WSACleanup();
#endif
        return 1;
    }

    if (bind(server_socket, server_info->ai_addr,
             (int)server_info->ai_addrlen) == SOCKET_ERROR) {
        printf("Errore nel bind.\n");
        CLOSESOCKET(server_socket);
        freeaddrinfo(server_info);
#ifdef _WIN32
        WSACleanup();
#endif
        return 1;
    }

    freeaddrinfo(server_info);

    printf("Server UDP in ascolto sulla porta %s...\n", PORT);

    while (1) {
        client_len = sizeof(client);

        ricevuti = (int)recvfrom(server_socket, buffer, BUFFER_SIZE - 1, 0,
                                 (struct sockaddr *)&client,
                                 &client_len);

        if (ricevuti == SOCKET_ERROR) {
            printf("Errore nella ricezione del pacchetto.\n");
            continue;
        }

        buffer[ricevuti] = '\0';

        /* Risoluzione DNS inversa del client */
        if (getnameinfo((struct sockaddr *)&client, client_len,
                        host, sizeof(host), NULL, 0, 0) != 0) {
            strcpy(host, "host sconosciuto");
        }

        printf("MSG ricevuto dal client con nomehost: %s\n", host);
        printf("Messaggio: %s\n", buffer);

        /* Messaggio iniziale: risposta OK */
        if (strcmp(buffer, "HELLO_UDP_G1") == 0) {
            sendto(server_socket, "OK", 3, 0,
                   (struct sockaddr *)&client, client_len);

            printf("Inviato OK al client.\n");
            continue;
        }

        /* Conversione delle vocali in maiuscolo */
        {
            int i;

            for (i = 0; buffer[i] != '\0'; i++) {
                if (buffer[i] == 'a' || buffer[i] == 'e' ||
                    buffer[i] == 'i' || buffer[i] == 'o' ||
                    buffer[i] == 'u') {
                    buffer[i] = (char)toupper((unsigned char)buffer[i]);
                }
            }
        }

        /* Invio della stringa modificata allo stesso client */
        if (sendto(server_socket, buffer, (int)strlen(buffer) + 1, 0,
                   (struct sockaddr *)&client, client_len) == SOCKET_ERROR) {
            printf("Errore nell'invio della risposta.\n");
        } else {
            printf("Stringa modificata inviata: %s\n", buffer);
        }
    }

    CLOSESOCKET(server_socket);

#ifdef _WIN32
    WSACleanup();
#endif

    return 0;
}

