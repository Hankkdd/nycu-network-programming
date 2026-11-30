#include	"unp.h"




int
main(int argc, char **argv)
{
	int					listenfd, connfd, sockfd, n, code, i, x, sum, stat;
	pid_t childpid;
	socklen_t			len;
	struct sockaddr_in	myaddr, servaddr,tcpaddr, peeraddr;
	void				sig_chld(int);
	char sendline[MAXLINE], *myip;
	char recvline[MAXLINE + 1];

	//char *clia;

	/* 1. 開 TCP server*/
	listenfd = Socket(AF_INET, SOCK_STREAM, 0);

	bzero(&tcpaddr, sizeof(tcpaddr));
	tcpaddr.sin_family      = AF_INET;
	tcpaddr.sin_addr.s_addr = htonl(INADDR_ANY);
	tcpaddr.sin_port        = htons(SERV_PORT+3);

	Bind(listenfd, (SA *) &tcpaddr, sizeof(servaddr));

	Listen(listenfd, LISTENQ);

	/* 2.開 UDP Socket */
	bzero(&servaddr, sizeof(servaddr));
	servaddr.sin_family = AF_INET;
	servaddr.sin_port = htons(SERV_PORT + 3);
	Inet_pton(AF_INET, argv[1], &servaddr.sin_addr);

	sockfd = Socket(AF_INET, SOCK_DGRAM, 0);
	Connect(sockfd, (SA *)&servaddr, sizeof(servaddr));

	/* 3. 拿自己的 IP, 送 11*/
	len = sizeof(myaddr);
	Getsockname(sockfd,(SA *) &myaddr, &len);
	myip = inet_ntoa(myaddr.sin_addr);

	sprintf(sendline,"11 000000000 %s",myip);  //UDP不加\n
	Write(sockfd, sendline, strlen(sendline));
	printf("sent: %s\n", sendline);
	
	/* 4. 收回復，拿n*/
	n = Read(sockfd, recvline, MAXLINE);
	recvline[n] = '\0';
	printf("recv: %s\n", recvline);

	sscanf(recvline, "%d", &code);

	if(code >= 90)
		err_quit("something wrong! error code: %d", code);
	n = code;
	printf("need to accept %d connections\n", n);


	/* 5. 送 13， 傳我的 TCP port*/
	sprintf(sendline, "13 000000000 %d", SERV_PORT+3);
	Write(sockfd, sendline, strlen(sendline));
	printf("sent: %s\n", sendline);

	/* 6. 接受 n 條連線，每條fork一個child*/
	for(i = 0; i < n; i++){
		connfd = Accept(listenfd, NULL, NULL);
		printf("connection %d accept\n", i);
		fflush(stdout);
		// child
		if (( childpid = Fork()) == 0){
			Close(listenfd);// child 不用listen

			/* 拿老師的 TCP client 地址*/
			len = sizeof(peeraddr);
			Getpeername(connfd, (SA *) &peeraddr, &len);

			/* 收 數字x */
			if((code = Readline(connfd, recvline, MAXLINE)) == 0)
				exit(0);
			recvline[code] = '\0';
			sscanf(recvline, "%d", &x);
			printf("connection %d recv: %d\n",i, x);

			/* 回 "port x"*/
			sprintf(sendline, "%d %d\n", ntohs(peeraddr.sin_port), x);
			Writen(connfd, sendline, strlen(sendline));
			printf("connection %d sent: %s", i, sendline);

			/* 收 ok / nak */
			if((code = Readline(connfd, recvline, MAXLINE)) > 0){
				recvline[code] = '\0';
				printf("connection %d recv: %s", i, recvline);
			}

			exit(x);   //回傳x

		}

		// parent
		Close(connfd);

	}

	/* 7. 等 n 個 child 結束， 把 exit code 加起來*/

	sum = 0;
	for(int i = 0; i < n; i++){
		Waitpid(-1, &stat, 0);
		if(WIFEXITED(stat))
			sum += WEXITSTATUS(stat);
	}
	printf("sum = %d\n", sum);

	/* 8. 收 老師的結果代碼 */
	n = Read(sockfd, recvline, MAXLINE);
	recvline[n] = '\0';
	printf("recv: %s\n", recvline);
	if(strcmp(recvline, "12") != 0)
		err_quit("something wrong! error code: %s", recvline);
	printf("ok, procedd \n");

	/* 9. 送 15 */
	sprintf(sendline, "15 000000000 %d", sum); //UDP
	Write(sockfd, sendline, strlen(sendline));
	printf("sent: %s\n", sendline);

	/* 10. 收最後結果 */
	n = Read(sockfd, recvline, MAXLINE);
	recvline[n] = '\0';
	printf("recv: %s\n", recvline);
	if(strcmp(recvline, "12") == 0)
		printf("ok. \n");
	else
		printf("error code: %s\n", recvline);
	
	exit(0);

}
