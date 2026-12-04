#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <stdint.h>
#include <string.h>
#include <fcntl.h>

#include <sys/socket.h>
#include <arpa/inet.h>
#include <sys/types.h>
#include <sys/epoll.h>
#include <errno.h>

#define HBUF_SIZE 256
#define HBUF_MAX (1 << 14)

typedef struct hbuf{
    uint32_t size;
    uint32_t max_size;
    char buf[];
} hbuf;

typedef struct httpHeader {
    uint32_t key_off;
    uint32_t key_len;
    uint32_t val_off;
    uint32_t val_len;
} httpHeader;

#define MAX_HEADERS 10

typedef struct httpContext {
    uint32_t len;
    char method[10];
    char version[10];
    char uri[256];
    httpHeader header_off[MAX_HEADERS];
    uint16_t header_size;
    size_t content_length;
    hbuf *header;
    hbuf *body;
} httpContext;

typedef struct httpResponse {
    hbuf *response;
} httpResponse;

typedef enum {
    STATE_METHOD,
    STATE_PATH,
    STATE_VERSION,
    STATE_VERSION_LF,
    STATE_HEADER_KEY,
    STATE_HEADER_VAL,
    STATE_HEADER_LF,
    STATE_HEADER_DONE,
    STATE_BODY,
    STATE_DONE,
    STATE_ERROR
} parse_state;

typedef struct eventContext {
    char client_ip[INET_ADDRSTRLEN];
    int client_port;
    parse_state state;
    httpContext *http_ctx;
    httpResponse *http_res;
} eventContext;

typedef enum { SOCK_LISTENER, SOCK_CLIENT } socket_type;

typedef struct connection {
    int fd;
    socket_type type;
    eventContext *ctx;
    char buf[8192];
} connection;

hbuf *hmalloc() {
    hbuf *p = malloc(sizeof(hbuf) + HBUF_SIZE);
    if (p == 0) return NULL;

    p->size = 0;
    p->max_size = HBUF_SIZE;

    return p;
}

hbuf *hrealloc(hbuf *p) {
    size_t max = (size_t)p->max_size * 2;
    if (max > HBUF_MAX) return NULL;

    hbuf *np = realloc(p, sizeof(hbuf) + max);
    if (np == NULL) return NULL;

    np->max_size = max;
    return np;
}

static int hbCheckReallocAndWrite(httpContext *h, char ch) {
    hbuf *hb = h->header;

    /* haeder buf check realloc */
    if (hb->size >= hb->max_size - 1) {
        hbuf *tmp = hrealloc(hb);
        if (tmp == NULL) return -1;
        h->header = hb = tmp;
    }
                
    /* Write header buffer */
    hb->buf[hb->size++] = ch;
    return 0;
}

static size_t parse_uint(const char *p, uint16_t len) {
    size_t val = 0;

    for (uint16_t i = 0; i < len; i++) {
        if (p[i] < '0' || p[i] > '9') break;
        val = val * 10 + (p[i] - '0');
    }

    return val;
}

static size_t find_content_length(httpContext *h) {
    int hd_size = h->header_size;
    hbuf *hd = h->header;
    char *b = hd->buf;

    for (int i = 0; i < hd_size; i++) {
        httpHeader hh = h->header_off[i];

        if (hh.key_len == 14 && 
            strncasecmp(b + hh.key_off, "Content-Length", 14) == 0) {            
            return parse_uint(b + hh.val_off, hh.val_len);
        }
    }
    return 0;
}

void parseHttp(connection *c, ssize_t n) {
    eventContext *ctx = c->ctx;
    httpContext *h = ctx->http_ctx;

    for (int i = 0; i < n; i++) {
        char *ch = c->buf + i;

        switch (c->ctx->state) {
            case STATE_METHOD:
                if (*ch == ' ') {
                    ctx->state = STATE_PATH;
                    h->method[h->len] = '\0';
                    h->len = 0;
                }
                else {
                    if (h->len < sizeof(h->method) - 1) {
                        h->method[h->len++] = *ch;
                    } else {
                        ctx->state = STATE_ERROR;
                        return;
                    }
                }
                break;

            case STATE_PATH:
                if (*ch == ' ') {
                    ctx->state = STATE_VERSION;
                    h->uri[h->len] = '\0';
                    h->len = 0;
                }
                else {
                    if (h->len < sizeof(h->uri) - 1) {
                        h->uri[h->len++] = *ch;
                    } else {
                        ctx->state = STATE_ERROR;
                        return;
                    }
                }
                break;
            
            case STATE_VERSION:
                if (*ch == '\r') {
                    h->version[h->len] = '\0';
                    h->len = 0;
                    ctx->state = STATE_VERSION_LF;
                }
                else {
                    if (h->len < sizeof(h->version) - 1) {
                        h->version[h->len++] = *ch;
                    } else {
                        ctx->state = STATE_ERROR;
                        return;
                    }
                }
                break;

            case STATE_VERSION_LF: {
                if (*ch == '\n') {
                    ctx->state = STATE_HEADER_KEY;

                    /* Write key offset*/
                    uint16_t hd_size = h->header_size;
                    httpHeader *hd_off = &h->header_off[hd_size];

                    hbuf *hb = h->header;
                    hd_off->key_off = hb->size;
                } else {
                    ctx->state = STATE_ERROR;
                    return;
                }
                break;
            }

            case STATE_HEADER_KEY: {
                uint16_t hd_size = h->header_size;
                httpHeader *hd_off = &h->header_off[hd_size];

                /* Change state, write header key length */
                if (*ch == ':') {
                    ctx->state = STATE_HEADER_VAL;

                    hbuf *hb = h->header;
                    hd_off->key_len = hb->size - hd_off->key_off;
                    hd_off->val_off = hb->size;
                } else if (*ch == '\r') {
                    ctx->state = STATE_HEADER_DONE;
                } else {
                /* Write header buf */
                    if (hbCheckReallocAndWrite(h, *ch) < 0) {
                        ctx->state = STATE_ERROR;
                        return;
                    }
                }
                break;
            }

            case STATE_HEADER_LF: {
                if (*ch == '\n') {
                    if (h->header_size >= MAX_HEADERS) {
                        ctx->state = STATE_ERROR;
                        return;
                    }
                    ctx->state = STATE_HEADER_KEY;
                    
                    /* Write key offset*/
                    uint16_t hd_size = h->header_size;
                    httpHeader *hd_off = &h->header_off[hd_size];

                    hbuf *hb = h->header;
                    hd_off->key_off = hb->size;
                } else {
                    ctx->state = STATE_ERROR;
                    return;
                }
                break;
            }

            case STATE_HEADER_VAL: {
                uint16_t hd_size = h->header_size;
                httpHeader *hd_off = &h->header_off[hd_size];

                /* Change state, write header val length */
                if (*ch == '\r') {
                    ctx->state = STATE_HEADER_LF;

                    hbuf *hb = h->header;
                    hd_off->val_len = hb->size - hd_off->val_off;
                    h->header_size++;
                } else {
                /* Write header buf */
                    if (hbCheckReallocAndWrite(h, *ch) < 0) {
                        ctx->state = STATE_ERROR;
                        return;
                    }
                }
                break;
            }

            case STATE_HEADER_DONE: {
                if (*ch == '\n') {
                    h->content_length = find_content_length(h);

                    if (h->content_length == 0) {
                        ctx->state = STATE_DONE;
                    } else {
                        ctx->state = STATE_BODY;
                    }
                } else {
                    ctx->state = STATE_ERROR;
                    return;
                }

                break;
            }
            case STATE_BODY: {
                hbuf *hbd = h->body;
                
                if (hbd->size >= h->content_length) {
                    ctx->state = STATE_DONE;
                    break;
                }

                size_t remaining = h->content_length - hbd->size;
                size_t avail = n - i;
                size_t take = (avail < remaining) ? avail : remaining;

                if (take == 0) break;

                while (hbd->size + take > hbd->max_size) {
                    hbuf *tmp = hrealloc(hbd);
                    if (tmp == NULL) {
                        ctx->state = STATE_ERROR;
                        return;
                    }
                    h->body = hbd = tmp;
                }

                memcpy(hbd->buf + hbd->size, c->buf + i, take);
                hbd->size += take;
                i += take - 1;

                if (hbd->size >= h->content_length) {
                    ctx->state = STATE_DONE;
                }
                break;
            }
            case STATE_DONE:
                break;
        }
    }
}

void freeConn(connection *c) {
    /* Free httpContext */
    httpContext *hctx = c->ctx->http_ctx;

    free(hctx->header);
    free(hctx->body);
    free(hctx);

    /* Free httpResponse*/
    httpResponse *hres = c->ctx->http_res;
    free(hres->response);
    free(hres);
    
    /* Free eventContext */
    free(c->ctx);

    /* Free connection */
    free(c);
}

void releaseConn(int epoll_fd, connection *c) {
    epoll_ctl(epoll_fd, EPOLL_CTL_DEL, c->fd, NULL);
    close(c->fd);
    freeConn(c);
}

void resHttp(connection *c) {
    httpResponse *r = c->ctx->http_res;
    
    char *body = "response\r\n";

    r->response->size = snprintf(r->response->buf, r->response->max_size,
        "HTTP/1.1 200 OK\r\n"
        "Content-Type: text/plain\r\n"
        "Content-Length: %zu\r\n"
        "\r\n"
        "%s",
        strlen(body), body
    );
    
    write(c->fd, r->response->buf, r->response->size);
}

int main (int argc, char *argv[]) {
    /* Socket set */
    int sfd, cfd;
    sfd = socket(AF_INET, SOCK_STREAM, 0);

    int opt = 1;
    setsockopt(sfd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    /* Non blocking */
    fcntl(sfd, F_SETFL, O_NONBLOCK);

    struct sockaddr_in saddr;

    saddr.sin_family = AF_INET;
    saddr.sin_addr.s_addr = htonl(INADDR_ANY);
    saddr.sin_port = htons(8080);

    if (bind(sfd, (struct sockaddr *)&saddr, sizeof(saddr)) < 0) {
        perror("bind failed");
        close(sfd);
        exit(EXIT_FAILURE);
    }
    
    if (listen(sfd, 10) == -1) {
        perror("listen failed");
        exit(EXIT_FAILURE);
    }

    connection server_conn;
    server_conn.fd = sfd;
    server_conn.type = SOCK_LISTENER;
    server_conn.ctx = NULL;

    /* Epoll set */
    int epoll_fd = epoll_create1(0);
    struct epoll_event event, events[10];

    event.events = EPOLLIN;
    event.data.ptr = &server_conn;
    
    epoll_ctl(epoll_fd, EPOLL_CTL_ADD, sfd, &event);

    while (1) {
        int event_cnt = epoll_wait(epoll_fd, events, 10, -1);

        for (int i = 0; i < event_cnt; i++) {
            /* accept socket, register events */
            if (events[i].data.ptr == &server_conn) {
                while (1) {
                    struct sockaddr_in caddr;
                    socklen_t addrlen = sizeof(caddr);

                    int cfd = accept(sfd, (struct sockaddr *)&caddr, &addrlen);

                    if (cfd < 0) {
                        if (errno == EAGAIN || errno == EWOULDBLOCK) break;
                        else break;
                    }

                    fcntl(cfd, F_SETFL, O_NONBLOCK);

                    connection *client_conn = malloc(sizeof(connection));
                    eventContext *client_ctx = malloc(sizeof(eventContext));
                    httpContext *http = malloc(sizeof(httpContext));
                    httpResponse *res = malloc(sizeof(httpResponse));

                    /* Init httpContext */
                    memset(http, 0, sizeof(httpContext));
                    http->header = hmalloc();
                    http->body = hmalloc();

                    /* Init httpResponse */
                    res->response = hmalloc();

                    /* Init eventContext */
                    inet_ntop(AF_INET, &caddr.sin_addr, client_ctx->client_ip, INET_ADDRSTRLEN);
                    client_ctx->client_port = ntohs(caddr.sin_port);
                    client_ctx->state = STATE_METHOD;
                    client_ctx->http_ctx = http;
                    client_ctx->http_res = res;

                    /* Init connection */
                    client_conn->fd = cfd;
                    client_conn->type = SOCK_CLIENT;
                    client_conn->ctx = client_ctx;

                    /* regist event */
                    struct epoll_event cev;
                    cev.events = EPOLLIN;
                    cev.data.ptr = client_conn;

                    epoll_ctl(epoll_fd, EPOLL_CTL_ADD, cfd, &cev);
                }
            }
            else {
            /* process events */
                connection *c = events[i].data.ptr;
                ssize_t len = read(c->fd, c->buf, sizeof(c->buf));

                if (len > 0) {
                    parseHttp(c, len);

                    if (c->ctx->state == STATE_DONE) {
                        resHttp(c);
                        releaseConn(epoll_fd, c);
                    }
                    else if (c->ctx->state == STATE_ERROR) {
                        releaseConn(epoll_fd, c);
                    }
                } else if (len == 0) {
                    releaseConn(epoll_fd, c);
                } else {
                    /* Try again */
                    if (errno == EAGAIN || errno == EWOULDBLOCK) {
                        continue;
                    } else if (errno == EINTR) {
                    /* Interrupted */
                        continue;
                    } else {
                    /* Error */
                        releaseConn(epoll_fd, c);
                    }
                }
            }
        }
    }

    close(sfd);
}