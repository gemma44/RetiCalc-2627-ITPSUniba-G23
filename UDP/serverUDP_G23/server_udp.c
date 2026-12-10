#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#ifdef _WIN32
    #include <winsock2.h>
    #include <ws2tcpip.h>
    typedef int socklen_t;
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

static void maiuscolo_vocali(char *s) {
    for (size_t i = 0; s[i] != '\0'; i++) {
        switch (s[i]) {
            case 'a': s[i] = 'A'; break;
            case 'e': s[i] = 'E'; break;
            case 'i': s[i] = 'I'; break;
            case 'o': s[i] = 'O'; break;
            case 'u': s[i] = 'U'; break;
            default: break;
        }
    }
}

static void chiudi_socket(SOCKET s) {
#ifdef _WIN32
    closesocket(s);
#else
    close(s);
#endif
}

int main(int argc, char *argv[]) {
#ifdef _WIN32
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        fprintf(stderr, "Errore inizializzazione Winsock\n");
        return 1;
    }
#endif

    if (argc < 2) {
        fprintf(stderr, "Uso: %s <porta>\n", argv[0]);
#ifdef _WIN32
        WSACleanup();
#endif
        return 1;
    }

    int porta = atoi(argv[1]);
    if (porta <= 0 || porta > 65535) {
        fprintf(stderr, "Porta non valida\n");
#ifdef _WIN32
        WSACleanup();
#endif
        return 1;
    }

    SOCKET sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (sock == INVALID_SOCKET) {
        fprintf(stderr, "Errore creazione socket\n");
#ifdef _WIN32
        WSACleanup();
#endif
        return 1;
    }

    struct sockaddr_in server_addr, client_addr;
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons((uint16_t)porta);

    if (bind(sock, (struct sockaddr *)&server_addr, sizeof(server_addr)) == SOCKET_ERROR) {
        fprintf(stderr, "Errore bind sulla porta %d\n", porta);
        chiudi_socket(sock);
#ifdef _WIN32
        WSACleanup();
#endif
        return 1;
    }

    printf("Server UDP in ascolto sulla porta %d...\n", porta);
    fflush(stdout);

    int primo_pacchetto_sessione = 1;

    while (1) {
        char buf[BUF_SIZE];
        socklen_t addr_len = sizeof(client_addr);
        memset(buf, 0, sizeof(buf));

        int ricevuti = recvfrom(sock, buf, BUF_SIZE - 1, 0,
                                (struct sockaddr *)&client_addr, &addr_len);
        if (ricevuti < 0) {
            fprintf(stderr, "Errore ricezione pacchetto\n");
            continue;
        }
        buf[ricevuti] = '\0';

        if (ricevuti == 0 || strcmp(buf, "") == 0) {
            primo_pacchetto_sessione = 1;
            continue;
        }

        char host_client[NI_MAXHOST];
        int res_name = getnameinfo((struct sockaddr *)&client_addr, addr_len,
                                  host_client, sizeof(host_client),
                                  NULL, 0, 0);
        if (res_name != 0) {
            inet_ntop(AF_INET, &client_addr.sin_addr, host_client, sizeof(host_client));
        }

        if (primo_pacchetto_sessione) {
            primo_pacchetto_sessione = 0;
            printf("MSG ricevuto dal client con nomehost: %s (%s)\n", host_client, buf);
            fflush(stdout);

            const char *ok_msg = "OK";
            sendto(sock, ok_msg, (int)strlen(ok_msg), 0,
                   (struct sockaddr *)&client_addr, addr_len);
        } else {
            maiuscolo_vocali(buf);
            sendto(sock, buf, (int)strlen(buf), 0,
                   (struct sockaddr *)&client_addr, addr_len);
        }
    }

    chiudi_socket(sock);
#ifdef _WIN32
    WSACleanup();
#endif
    return 0;
}
