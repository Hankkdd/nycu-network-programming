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
xchg_data(FILE *fp, int sockfd, char *myip)
{
	int			maxfdp1;
	fd_set		rset;
	char		buf[MAXLINE];
	char   		sendline[MAXLINE];
	int		n;
	int c;
	int keys[10000];
	char		*p;
	int			k, i, sum;
	int			cnt = 0;
	FD_ZERO(&rset);
	for ( ; ; ) {
		FD_SET(fileno(fp), &rset); // std
		FD_SET(sockfd, &rset);  // socket
		
		maxfdp1 = max(fileno(fp), sockfd) + 1;
		Select(maxfdp1, &rset, NULL, NULL, NULL);

		if (FD_ISSET(sockfd, &rset)) {	/* socket is readable */
			if ( (n = Read(sockfd, buf, MAXLINE)) == 0) {
				return;
			}
			buf[n] = '\0';
			p = buf;
			while(*p != '\0'){
				if(strncmp(p, "bad", 3) == 0){
					sscanf(p, "bad %d", &k);
					keys[k] = 0;  //bad 3  把 key[3] 設為 0
					printf("(socket) recv: bad %d, the %dth key was cleared.\n", k, k);
				}
				else if (strncmp(p, "stop", 4) == 0){
					sscanf(p, "stop %d", &k);
					sum = 0;
					for(i = 1; i <= k; i++){
						sum += keys[i];
					}
					sprintf(sendline, "end %d %s\n", sum % 256, myip);
					Writen(sockfd, sendline, strlen(sendline));   /* 先送，再印 */
					printf("(socket) recv: stop %d, sent checksum %d & IP addr %s\n",
							k, sum % 256, myip);
				}
				else if (strncmp(p, "ok", 2) == 0)
					printf("(socket) recv: ok, success!\n");
				else if (strncmp(p, "nak", 3) == 0)
					printf("(socket) recv: nak, failed!\n");
				else if (strncmp(p, "ack", 3) == 0)
					;                                    /* ack 已在 main 處理 */
				else {
					p++;
					continue;
				}

				while (*p >= 'a' && *p <= 'z')  p++;     /* 跳過 bad / stop / ok / nak */
				while (*p == ' ')               p++;     /* 跳過空白 */
				while (*p >= '0' && *p <= '9')  p++;  
			}	
			
		}

		if (FD_ISSET(fileno(fp), &rset)) {  /* input is readable */
			c = getchar();
			if ( c == EOF) {
				return;
			}
			sprintf(sendline,"%d\n", c);
			Writen(sockfd, sendline, strlen(sendline));
			cnt++;
			keys[cnt] = c;
			printf("(stdin) send: %d\n", c);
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
	char *myip;
	ssize_t n;

	if (argc != 2)
		err_quit("usage: tcpcli <IPaddress>");

	sockfd = Socket(AF_INET, SOCK_STREAM, 0);

	bzero(&servaddr, sizeof(servaddr));
	servaddr.sin_family = AF_INET;
	servaddr.sin_port = htons(SERV_PORT+1);
	Inet_pton(AF_INET, argv[1], &servaddr.sin_addr);

	Connect(sockfd, (SA *) &servaddr, sizeof(servaddr));   //socklen_t addrlen

	char sendline[MAXLINE], recvline[MAXLINE];
	clilen = sizeof(cliaddr);
	Getsockname(sockfd, (SA *)&cliaddr, &clilen);  // socklen_t *addrlen
	
	
	
	myip = inet_ntoa(cliaddr.sin_addr);
	
	sprintf(sendline,"000000000 %s\n",myip);
	
	Writen(sockfd, sendline, strlen(sendline));
	
	printf("sent: %s", sendline);

	//recv  act
	if ((n = Read(sockfd, recvline, MAXLINE)) == 0)
		err_quit("str_cli: server terminated prematurely");
	recvline[n] = '\0';  //最後補0
	printf("recv: %s\n", recvline);

	set_terminal();
	xchg_data(stdin, sockfd,myip);		/* do it all */

	exit(0);
}
