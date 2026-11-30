/* mock4serv.c - Assignment 4 模擬練習用 UDP server (port SERV_PORT+3)
 *
 * 編譯: gcc -I../lib -g -O2 -D_REENTRANT -Wall mock4serv.c -o mock4serv ../libunp.a -lpthread
 *
 * 模擬的狀況:
 *   1. 約 30% 的 client datagram 會被「丟掉」(server 收到但假裝沒收到)
 *   2. 約 20% 的 server 回覆會被「丟掉」(server 處理了但沒送出回覆)
 *   (加上 -noip 參數執行時, 不檢查 client 送來的 IP, 給沒有 connect 的版本練習用)
 *   3. 約 30% 的機率, 在真正的回覆之前, 先從「另一個 port」送一個假的題目給 client
 */
#include	"unp.h"

#define	NQUES		3
#define	DROP_REQ	30		/* % */
#define	DROP_REPLY	20		/* % */
#define	FAKE		30		/* % */

static int		udpfd, fakefd;
static int		round_no, a, b;
static char		lastreq[MAXLINE], lastreply[MAXLINE];
static struct sockaddr_in	lastcli;	/* 上一筆是哪個 client (IP+port) 送的 */
static int		noipcheck;	/* ./mock4serv -noip : 不檢查 client 宣稱的 IP */

static void
chomp(char *s)
{
	int	len = strlen(s);
	while (len > 0 && (s[len-1] == '\n' || s[len-1] == '\r' || s[len-1] == ' '))
		s[--len] = '\0';
}

/* 送出回覆 (可能被丟掉, 也可能先送一個假的) */
static void
reply(char *msg, SA *cliaddr, socklen_t len)
{
	char	fake[MAXLINE];

	strcpy(lastreply, msg);

	if (rand() % 100 < FAKE) {
		sprintf(fake, "%d %d", rand() % 100, rand() % 100);
		Sendto(fakefd, fake, strlen(fake), 0, cliaddr, len);
		printf("        (fake datagram from another port: %s)\n", fake);
	}
	if (rand() % 100 < DROP_REPLY) {
		printf("sent: %s   <-- LOST (simulated)\n", msg);
		return;
	}
	Sendto(udpfd, msg, strlen(msg), 0, cliaddr, len);
	printf("sent: %s\n", msg);
}

static void
new_question(char *buf)
{
	a = rand() % 1000 + 1;
	b = rand() % 1000 + 1;
	sprintf(buf, "%d %d", a, b);
}

int
main(int argc, char **argv)
{
	struct sockaddr_in	servaddr, cliaddr;
	socklen_t			len;
	char				mesg[MAXLINE], out[MAXLINE], id[MAXLINE], ip[MAXLINE];
	char				srcip[INET_ADDRSTRLEN];
	ssize_t				n;
	long				ans;

	srand(time(NULL));
	noipcheck = (argc > 1 && strcmp(argv[1], "-noip") == 0);

	udpfd = Socket(AF_INET, SOCK_DGRAM, 0);
	bzero(&servaddr, sizeof(servaddr));
	servaddr.sin_family      = AF_INET;
	servaddr.sin_addr.s_addr = htonl(INADDR_ANY);
	servaddr.sin_port        = htons(SERV_PORT+3);
	Bind(udpfd, (SA *) &servaddr, sizeof(servaddr));

	fakefd = Socket(AF_INET, SOCK_DGRAM, 0);	/* 另一個 port, 用來送假的 datagram */

	printf("mock4serv (UDP) listening on port %d%s\n", SERV_PORT+3, noipcheck ? "  (IP check off)" : "");

	for ( ; ; ) {
		len = sizeof(cliaddr);
		n = Recvfrom(udpfd, mesg, MAXLINE, 0, (SA *) &cliaddr, &len);
		mesg[n] = '\0';
		chomp(mesg);
		Inet_ntop(AF_INET, &cliaddr.sin_addr, srcip, sizeof(srcip));

		if (rand() % 100 < DROP_REQ) {
			printf("recv: %s   <-- LOST (simulated)\n", mesg);
			continue;
		}
		printf("recv: %s   (from %s:%d)\n", mesg, srcip, ntohs(cliaddr.sin_port));

		/* client 重送了上一筆: 代表上次的回覆遺失了, 重送上次的回覆 */
		if (strcmp(mesg, lastreq) == 0 && lastreply[0] != '\0' &&
			cliaddr.sin_port == lastcli.sin_port &&
			cliaddr.sin_addr.s_addr == lastcli.sin_addr.s_addr) {
			printf("        (duplicate request, resend last reply)\n");
			reply(lastreply, (SA *) &cliaddr, len);
			continue;
		}
		strcpy(lastreq, mesg);
		lastcli = cliaddr;

		/* 第一筆: 學號 + IP */
		if (sscanf(mesg, "%s %s", id, ip) == 2 && strchr(ip, '.') != NULL) {
			if (!noipcheck && strcmp(ip, srcip) != 0) {
				printf("        IP mismatch: claimed %s, actual %s\n", ip, srcip);
				reply("nak", (SA *) &cliaddr, len);
				lastreq[0] = '\0';
				continue;
			}
			round_no = 1;
			new_question(out);
			reply(out, (SA *) &cliaddr, len);
			continue;
		}

		/* 答案 */
		if (round_no == 0) {
			reply("nak", (SA *) &cliaddr, len);
			continue;
		}
		ans = atol(mesg);
		if (ans != a + b) {
			printf("        wrong answer, expected %d\n", a + b);
			reply("wrong", (SA *) &cliaddr, len);
			round_no = 0;
			continue;
		}
		if (round_no == NQUES) {
			reply("ok", (SA *) &cliaddr, len);
			round_no = 0;
			continue;
		}
		round_no++;
		new_question(out);
		reply(out, (SA *) &cliaddr, len);
	}
}
