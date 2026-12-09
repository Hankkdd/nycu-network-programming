#include "unp.h"

#define MAXUSER 10

int  connfd[MAXUSER];
char name[MAXUSER][MAXLINE];
int  nuser = 0;

void broadcast(int except, char *msg)
{
    int i;
    for (i = 0; i < MAXUSER; i++)
        if (connfd[i] != -1 && i != except)
            write(connfd[i], msg, strlen(msg));
}

void user_leave(int i)
{
    char msg[MAXLINE + 100];

    write(connfd[i], "Bye!\n", 5);
    Close(connfd[i]);
    connfd[i] = -1;
    nuser--;

    if (nuser >= 2)
        sprintf(msg, "(%s left the room. %d users left)\n", name[i], nuser);
    else if (nuser == 1)
        sprintf(msg, "(%s left the room. You are the last one. Press Ctrl+D to leave or wait for a new user.)\n", name[i]);
    else
        return;
    broadcast(-1, msg);
}

int main(int argc, char **argv)
{
    int                 listenfd, sockfd, maxfd, i, n, opt = 1;
    fd_set              rset;
    socklen_t           clilen;
    struct sockaddr_in  cliaddr, servaddr;
    char                buf[MAXLINE], msg[MAXLINE + 100];

    Signal(SIGPIPE, SIG_IGN);   // 寫給已經 Ctrl+C 的 client 時不要讓 server 被殺掉

    listenfd = Socket(AF_INET, SOCK_STREAM, 0);
    Setsockopt(listenfd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    bzero(&servaddr, sizeof(servaddr));
    servaddr.sin_family      = AF_INET;
    servaddr.sin_addr.s_addr = htonl(INADDR_ANY);
    servaddr.sin_port        = htons(SERV_PORT + 5);
    Bind(listenfd, (SA *) &servaddr, sizeof(servaddr));
    Listen(listenfd, LISTENQ);

    for (i = 0; i < MAXUSER; i++)
        connfd[i] = -1;

    for ( ; ; ) {
        FD_ZERO(&rset);
        maxfd = -1;
        if (nuser < MAXUSER) {      // 滿了就先不 accept，新連線在 backlog 排隊
            FD_SET(listenfd, &rset);
            maxfd = listenfd;
        }
        for (i = 0; i < MAXUSER; i++)
            if (connfd[i] != -1) {
                FD_SET(connfd[i], &rset);
                if (connfd[i] > maxfd) maxfd = connfd[i];
            }

        Select(maxfd + 1, &rset, NULL, NULL, NULL);

        if (nuser < MAXUSER && FD_ISSET(listenfd, &rset)) {
            clilen = sizeof(cliaddr);
            sockfd = Accept(listenfd, (SA *) &cliaddr, &clilen);

            for (i = 0; i < MAXUSER; i++)
                if (connfd[i] == -1) break;

            n = read(sockfd, buf, MAXLINE - 1);   // ID 沒有 '\n'，不能用 Readline
            if (n <= 0) { Close(sockfd); continue; }
            buf[n] = '\0';

            connfd[i] = sockfd;
            strcpy(name[i], buf);
            nuser++;

            sprintf(msg, "You are the #%d user.\n", i + 1);
            Writen(sockfd, msg, strlen(msg));
            sprintf(msg, "You may now type in or wait for other users.\n");
            Writen(sockfd, msg, strlen(msg));

            sprintf(msg, "(#%d user %s enters)\n", i + 1, name[i]);
            broadcast(i, msg);
        }

        for (i = 0; i < MAXUSER; i++) {
            if (connfd[i] == -1 || !FD_ISSET(connfd[i], &rset))
                continue;

            n = read(connfd[i], buf, MAXLINE - 1);
            if (n <= 0) {
                user_leave(i);
            } else {
                buf[n] = '\0';
                sprintf(msg, "(%s) %s", name[i], buf);
                broadcast(i, msg);
            }
        }
    }
}
