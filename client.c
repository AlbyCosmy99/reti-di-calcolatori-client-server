#include <stdio.h>
#include <sys/socket.h>
#include <errno.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <string.h>
#include <stdlib.h>

int isNumber(char *s);
int number(char* s);

int main(int argc, char* argv[]) {
    int s1;
    struct sockaddr_in server;
    char requestline[100];

    sprintf(requestline,"POST %s HTTP/1.1\r\n", argc >=4 ? argv[3] : "/");
    printf("%s\n",requestline);

    char request[2000];

    if(argc >=2 && !strcmp(argv[1],"keep-alive")){
        sprintf(request,"%sConnection: %s\r\n\r\nbody1\r\n",requestline,argv[1]);
    } else {
        sprintf(request,"%sConnection: close\r\n\r\nbody1\r\n",requestline);
    }

    server.sin_family = AF_INET;
    server.sin_port = htons(3000);
    unsigned char* p = (unsigned char*)&server.sin_addr.s_addr;
    p[0]=172;p[1]=28;p[2]=213;p[3]=52;

    s1 = socket(AF_INET, SOCK_STREAM, 0);
    if(-1 == s1) {
        perror("socket fallita");
        return 1;
    }
    if(-1 == (connect(s1, (struct sockaddr*) &server, sizeof(server)))) {
        perror("connect fallita");
        return 1;
    }
    int times = 1;
    if(argc>=3 && isNumber(argv[2])){
        times = number(argv[2]);
    }
    for(int i = 0; i < times; i++) {
        write(s1,request, strlen(request));
    }

    char response[2000];
    char * header = response;
    char * body;
    int header_trovato = 0;
    int i =0;
    while (0!=read(s1, response+i, 1)) {
        if (i >= 3 && !header_trovato &&
            response[i] == '\n' &&
            response[i - 1] == '\r' &&
            response[i - 2] == '\n' &&
            response[i - 3] == '\r') {
            header[i-2] = 0;
            printf("RESPONSE HEADER: %s\n", header);
            header_trovato = 1;
            body = response+i+1;
        } else if(response[i] == '\n' && response[i-1] == '\r' && header_trovato) {
            response[i-1] = 0;
            printf("REQUEST BODY: %s\n",body[0] ? body : "<body vuoto>");
            memset(response, 0, sizeof(response));
            i = 0;
            header_trovato = 0;
            continue;
        }
        i++;
    }
}

int isNumber(char* s) {
    for(int i = 0; s[i];i++) {
        if(s[i] < '0' || s[i] > '9') {
            return 0;
        }
    }
    return 1;
}

int number(char* s) {
    if(!isNumber(s)) {
        char* error;
        sprintf(error, "%s non e' un numero",s);
        perror(error);
        exit(1);
    }
    int n = 0;
    for(int i = 0;s[i];i++) {
        n = n * 10 + s[i] - '0';
    }
    return n;
}