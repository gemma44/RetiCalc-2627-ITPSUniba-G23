#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
    #include <winsock2.h>
    #include <ws2tcpip.h>
#else
    #include <sys/types.h>
    #include <sys/socket.h>
    #include <netinet/in.h>
    #include <arpa/inet.h>
    #include <netdb.h>
    #include <unistd.h>
    #define INVALID_SOCKET -1
    #define SOCKET_ERROR -1
    typedef int SOCKET;
#endif

#define BUF_SIZE 1024

static void trim_newline(char *s) {
    size_t len = strlen(s);
    while (len > 0 && (s[len - 1] == '\n' || s[len - 1] == '\r')) {
        s[len - 1] = '\0';
        len--;
    }
}

static void chiudi_socket(SOCKET s) {
#ifdef _WIN32
    closesocket(s);
#else
    close(s);
#endif
}

int main(void) {
#ifdef _WIN32
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        fprintf(stderr, "Errore inizializzazione Winsock\n");
        return 1;
    }
#endif

    char host[256];
    char porta_str[64];

    printf("Inserisci il nome dell'host del server: ");
    fflush(stdout);
    if (fgets(host, sizeof(host), stdin) == NULL) {
        fprintf(stderr, "Errore lettura host\n");
#ifdef _WIN32
        WSACleanup();
#endif
        return 1;
    }
    trim_newline(host);

    printf("Inserisci il numero di porta del server: ");
    fflush(stdout);
    if (fgets(porta_str, sizeof(porta_str), stdin) == NULL) {
        fprintf(stderr, "Errore lettura porta\n");
#ifdef _WIN32
        WSACleanup();
#endif
        return 1;
    }
    trim_newline(porta_str);

    int porta = atoi(porta_str);
    if (porta <= 0 || porta > 65535) {
        fprintf(stderr, "Numero di porta non valido\n");
#ifdef _WIN32
        WSACleanup();
#endif
        return 1;
    }

    struct addrinfo hints, *res = NULL;
    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_DGRAM;

    int err = getaddrinfo(host, porta_str, &hints, &res);
    if (err != 0 || res == NULL) {
        fprintf(stderr, "Risoluzione host fallita per '%s'\n", host);
#ifdef _WIN32
        WSACleanup();
#endif
        return 1;
    }

    SOCKET sock = socket(res->ai_family, res->ai_socktype, res->ai_protocol);
    if (sock == INVALID_SOCKET) {
        fprintf(stderr, "Errore creazione socket\n");
        freeaddrinfo(res);
#ifdef _WIN32
        WSACleanup();
#endif
        return 1;
    }

    const char *msg_iniziale = "Ciao server UDP";
    sendto(sock, msg_iniziale, (int)strlen(msg_iniziale), 0,
           res->ai_addr, (int)res->ai_addrlen);

    char buf[BUF_SIZE];
    memset(buf, 0, sizeof(buf));
    int n = recvfrom(sock, buf, BUF_SIZE - 1, 0, NULL, NULL);
    if (n > 0) {
        buf[n] = '\0';
        printf("%s\n", buf);
        fflush(stdout);
    }

    while (1) {
        char riga[BUF_SIZE];
        printf("Inserisci una stringa alfanumerica (vuota per uscire): ");
        fflush(stdout);

        if (fgets(riga, sizeof(riga), stdin) == NULL) {
            riga[0] = '\0';
        } else {
            trim_newline(riga);
        }

        sendto(sock, riga, (int)strlen(riga), 0,
               res->ai_addr, (int)res->ai_addrlen);

        if (strlen(riga) == 0) {
            break;
        }

        memset(buf, 0, sizeof(buf));
        n = recvfrom(sock, buf, BUF_SIZE - 1, 0, NULL, NULL);
        if (n > 0) {
            buf[n] = '\0';
            for (int i = 0; buf[i] != '\0'; i++) {
                char c = buf[i];
                if (c == 'A' || c == 'E' || c == 'I' || c == 'O' || c == 'U') {
                    putchar(c);
                }
            }
            putchar('\n');
            fflush(stdout);
        }
    }

    freeaddrinfo(res);
    chiudi_socket(sock);
#ifdef _WIN32
    WSACleanup();
#endif
    return 0;
}
