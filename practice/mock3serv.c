/* mock3serv.c - Assignment 3 模擬練習用 server (port SERV_PORT+2)
 * 編譯: gcc -I../lib -g -O2 -D_REENTRANT -Wall mock3serv.c -o mock3serv ../libunp.a -lpthread
 */
#include	"unp.h"

#define	NQUES	4

static char *hosts[] = { "localhost", "www.nycu.edu.tw", "www.google.com",
						 "people.cs.nycu.edu.tw", "dns.google", NULL };
static char *servs[] = { "ftp", "ssh", "telnet", "smtp", "http", "domain",
						 "pop3", "https", NULL };
static char *addrs[] = { "127.0.0.1", "8.8.8.8", "1.1.1.1", NULL };

static int
count(char **list)
{
	int	n = 0;
	while (list[n] != NULL)
		n++;
	return n;
}

static void
chomp(char *s)
{
	int	len = strlen(s);
	while (len > 0 && (s[len-1] == '\n' || s[len-1] == '\r' || s[len-1] == ' '))
		s[--len] = '\0';
}

/* 出一題: 把題目寫進 ques, 回傳 1 表示成功 */
static int
make_question(char *ques, char *arg, int *type)
{
	struct hostent		*hp;
	struct servent		*sp;
	struct in_addr		in;

	*type = rand() % 3;
	if (*type == 0) {
		strcpy(arg, hosts[rand() % count(hosts)]);
		if (gethostbyname(arg) == NULL)
			return 0;
		sprintf(ques, "host %s", arg);
	} else if (*type == 1) {
		strcpy(arg, servs[rand() % count(servs)]);
		if ( (sp = getservbyname(arg, "tcp")) == NULL)
			return 0;
		sprintf(ques, "serv %s", arg);
	} else {
		strcpy(arg, addrs[rand() % count(addrs)]);
		inet_pton(AF_INET, arg, &in);
		if ( (hp = gethostbyaddr((char *) &in, sizeof(in), AF_INET)) == NULL)
			return 0;
		sprintf(ques, "addr %s", arg);
	}
	return 1;
}

/* 檢查答案, 正確回傳 1, 並把正解寫進 expect */
static int
check(int type, char *arg, char *ans, char *expect)
{
	struct hostent		*hp;
	struct servent		*sp;
	struct in_addr		in;
	char				**pptr, str[INET_ADDRSTRLEN];
	int					ok = 0;

	expect[0] = '\0';
	if (type == 0) {
		if ( (hp = gethostbyname(arg)) == NULL)
			return 0;
		for (pptr = hp->h_addr_list; *pptr != NULL; pptr++) {
			inet_ntop(AF_INET, *pptr, str, sizeof(str));
			if (strcmp(str, ans) == 0)
				ok = 1;
			strcat(expect, str);
			strcat(expect, " ");
		}
		chomp(expect);
		return ok;
	} else if (type == 1) {
		if ( (sp = getservbyname(arg, "tcp")) == NULL)
			return 0;
		sprintf(expect, "%d", ntohs(sp->s_port));
		return strcmp(expect, ans) == 0;
	} else {
		inet_pton(AF_INET, arg, &in);
		if ( (hp = gethostbyaddr((char *) &in, sizeof(in), AF_INET)) == NULL)
			return 0;
		strcpy(expect, hp->h_name);
		return strcmp(expect, ans) == 0;
	}
}

static void
serve(int sockfd)
{
	char	buf[MAXLINE], ques[MAXLINE], arg[MAXLINE], expect[MAXLINE];
	int		i, type;
	ssize_t	n;

	if ( (n = Readline(sockfd, buf, MAXLINE)) == 0) {
		printf("client closed before sending student ID\n");
		return;
	}
	chomp(buf);
	printf("recv: %s\n", buf);

	for (i = 1; i <= NQUES; i++) {
		while (make_question(ques, arg, &type) == 0)
			;
		sleep(1);
		Writen(sockfd, ques, strlen(ques));
		printf("sent: %s\n", ques);

		if ( (n = Readline(sockfd, buf, MAXLINE)) == 0) {
			printf("client closed\n");
			return;
		}
		chomp(buf);
		printf("recv: %s\n", buf);

		if (check(type, arg, buf, expect) == 0) {
			Writen(sockfd, "wrong", 5);
			printf("sent: wrong (expected: %s)\n", expect);
			return;
		}
	}
	sleep(1);
	Writen(sockfd, "ok", 2);
	printf("sent: ok\n");
}

int
main(int argc, char **argv)
{
	int					listenfd, connfd;
	struct sockaddr_in	servaddr, cliaddr;
	socklen_t			clilen;
	const int			on = 1;

	srand(time(NULL));
	Signal(SIGPIPE, SIG_IGN);

	listenfd = Socket(AF_INET, SOCK_STREAM, 0);
	Setsockopt(listenfd, SOL_SOCKET, SO_REUSEADDR, &on, sizeof(on));

	bzero(&servaddr, sizeof(servaddr));
	servaddr.sin_family      = AF_INET;
	servaddr.sin_addr.s_addr = htonl(INADDR_ANY);
	servaddr.sin_port        = htons(SERV_PORT+2);

	Bind(listenfd, (SA *) &servaddr, sizeof(servaddr));
	Listen(listenfd, LISTENQ);
	printf("mock3serv listening on port %d\n", SERV_PORT+2);

	for ( ; ; ) {
		clilen = sizeof(cliaddr);
		connfd = Accept(listenfd, (SA *) &cliaddr, &clilen);
		printf("---- new client %s ----\n", inet_ntoa(cliaddr.sin_addr));
		serve(connfd);
		Close(connfd);
	}
}
