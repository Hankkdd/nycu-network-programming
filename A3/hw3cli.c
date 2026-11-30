#include	"unp.h"

void
str_cli(FILE *fp, int sockfd)
{
	struct hostent *hptr;
	char *myip;
	char recvline[MAXLINE],sendline[MAXLINE];
	char **pptr,  str[INET6_ADDRSTRLEN];
	char *host;   // 用一個指標指向host開頭
	struct sockaddr_in	cliaddr;
	socklen_t		clilen;
	int n;


	for(; ;){
		if ((n = Read(sockfd, recvline, MAXLINE)) == 0)  //READ
			err_quit("str_cli: server terminated prematurely");
		recvline[n] = '\0';
		printf("recv: %s\n",recvline);
		host = recvline;

		if(strncmp(recvline,"good\n",5) == 0){
			if (n > 5){
				host = recvline + 5;
			}
			else{
				continue;  //只有good再一次
			}
		}
		else if(strncmp(recvline,"end\n",4) == 0){
			clilen = sizeof(cliaddr);
			getsockname(sockfd,(SA *) &cliaddr, &clilen);
			myip = inet_ntoa(cliaddr.sin_addr);
			sprintf(sendline, "000000000 %s\n", myip);
			Writen(sockfd, sendline, strlen(sendline));
			printf("recv: %s\n",recvline);
			if ((n = Read(sockfd, recvline, MAXLINE)) == 0)
				err_quit("str_cli: server terminated prematurely");
			recvline[n] = '\0';
			printf("recv: %s\n",recvline);
			

			break;
		}
		else if(strncmp(recvline,"bad\n",4)  == 0 || strncmp(recvline, "time out\n",9) == 0){
			printf("recv: %s\n", recvline);
			break;
		} 
		
		printf("recv: %s\n", host);

		if ( (hptr = gethostbyname(host)) == NULL) {
			err_quit("gethostbyname error for host: %s: %s", host, hstrerror(h_errno));
		}

		pptr = hptr->h_addr_list;
		Inet_ntop(hptr->h_addrtype, *pptr, str, sizeof(str));
		Writen(sockfd, str, strlen(str));
		printf("send: %s\n", str);

	}
}



int
main(int argc, char **argv)
{
	int					sockfd;
	struct sockaddr_in	servaddr;
	struct sockaddr_in	cliaddr;
	char *myip;
	socklen_t		clilen;
	char sendline[MAXLINE];

	if (argc != 2)
		err_quit("usage: tcpcli <IPaddress>");

	sockfd = Socket(AF_INET, SOCK_STREAM, 0);

	bzero(&servaddr, sizeof(servaddr));
	servaddr.sin_family = AF_INET;
	servaddr.sin_port = htons(SERV_PORT+2);
	Inet_pton(AF_INET, argv[1], &servaddr.sin_addr);

	Connect(sockfd, (SA *) &servaddr, sizeof(servaddr));
	clilen = sizeof(cliaddr);
	getsockname(sockfd,(SA *) &cliaddr, &clilen);
	
	myip = inet_ntoa(cliaddr.sin_addr);
	sprintf(sendline, "000000000 %s\n", myip);
	Writen(sockfd, sendline, strlen(sendline));
	printf("send: %s", sendline);

	str_cli(stdin, sockfd);		/* do it all */

	exit(0);
}
