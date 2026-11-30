#include	"unp.h"




unsigned long test_function(unsigned long a, unsigned long b)
{
    unsigned long x;

    x = a * 2654435761UL + b;
    x ^= x >> 16;
    x *= 2246822519UL;
    x ^= x >> 13;

    return x;
}



void
xchg_data(FILE *fp, int sockfd)
{
	char	sendline[MAXLINE], recvline[MAXLINE];

	sprintf(sendline, "000000000\n");
	Writen(sockfd, sendline, strlen(sendline));
	printf("sent: %s", sendline);

	for(; ;) {

		if (Readline(sockfd, recvline, MAXLINE) == 0)
			err_quit("str_cli: server terminated prematurely");
		
		printf("recv: %s", recvline);

			if(strcmp(recvline, "ok\n") == 0){
			break;
		}
		if (strcmp(recvline, "wrong\n" )== 0){
			break;
		}
		if (strcmp(recvline, "nak\n") == 0){
			continue;
		}
		unsigned long p, q;
		sscanf(recvline, "%lu %lu", &p, &q);
		unsigned long x = test_function(p,q);
		sprintf(sendline, "%lu\n" ,x);
		Writen(sockfd, sendline, strlen(sendline));
		printf("sent: %s", sendline);
	}
}






int
main(int argc, char **argv)
{
	int					sockfd;
	struct sockaddr_in	servaddr;

	if (argc != 2)
		err_quit("usage: tcpcli <IPaddress>");

	sockfd = Socket(AF_INET, SOCK_STREAM, 0);

	bzero(&servaddr, sizeof(servaddr));
	servaddr.sin_family = AF_INET;
	servaddr.sin_port = htons(SERV_PORT);
	Inet_pton(AF_INET, argv[1], &servaddr.sin_addr);

	Connect(sockfd, (SA *) &servaddr, sizeof(servaddr));

	xchg_data(stdin, sockfd);		/* do it all */

	exit(0);
}
