#include "unp.h"
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <termios.h>

struct termios oldt;

void restore_terminal() {
	tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
}

void set_terminal() {
	struct termios newt;
	tcgetattr(STDIN_FILENO, &oldt);      // 取得原本設定
	newt = oldt;

	newt.c_lflag &= ~(ICANON);           // 關閉 canonical mode
	newt.c_cc[VMIN] = 1;                 // 至少要有一個字元才回傳
	newt.c_cc[VTIME] = 0;                // 不用計時
	tcsetattr(STDIN_FILENO, TCSANOW, &newt);

	atexit(restore_terminal);            // 程式結束時恢復終端機設定
	return;
}	


void
xchg_data(FILE *fp, int sockfd)
{
	
	int					i, maxi, maxfd, listenfd, connfd;
	int					nready, client[FD_SETSIZE];
	ssize_t				n;
	fd_set				rset, allset;
	char				buf[MAXLINE];
	socklen_t			clilen;
	struct sockaddr_in	cliaddr, servaddr;
	char	sendline[MAXLINE];


	listenfd = Socket(AF_INET, SOCK_STREAM, 0);

	bzero(&servaddr, sizeof(servaddr));
	servaddr.sin_family      = AF_INET;
	servaddr.sin_addr.s_addr = htonl(INADDR_ANY);
	servaddr.sin_port        = htons(SERV_PORT);

	Bind(listenfd, (SA *) &servaddr, sizeof(servaddr));

	Listen(listenfd, LISTENQ);

	maxfd = listenfd;			/* initialize */
	maxi = -1;					/* index into client[] array */
	for (i = 0; i < FD_SETSIZE; i++)
		client[i] = -1;			/* -1 indicates available entry */
	FD_ZERO(&allset);
	FD_SET(listenfd, &rset);
	FD_SET(fileno(fp), &rset);
	maxfd = max(fileno(fp), sockfd) + 1;

/* end fig01 */

/* include fig02 */
	for ( ; ; ) {
		rset = allset;		/* structure assignment */
		nready = Select(maxfd+1, &rset, NULL, NULL, NULL);

		if (FD_ISSET(listenfd, &rset)) {	/* new client connection */
			clilen = sizeof(cliaddr);
			connfd = Accept(listenfd, (SA *) &cliaddr, &clilen);
#ifdef	NOTDEF
			printf("new client: %s, port %d\n",
					Inet_ntop(AF_INET, &cliaddr.sin_addr, 4, NULL),
					ntohs(cliaddr.sin_port));
#endif

			for (i = 0; i < FD_SETSIZE; i++)
				if (client[i] < 0) {
					client[i] = connfd;	/* save descriptor */
					break;
				}
			if (i == FD_SETSIZE)
				err_quit("too many clients");

			FD_SET(connfd, &allset);	/* add new descriptor to set */
			if (connfd > maxfd)
				maxfd = connfd;			/* for select */
			if (i > maxi)
				maxi = i;				/* max index in client[] array */

			if (--nready <= 0)
				continue;				/* no more readable descriptors */
		}

		for (i = 0; i <= maxi; i++) {	/* check all clients for data */
			if ( (sockfd = client[i]) < 0)
				continue;
			if (FD_ISSET(sockfd, &rset)) {
				if ( (n = Read(sockfd, buf, MAXLINE)) == 0) {
						/*4connection closed by client */
					Close(sockfd);
					FD_CLR(sockfd, &allset);
					client[i] = -1;
				} else
					Writen(sockfd, buf, n);

				if (--nready <= 0)
					break;				/* no more readable descriptors */
			}

			if (FD_ISSET(fileno(fp), &rset)){
				if (Fgets(sendline, MAXLINE, fp) == NULL)
					return; /* all done */

				Writen(sockfd, sendline, strlen(sendline));
				if (--nready <= 0)
					break;	
			}

		}
	}
}


int
main(int argc, char **argv)
{
	int					sockfd;
	struct sockaddr_in	servaddr;
	struct sockaddr_in cliaddr;
	socklen_t			clilen;
	

	if (argc != 2)
		err_quit("usage: tcpcli <IPaddress>");

	sockfd = Socket(AF_INET, SOCK_STREAM, 0);

	bzero(&servaddr, sizeof(servaddr));
	servaddr.sin_family = AF_INET;
	servaddr.sin_port = htons(SERV_PORT+1);
	Inet_pton(AF_INET, argv[1], &servaddr.sin_addr);

	Connect(sockfd, (SA *) &servaddr, sizeof(servaddr));   //socklen_t addrlen

	char	sendline[MAXLINE], recvline[MAXLINE];
	int sockname;

	clilen = sizeof(cliaddr);
	sockname = getsockname(sockfd, &cliaddr, &clilen);  // socklen_t *addrlen
	printf("%d\n", sockname);
	char clia[10] = inet_ntoa((in_addr)cliaddr);
	sprintf(sendline,"000000000 %s/n",clia);
	Writen(sockfd, sendline, strlen(sendline));
	printf("sent: %s", sendline);

	//recv  act
	if (Readline(sockfd, recvline, MAXLINE) == 0)
		err_quit("str_cli: server terminated prematurely");
	
	printf("recv: %s", recvline);

	set_terminal();
	xchg_data(stdin, sockfd);		/* do it all */

	exit(0);
}
