#include <stdio.h>
#include <sys/socket.h>
#include <errno.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <string.h>
#include <stdlib.h>

void handle_response(int s, char* response,char* url);

int main(int argc, char* argv[]) {
    int s1;
    int s2;
    struct sockaddr_in server;
    struct sockaddr_in client;
    char* response = "HTTP/1.1 200 OK\r\n\r\n\r\n";

    client.sin_family = AF_INET;
    server.sin_family = AF_INET;
    server.sin_port = htons(3000);
    unsigned char* p = (unsigned char*)&server.sin_addr.s_addr;
    p[0]=0;p[1]=0;p[2]=0;p[3]=0;

    if(-1 == (s1 = socket(AF_INET, SOCK_STREAM,0))) {
        perror("socket fallita");
        return 1;
    }

    if(-1 == bind(s1,(struct sockaddr*)&server, sizeof(server))) {
        perror("bind fallita.");
        return 1;
    }

    if(-1 == listen(s1,5)) {
        perror("listen fallita");
        return 1;
    }

    int len = sizeof(client);

    while(1) {
        if(-1 == (s2 = accept(s1,(struct sockaddr*)&client,&len))) {
            perror("accept fallita.");
            return 1;
        }
        printf("client socket: %d\n", s2);

        char request[5000];

        int i = 0;
        int header_trovato = 0;
        char * header;
        char * body;
        char * method;
        char * url;

        while(0 != read(s2,request+i,1)) {
            if(request[i] == '\n' && request[i-1]=='\r' && request[i-2] == '\n' && request[i-3] == '\r'){
                header = request;
                request[i-2] = 0;
                body = request+i+1;
                header_trovato = 1;

                char * requestline = request;

                int j;
                for(j = 0; request[j] != '\n' && request[j-1]!='\r';j++);
                request[j-1] = 0;

                header = request+j+1;
                printf("REQUESTLINE: %s\n",requestline);
                printf("HEADER: %s\n",header);

                method = requestline;
                for(j = 0; requestline[j] != ' ';j++);
                requestline[j++] = 0;
                url = requestline+j;
                for(;requestline[j] != ' ';j++);
                requestline[j] = 0;
                printf("METHOD: %s\n",method);
                printf("URL: %s\n",url);
            }
            else if(request[i] == '\n' && request[i-1]=='\r' && header_trovato){
                request[i-1] = 0;
                printf("BODY: %s\n", body);
                header_trovato = 0;
                if(argc >= 2 && !strcmp(argv[1],"confirm")) {
                    char confirm[100];
                    printf("Do you allow the server to send the response? Y/n: ");
                    scanf("%s",confirm);
                    if(!strcmp(confirm,"Y") || !strcmp(confirm,"y")) {
                        handle_response(s2,response,url);
                    }
                } else {
                    printf("INVIO RESPONSE AL CLIENT\n");
                    handle_response(s2,response,url);
                }

                if(strstr(header,"Connection: close")) {
                    printf("---close trovato: connessione con il client terminata---\n");
                    close(s2);
                    break;
                }
                memset(request,0,sizeof(request));
                i = 0;
                continue;
            }
            i++;
        }
    }
}

struct header {
    char* n;
    char* v;
} headers[100];

void handle_response(int s, char* response,char* url) {
    if(!strncmp(url,"gateway/",8)) {
        printf("il client vuole usare gateway\n");
        char * executable = url+8;
        char script[100];
        char * response404;
        int systemcode;
        FILE* output;
        char ch;
        sprintf(script,"./%s > output",executable);
        printf("script: %s\n",script);
        systemcode = system(script);
        printf("systemcode%d\n",systemcode);
        if(systemcode == -1) {
            response404 = "HTTP/1.1 500 INTERNAL SERVER ERROR \r\n\r\n\r\nla chiamata a system non è andata a buon fine.\r\n";
            write(s,response404,strlen(response404));
        }
        else if(WEXITSTATUS(systemcode)!=0) {
            response404 = "HTTP/1.1 500 INTERNAL SERVER ERROR \r\n\r\n\r\nIl file e' stato eseguito ma ha restituito un codice diverso da zero.\r\n";
            write(s,response404, strlen(response404));
        }
        else {
            printf("file %s eseguito con successo. Leggo file output.\n",executable);
            if(NULL == (output = fopen("output","rt"))) {
                perror("file output non trovato");
                response404 = "HTTP/1.1 500 INTERNAL SERVER ERROR \r\n\r\n\r\nfile output non trovato.\r\n";
                write(s,response404, strlen(response404));
                exit(1);
            };
            write(s, response,strlen(response));
            while(EOF!=(ch = fgetc(output))) {
                write(s,&ch,1);
            }
            char rn[2] = "\r\n";
            write(s,rn,2);
        }
    } else {
        write(s, response,strlen(response));
        char rn[2] = "\r\n";
        write(s,rn,2);
    }
}