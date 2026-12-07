#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#ifdef _WIN32
#ifndef _WIN32_WINNT
    #define _WIN32_WINNT 0x0600
#endif
    #include <winsock2.h>
    #include <ws2tcpip.h>
    typedef int socklen_t;
#else
    #include <sys/types.h>
    #include <sys/socket.h>
    #include <netdb.h>
    #include <unistd.h>
    #define INVALID_SOCKET -1
    #define SOCKET_ERROR -1
    #define closesocket close
    typedef int SOCKET;
#endif

#define BUF_SIZE 1024

static void init_sockets(void) {
#ifdef _WIN32
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        fprintf(stderr, "Errore WSAStartup\n");
        exit(EXIT_FAILURE);
    }
#endif
}

static void cleanup_sockets(void) {
#ifdef _WIN32
    WSACleanup();
#endif
}

static void trim_newline(char *s) {
    size_t len = strlen(s);
    while (len > 0 && (s[len - 1] == '\n' || s[len - 1] == '\r')) {
        s[len - 1] = '\0';
        len--;
    }
}

static int is_upper_vowel(char c) {
    return (c == 'A' || c == 'E' || c == 'I' || c == 'O' || c == 'U');
}

int main(void) {
    char hostname[256];
    char port[32];

    init_sockets();

    printf("Inserisci il nome dell'host del server: ");
    fflush(stdout);
    if (!fgets(hostname, sizeof(hostname), stdin)) {
        cleanup_sockets();
        return EXIT_FAILURE;
    }
    trim_newline(hostname);

    printf("Inserisci il numero di porta: ");
    fflush(stdout);
    if (!fgets(port, sizeof(port), stdin)) {
        cleanup_sockets();
        return EXIT_FAILURE;
    }
    trim_newline(port);

    struct addrinfo hints, *res, *p;
    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_DGRAM;

    int status = getaddrinfo(hostname, port, &hints, &res);
    if (status != 0) {
        fprintf(stderr, "Errore risoluzione host '%s' porta '%s': %s\n",
                hostname, port, gai_strerror(status));
        cleanup_sockets();
        return EXIT_FAILURE;
    }

    SOCKET sockfd = INVALID_SOCKET;
    struct sockaddr_storage server_addr;
    socklen_t server_addr_len = 0;

    for (p = res; p != NULL; p = p->ai_next) {
        sockfd = socket(p->ai_family, p->ai_socktype, p->ai_protocol);
        if (sockfd != INVALID_SOCKET) {
            memcpy(&server_addr, p->ai_addr, p->ai_addrlen);
            server_addr_len = (socklen_t)p->ai_addrlen;
            break;
        }
    }
    freeaddrinfo(res);

    if (sockfd == INVALID_SOCKET) {
        fprintf(stderr, "Impossibile creare il socket UDP\n");
        cleanup_sockets();
        return EXIT_FAILURE;
    }

    /* 1) Messaggio iniziale al server */
    const char *hello = "__HELLO__";
    if (sendto(sockfd, hello, (int)strlen(hello), 0,
               (struct sockaddr *)&server_addr, server_addr_len) < 0) {
        perror("Errore invio messaggio iniziale");
        closesocket(sockfd);
        cleanup_sockets();
        return EXIT_FAILURE;
    }

    /* 4) Ricezione e stampa di "OK" */
    char recv_buf[BUF_SIZE];
    ssize_t nbytes = recvfrom(sockfd, recv_buf, BUF_SIZE - 1, 0, NULL, NULL);
    if (nbytes < 0) {
        perror("Errore ricezione OK");
        closesocket(sockfd);
        cleanup_sockets();
        return EXIT_FAILURE;
    }
    recv_buf[nbytes] = '\0';
    printf("%s\n", recv_buf);
    fflush(stdout);

    /* 5-8) Ciclo invio stringhe alfanumeriche fino a stringa vuota */
    char input[BUF_SIZE];
    while (1) {
        printf("Inserisci una stringa alfanumerica (vuota per uscire): ");
        fflush(stdout);

        if (!fgets(input, sizeof(input), stdin)) {
            break;
        }
        trim_newline(input);

        /* Stringa vuota -> terminazione client */
        if (input[0] == '\0') {
            printf("Stringa vuota inserita. Chiusura client.\n");
            break;
        }

        if (sendto(sockfd, input, (int)strlen(input), 0,
                   (struct sockaddr *)&server_addr, server_addr_len) < 0) {
            perror("Errore sendto");
            break;
        }

        nbytes = recvfrom(sockfd, recv_buf, BUF_SIZE - 1, 0, NULL, NULL);
        if (nbytes < 0) {
            perror("Errore recvfrom");
            break;
        }
        recv_buf[nbytes] = '\0';

        /* 7) Visualizza sullo std output ogni vocale maiuscola ricevuta */
        printf("Vocali maiuscole ricevute: ");
        for (ssize_t i = 0; i < nbytes; i++) {
            if (is_upper_vowel(recv_buf[i])) {
                putchar(recv_buf[i]);
                putchar(' ');
            }
        }
        putchar('\n');
        fflush(stdout);
    }

    closesocket(sockfd);
    cleanup_sockets();
    return EXIT_SUCCESS;
}
