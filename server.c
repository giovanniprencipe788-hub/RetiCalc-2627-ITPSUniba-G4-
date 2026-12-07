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

#define DEFAULT_PORT "8080"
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

static int is_vowel_char(char c) {
    char lc = (char)tolower((unsigned char)c);
    return (lc == 'a' || lc == 'e' || lc == 'i' || lc == 'o' || lc == 'u');
}

static void uppercase_vowels(char *str) {
    for (size_t i = 0; str[i] != '\0'; i++) {
        if (is_vowel_char(str[i])) {
            str[i] = (char)toupper((unsigned char)str[i]);
        }
    }
}

int main(int argc, char *argv[]) {
    const char *port = (argc > 1) ? argv[1] : DEFAULT_PORT;

    init_sockets();

    struct addrinfo hints, *res, *p;
    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_UNSPEC;     /* IPv4 o IPv6 */
    hints.ai_socktype = SOCK_DGRAM;  /* UDP */
    hints.ai_flags = AI_PASSIVE;     /* Indirizzo locale (tutte le interfacce) */

    int status = getaddrinfo(NULL, port, &hints, &res);
    if (status != 0) {
        fprintf(stderr, "Errore getaddrinfo: %s\n", gai_strerror(status));
        cleanup_sockets();
        return EXIT_FAILURE;
    }

    SOCKET sockfd = INVALID_SOCKET;
    for (p = res; p != NULL; p = p->ai_next) {
        sockfd = socket(p->ai_family, p->ai_socktype, p->ai_protocol);
        if (sockfd == INVALID_SOCKET) {
            continue;
        }
        if (bind(sockfd, p->ai_addr, (socklen_t)p->ai_addrlen) == 0) {
            break;
        }
        closesocket(sockfd);
        sockfd = INVALID_SOCKET;
    }
    freeaddrinfo(res);

    if (sockfd == INVALID_SOCKET) {
        fprintf(stderr, "Impossibile fare il bind sulla porta %s\n", port);
        cleanup_sockets();
        return EXIT_FAILURE;
    }

    printf("Server UDP in ascolto sulla porta %s...\n", port);
    fflush(stdout);

    while (1) {
        struct sockaddr_storage client_addr;
        socklen_t addr_len = sizeof(client_addr);
        char buf[BUF_SIZE];

        ssize_t nbytes = recvfrom(sockfd, buf, BUF_SIZE - 1, 0,
                                  (struct sockaddr *)&client_addr, &addr_len);
        if (nbytes < 0) {
            perror("Errore recvfrom");
            continue;
        }
        buf[nbytes] = '\0';

        char host[NI_MAXHOST];
        char serv[NI_MAXSERV];
        int gni_status = getnameinfo((struct sockaddr *)&client_addr, addr_len,
                                    host, sizeof(host),
                                    serv, sizeof(serv),
                                    NI_NAMEREQD);
        if (gni_status != 0) {
            /* Fallback all'indirizzo numerico se il reverse DNS non ha un nome */
            getnameinfo((struct sockaddr *)&client_addr, addr_len,
                        host, sizeof(host),
                        serv, sizeof(serv),
                        NI_NUMERICHOST);
        }

        if (strcmp(buf, "__HELLO__") == 0) {
            printf("MSG ricevuto dal client con nomehost: %s\n", host);
            fflush(stdout);

            const char *ok_msg = "OK";
            sendto(sockfd, ok_msg, (int)strlen(ok_msg), 0,
                   (struct sockaddr *)&client_addr, addr_len);
        } else {
            uppercase_vowels(buf);
            sendto(sockfd, buf, (int)strlen(buf), 0,
                   (struct sockaddr *)&client_addr, addr_len);
        }
    }

    closesocket(sockfd);
    cleanup_sockets();
    return EXIT_SUCCESS;
}
