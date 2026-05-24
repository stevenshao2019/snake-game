/* C helper functions called from COBOL — compile together with cobc */
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#include <string.h>

int create_server(int port) {
    int opt = 1;
    int srv = socket(AF_INET, SOCK_STREAM, 0);
    if (srv < 0) return -1;
    setsockopt(srv, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    struct sockaddr_in addr = {0};
    addr.sin_family = AF_INET;
    addr.sin_port   = htons(port);
    addr.sin_addr.s_addr = INADDR_ANY;

    if (bind(srv, (struct sockaddr*)&addr, sizeof(addr)) < 0) { close(srv); return -1; }
    if (listen(srv, 5) < 0) { close(srv); return -1; }
    return srv;
}

int accept_client(int srv) {
    return accept(srv, NULL, NULL);
}

int send_data(int fd, const char *buf, int len) {
    return (int)send(fd, buf, len, 0);
}

int recv_data(int fd, char *buf, int bufsize) {
    return (int)recv(fd, buf, bufsize, 0);
}

void close_socket(int fd) {
    close(fd);
}
