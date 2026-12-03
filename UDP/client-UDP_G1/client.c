#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
typedef SOCKET socket_t;
typedef int socklen_compat_t;
#define CLOSESOCKET closesocket
#define INIT_SOCKET() WSAStartup(MAKEWORD(2, 2), &wsa)
#define CLEAN_SOCKET() WSACleanup()
#else
#include <sys/types.h>
#include <sys/socket.h>
#include <netdb.h>
#include <unistd.h>
typedef int socket_t;
typedef socklen_t socklen_compat_t;
#define INVALID_SOCKET (-1)
#define SOCKET_ERROR (-1)
#define CLOSESOCKET close
#define INIT_SOCKET() (0)
#define CLEAN_SOCKET() ((void)0)
#endif

#define PORT_DEFAULT "5001"
#define BUFFER_SIZE 1024
#define MESSAGGIO_INIZIALE "HELLO_UDP_G1"

int main() {
#ifdef _WIN32
    WSADATA wsa;
#endif

    socket_t sock;
    struct addrinfo hints, *server_info;
    struct sockaddr_storage mittente;
    socklen_compat_t mittente_len;
    char host[256];
    char porta[16];
    char buffer[BUFFER_SIZE];
    int ricevuti;

    if (INIT_SOCKET() != 0) {
        printf("Errore inizializzazione socket.\n");
        return 1;
    }

    printf("Inserisci il nome dell'host del server: ");
    if (scanf("%255s", host) != 1) {
        CLEAN_SOCKET();
        return 1;
    }

    printf("Inserisci la porta del server: ");
    if (scanf("%15s", porta) != 1) {
        CLEAN_SOCKET();
        return 1;
    }

    while (getchar() != '\n');

    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_DGRAM;

    if (getaddrinfo(host, porta, &hints, &server_info) != 0) {
        printf("Errore nella risoluzione DNS dell'host.\n");
        CLEAN_SOCKET();
        return 1;
    }

    sock = socket(server_info->ai_family,
                  server_info->ai_socktype,
                  server_info->ai_protocol);

    if (sock == INVALID_SOCKET) {
        printf("Errore nella creazione del socket.\n");
        freeaddrinfo(server_info);
        CLEAN_SOCKET();
        return 1;
    }

    printf("\nHost risolto correttamente: %s\n", host);

    /* Invio del messaggio iniziale al server */
    strcpy(buffer, MESSAGGIO_INIZIALE);

    if (sendto(sock, buffer, (int)strlen(buffer) + 1, 0,
               server_info->ai_addr,
               (int)server_info->ai_addrlen) == SOCKET_ERROR) {
        printf("Errore nell'invio del messaggio iniziale.\n");
        CLOSESOCKET(sock);
        freeaddrinfo(server_info);
        CLEAN_SOCKET();
        return 1;
    }

    /* Ricezione della risposta OK */
    mittente_len = sizeof(mittente);

    ricevuti = (int)recvfrom(sock, buffer, BUFFER_SIZE - 1, 0,
                             (struct sockaddr *)&mittente,
                             &mittente_len);

    if (ricevuti <= 0) {
        printf("Errore nella ricezione della risposta.\n");
        CLOSESOCKET(sock);
        freeaddrinfo(server_info);
        CLEAN_SOCKET();
        return 1;
    }

    buffer[ricevuti] = '\0';

    if (strcmp(buffer, "OK") != 0) {
        printf("Risposta del server non valida: %s\n", buffer);
        CLOSESOCKET(sock);
        freeaddrinfo(server_info);
        CLEAN_SOCKET();
        return 1;
    }

    printf("Risposta ricevuta dal server: %s\n", buffer);

    /* Invio delle stringhe inserite dall'utente */
    while (1) {
        printf("\nInserisci una stringa (Invio per terminare): ");

        if (fgets(buffer, BUFFER_SIZE, stdin) == NULL) {
            break;
        }

        buffer[strcspn(buffer, "\r\n")] = '\0';

        /* La stringa vuota termina il client */
        if (strlen(buffer) == 0) {
            printf("Client terminato.\n");
            break;
        }

        if (sendto(sock, buffer, (int)strlen(buffer) + 1, 0,
                   server_info->ai_addr,
                   (int)server_info->ai_addrlen) == SOCKET_ERROR) {
            printf("Errore nell'invio della stringa.\n");
            break;
        }

        mittente_len = sizeof(mittente);

        ricevuti = (int)recvfrom(sock, buffer, BUFFER_SIZE - 1, 0,
                                 (struct sockaddr *)&mittente,
                                 &mittente_len);

        if (ricevuti <= 0) {
            printf("Errore nella ricezione della stringa.\n");
            break;
        }

        buffer[ricevuti] = '\0';

        printf("Stringa modificata dal server: %s\n", buffer);
    }

    CLOSESOCKET(sock);
    freeaddrinfo(server_info);
    CLEAN_SOCKET();

    return 0;
}

