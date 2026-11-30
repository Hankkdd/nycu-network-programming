/* mock5serv.c - Assignment 5 模擬練習用 TCP server (port SERV_PORT+4)
 * 不是老師的程式, 只用來自我練習 Ch7 socket options。
 *
 * 編譯: gcc -I../lib -g -O2 -D_REENTRANT -Wall mock5serv.c -o mock5serv ../libunp.a -lpthread
 * 執行: ./mock5serv
 *
 * 流程:
 *   1. client 送 "學號 IP RCVBUF\n"           -> server 回 "ok\n" 或 "nak\n"
 *   2. server 送 "timeo 2\n", 接著 3 回合:
 *        ping 回合:   server 送 "ping\n", client 要回 "pong\n"
 *        silent 回合: server 不送任何東西, client 要在約 2 秒後自己送 "timeout\n"
 *   3. server 送 "upload a b c d e\n", client 逐行送回 5 個數字後 shutdown(SHUT_WR)
 *        server 讀到 EOF 才回 "sum S\n"; 1 秒內沒讀到 EOF 就回 "nak: no FIN\n"
 *   4. client 用 SO_LINGER (l_onoff=1, l_linger=0) 關閉, server 檢查有沒有收到 RST
 */
#include	"unp.h"
#include	<sys/time.h>
#include	<netinet/tcp.h>	/* TCP_INFO */

#define	NROUND	3

static double
now(void)
{
	struct timeval	tv;
	gettimeofday(&tv, NULL);
	return tv.tv_sec + tv.tv_usec / 1e6;
}

/* 一次讀一個 byte 的 readline, 搭配 SO_RCVTIMEO; 回傳 -1 且 errno=EAGAIN 表示 timeout */
static ssize_t
getline_fd(int fd, char *buf, size_t max)
{
	size_t	n = 0;
	ssize_t	r;
	char	c;

	while (n < max - 1) {
		r = read(fd, &c, 1);
		if (r < 0) {
			if (errno == EINTR) continue;
			return -1;
		}
		if (r == 0) break;
		buf[n++] = c;
		if (c == '\n') break;
	}
	buf[n] = '\0';
	return n;
}

static void
chomp(char *s)
{
	int	len = strlen(s);
	while (len > 0 && (s[len-1] == '\n' || s[len-1] == '\r'))
		s[--len] = '\0';
}

static void
say(int fd, const char *msg)
{
	Writen(fd, (void *) msg, strlen(msg));
	printf("  sent: %s", msg);
}

static void
handle(int fd)
{
	struct sockaddr_in	peer;
	socklen_t			len = sizeof(peer);
	char				peerip[INET_ADDRSTRLEN], line[MAXLINE], id[64], ip[64], out[MAXLINE];
	int					rcvbuf, i, silent, nums[5], k, sum, got, bad;
	struct timeval		tv;
	double				t0, dt;
	ssize_t				r;

	Getpeername(fd, (SA *) &peer, &len);
	Inet_ntop(AF_INET, &peer.sin_addr, peerip, sizeof(peerip));
	printf("\n=== new client %s:%d ===\n", peerip, ntohs(peer.sin_port));

	tv.tv_sec = 4; tv.tv_usec = 0;		/* server 自己最多等 4 秒 */
	Setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));

	/* ---- 1. 學號 IP RCVBUF ---- */
	if ((r = getline_fd(fd, line, sizeof(line))) <= 0) {
		printf("  FAIL: no first line\n");
		return;
	}
	chomp(line);
	printf("  recv: %s\n", line);
	if (sscanf(line, "%63s %63s %d", id, ip, &rcvbuf) != 3) {
		printf("  FAIL: expected \"ID IP RCVBUF\"\n");
		say(fd, "nak\n");
		return;
	}
	if (strcmp(ip, peerip) != 0) {
		printf("  FAIL: IP mismatch (claimed %s, actual %s)\n", ip, peerip);
		say(fd, "nak\n");
		return;
	}
	if (rcvbuf <= 0) {
		printf("  FAIL: RCVBUF must be a positive number from getsockopt\n");
		say(fd, "nak\n");
		return;
	}
	printf("  client reports SO_RCVBUF = %d\n", rcvbuf);
	say(fd, "ok\n");

	/* ---- 2. timeout rounds ---- */
	say(fd, "timeo 2\n");
	for (i = 0; i < NROUND; i++) {
		silent = rand() % 2;
		if (i == NROUND - 1 && silent == 0)
			silent = 1;				/* 至少一次 silent */
		t0 = now();
		if (silent) {
			printf("  round %d: silent (client should time out)\n", i + 1);
		} else {
			usleep((rand() % 800) * 1000);	/* 0~0.8 秒後才送 */
			say(fd, "ping\n");
		}
		r = getline_fd(fd, line, sizeof(line));
		dt = now() - t0;
		if (r <= 0) {
			printf("  FAIL: round %d no reply within 4 s\n", i + 1);
			say(fd, "nak\n");
			return;
		}
		chomp(line);
		printf("  recv: %s   (after %.2f s)\n", line, dt);
		if (silent) {
			if (strcmp(line, "timeout") != 0) {
				printf("  FAIL: expected \"timeout\"\n");
				say(fd, "nak\n");
				return;
			}
			if (dt < 1.5) {
				printf("  FAIL: timed out too early (%.2f s), SO_RCVTIMEO should be 2 s\n", dt);
				say(fd, "nak\n");
				return;
			}
		} else if (strcmp(line, "pong") != 0) {
			printf("  FAIL: expected \"pong\"\n");
			say(fd, "nak\n");
			return;
		}
	}

	/* ---- 3. upload + half-close ---- */
	sum = 0;
	for (k = 0; k < 5; k++) {
		nums[k] = rand() % 100 + 1;
		sum += nums[k];
	}
	sprintf(out, "upload %d %d %d %d %d\n", nums[0], nums[1], nums[2], nums[3], nums[4]);
	say(fd, out);

	tv.tv_sec = 1; tv.tv_usec = 0;
	Setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
	got = 0; bad = 0;
	for ( ; ; ) {
		r = getline_fd(fd, line, sizeof(line));
		if (r < 0) {
			printf("  FAIL: no FIN within 1 s (did you call shutdown(sockfd, SHUT_WR)?)\n");
			say(fd, "nak: no FIN\n");
			return;
		}
		if (r == 0) {
			printf("  recv: EOF (FIN) -- half-close ok\n");
			break;
		}
		chomp(line);
		printf("  recv: %s\n", line);
		if (got < 5 && atoi(line) != nums[got])
			bad = 1;
		got++;
	}
	if (got != 5 || bad) {
		printf("  FAIL: expected the 5 numbers in order, got %d lines%s\n", got, bad ? " (wrong value)" : "");
		say(fd, "nak\n");
		return;
	}
	sprintf(out, "sum %d\n", sum);
	say(fd, out);

	/* ---- 4. SO_LINGER: RST or FIN? ----
	 * client 已經 shutdown 送過 FIN, 這條連線在 server 端是 CLOSE_WAIT。
	 * 收到 RST 後 kernel 會把連線狀態改成 CLOSE, 並設定 so_error;
	 * 正常 close (沒有 RST) 則維持 CLOSE_WAIT, so_error = 0。 */
	{
		struct tcp_info	ti;
		socklen_t		tl = sizeof(ti);
		int				err = 0;
		socklen_t		el = sizeof(err);

		sleep(1);
		getsockopt(fd, SOL_SOCKET, SO_ERROR, &err, &el);
		getsockopt(fd, IPPROTO_TCP, TCP_INFO, &ti, &tl);
		if (ti.tcpi_state == TCP_CLOSE)
			printf("  PASS: got RST (so_error = %s) -- SO_LINGER l_onoff=1, l_linger=0 works\n",
				   err ? strerror(err) : "0");
		else
			printf("  FAIL: no RST (connection still in normal close). Set SO_LINGER {1, 0} before Close\n");
	}
}

int
main(int argc, char **argv)
{
	int					listenfd, connfd, on = 1;
	struct sockaddr_in	servaddr;

	srand(time(NULL));
	Signal(SIGPIPE, SIG_IGN);

	listenfd = Socket(AF_INET, SOCK_STREAM, 0);
	Setsockopt(listenfd, SOL_SOCKET, SO_REUSEADDR, &on, sizeof(on));
	bzero(&servaddr, sizeof(servaddr));
	servaddr.sin_family      = AF_INET;
	servaddr.sin_addr.s_addr = htonl(INADDR_ANY);
	servaddr.sin_port        = htons(SERV_PORT+4);
	Bind(listenfd, (SA *) &servaddr, sizeof(servaddr));
	Listen(listenfd, LISTENQ);
	printf("mock5serv (TCP) listening on port %d\n", SERV_PORT+4);
	fflush(stdout);

	for ( ; ; ) {
		connfd = Accept(listenfd, NULL, NULL);
		handle(connfd);
		close(connfd);
		fflush(stdout);
	}
}
