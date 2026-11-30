#include "unp.h"
/* mock A3 server: hostname without \n; "good\n"+next host sometimes together */
static char *hosts[] = {"www.nycu.edu.tw","www.google.com","localhost","people.cs.nycu.edu.tw"};
static int okip(char *h, char *a){ struct hostent *hp=gethostbyname(h); char s[16]; int i;
 if(!hp) return 0; for(i=0;hp->h_addr_list[i];i++){inet_ntop(AF_INET,hp->h_addr_list[i],s,16); if(!strcmp(s,a)) return 1;} return 0;}
int main(int argc,char**argv){ int l,c,i,n; struct sockaddr_in sa; char buf[MAXLINE],id[MAXLINE],q[MAXLINE]; const int on=1;
 srand(time(NULL)); l=Socket(AF_INET,SOCK_STREAM,0); Setsockopt(l,SOL_SOCKET,SO_REUSEADDR,&on,sizeof(on));
 bzero(&sa,sizeof(sa)); sa.sin_family=AF_INET; sa.sin_addr.s_addr=htonl(INADDR_ANY); sa.sin_port=htons(SERV_PORT+2);
 Bind(l,(SA*)&sa,sizeof(sa)); Listen(l,5);
 for(;;){ c=Accept(l,NULL,NULL); n=Readline(c,id,MAXLINE); id[n]=0; printf("id: %s",id);
  strcpy(q,hosts[rand()%4]); Writen(c,q,strlen(q));
  for(i=0;i<4;i++){ fd_set r; struct timeval tv={1,0}; FD_ZERO(&r); FD_SET(c,&r);
   if(select(c+1,&r,NULL,NULL,&tv)<=0){Writen(c,"time out\n",9); printf("timeout\n"); goto done;}
   n=Read(c,buf,MAXLINE); buf[n]=0; printf("ans %s for %s\n",buf,q);
   if(!okip(q,buf)){Writen(c,"bad\n",4); goto done;}
   if(i==3) break;
   strcpy(q,hosts[rand()%4]);
   if(rand()%2){ char t[MAXLINE]; sprintf(t,"good\n%s",q); Writen(c,t,strlen(t)); }
   else { Writen(c,"good\n",5); usleep(200000); Writen(c,q,strlen(q)); }
  }
  Writen(c,"end\n",4); n=Readline(c,buf,MAXLINE); buf[n]=0;
  Writen(c, strcmp(buf,id)==0 ? "ok\n":"nak\n", 3); printf("final %s",buf);
 done: Close(c); }
}
