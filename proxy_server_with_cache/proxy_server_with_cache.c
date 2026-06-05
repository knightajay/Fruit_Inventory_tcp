#include "proxy_parse.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <pthread.h>
#include <semaphore.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>

#include <arpa/inet.h>
#include <netdb.h>
#include <fcntl.h>
#include <errno.h>

#define MAX_BYTES 10*(1<<10) // 4096
#define MAX_CLIENT 10


typedef struct cache_element cache_element;


struct cache_element
{
	char *data ;
	int len;
	char *url;
	time_t lru_time_track;
	cache_element *next;
};

cache_element *find(char *url);
int add_cache_element(char *data ,int size , char *url);
void remove_cache_element();
int port_number =8080;
int proxy_socketid;
pthread_t tid[MAX_CLIENT];

sem_t semaphore; // it's a decimal semaphore
pthread_mutex_t lock ; // binary thread

cache_element* head;
int cache_size;

int connectRemoteServer(char *host_addr ,int port_number){

int remoteSocket=socket(AF_INET,SOCK_STREAM ,0);
if(remoteSocket<0){
Printf("ERROR IN CREATING YOUR SOCKT\N");
return -1;
}
struct hosten* host=gethostbyname(host_addr);
if(host==NULL){

	fprintf(stdrr ,"NO SUCH HOST EXIST\n");
	return -1;
}

struct sockaddr_in server_addr;
bzero((char*)&server_addr ,sizeof(server_addr)); 
server_addr.sin_family=AF_INET;
server_addr.sin_port=htons(port_num);
bcopy((char*)&host->h_addr ,(char*)&server_addr.sin_addr.s_addr,host->h_length);
//1:18:19
}


int handle_request(int clientSocketId ,ParseRequest *request ,char* tempReq ){
	char *buf =(char *)malloc(sizeof(char)*MAX_BYTES);
	strcpy(buf,"GET");
	strcat(buf ,request->path);
	strcat(buf  ," ");
	strcat(buf ,request->version);
	strcat(buf , "\r\n");
	size_t len=strlen(buf);
	if (ParsedHeader_set(request ,"Connection" ,"Close")<0){
	printf("set header key is not working\n");

			}

	if(ParsedHeader_get(request,"Host")==NULL){
		if(ParsedHeader_set(request ,"Host" ,request->host)<0){
			printf("set host header key is not working \n");

		}

	}
	if(ParsedRequest_unparse_headers(request ,buf+len , (size_t)MAX_BYTES-len)<0){

	printf("unparse failed");

	}
	int server_port=80;
	if(request->port !=NULL){

		server_port=atoi(requst->port);
		}
	int remoteSocketId =connectRemoteServer(request->host ,server_port);


}


void *thread_fn(void *socketNew){

	sem_wait(&semaphore);
	int p;
	sem_getvalue(&semaphore ,p);
	printf("semaphore value is :%d \n" ,p);
	int *t=(int*) socketNew ;
	int socket =*t;
	int bytes_send_client , len ;

	char *buffer =(char*)calloc(MAX_BYTES ,sizeof(char));
	bzero(buffer , MAX_BYTES);
	bytes_send_client =recv(socket , buffer ,MAX_BYTES ,0);

	while (bytes_send_client >0){
		len=strlen(buffer);
		if(strstr(buffer, "\r\n\r\n" )=NULL){
			bytes_send_client =recv(socket ,buffer+len , MAX_BYTES-len ,0);
		}
		else{
			break ;

		}



	}


	char *tempReq = (char *)malloc(strlen(buffer)*sizeof(char)+1);
	for(int i=0 ;i<strlen(buffer) ;i++){
		tempReq[i]=buffer[i] ;

	}

	struct cache_element *temp =find(tmepReq);

	if(temp!=NULL){

		int size =temp->len/sizeof(char);
		int pos =0;
		char response[MAX_BYTES];
		while(pos <size ){
			bzero(response , MAX_BYTES);
			for(int i=0 ;i<MAX_BYTES ;i++){
				response[i] =temp->data[i] ;
				pos++;
			}
			send(socket response ,MAX_BYTES ,0);


		}
		printf("data retrieve from the cache\n" );
		printf("%s\n\n",response);

	}
	else if (bytes_send_client>0){
		len=strlen(buffer);
		ParsedRequest *request =ParsedRequest_create();
		if(ParseRequest_parse(request , buffer ,len) <0 ){
			printf("parsing failed \n");

		}else{
			bzero(buffer ,MAX_BYTES );
			if(!strcmp(request->method ,"GET")){
				if(request ->host && request ->path && checkHTTPversion(request->version)==1){
					bytes_send_client =handle_request(socket ,request ,tempReq);
					if(bytes_send_client ==-1){
						sendErrorMessage(socekt ,500);
					}

				}
				else {
					sendErrorMessage(socket ,500);

				}


			}
			else{

				printf("this code doesn't support any method apart from get\n");
			}
		}

		ParseRequest_destroy(request);
	}
	else if (bytes_send_client==0){
		printf("client is disconnected \n");
	}

	shutdown(socket ,SHUT_RDWR);
	close(socket);
	free(buffer);
	sem_post(&semaphore);
	sem_getvalue(&sempahore ,p);
	printf("semaphore post value is %d \n" ,p);
	free(tempReq);
	return null;

}



int main(int argc , char* argv[]){
	int client_socketId ,client_len;
	struct sockaddr_in server_addr , client_addr ;
	sem_init(&semaphore,0 ,MAX_CLIENT) ;
	pthread_mutex_init (&lock ,NULL);

	if(argv==2){
		port_number = argv[1] ;
	}
	else{
		printf("TOO few argument");
		exit(1);
	}

	printf("starting proxy server with port number : %d\n " ,port_number);

	proxy_socketid =socket(AF_INET ,SOCK_STREAM, 0);
	if(prxy_serverid <0){
		perror("failed to create socket");
		exit(1);
	}
	int reuse=1;
	if(setsockopt(proxy_socketid ,SOL_SOCKET ,SO_REUSEADDR ,(const char*)&reuse ,sizeof(reuse)) <0){
		perror("set socket failed \n");
	}
	bzero((char*)&server_addr ,sizeof(server_addr));
	server_addr.sin_family =AF_INET;
	server_addr.sin_port =htons(port_number);
	server_addr.sin_addr.s_addr=INADDR_ANY;

	if(bind(proxy_socketid, (struct sockaddr*) &server_addr ,sizeof(server_Addr) )<0){
		perror("bind not sucessfull \n");
		exit(1);
	}
	printf("binding on port :%d\n",port_number);
	int listen_status =listen(proxy_socketid ,MAX_CLIENT );
	if(listen_status <0){
		perror("error in listen\n");
		exit(1);
	}
	int i=0;
	int connected_socketId[MAX_CLIENT];
	while(1){
		bzero((char *)&client_addr ,sizeof(client_addr));
		client_len=sizeof(client_addr);
		client_socketId=accept(proxy_socketid,(struct sockaddr*)&client_addr, (socklen_t*)&client_len);
		if(client_socketId <0){
			printf("not abble to connect \n");
			exit(1);
		}
		else{
			connected_socketId[i]=client_socketId;
		}
		struct sockaddr_in *client_pt=(struct sockaddr_in *)&client_addr;
		struct in_addr ip_addr =client_pt ->sin_addr ;
		char str[INET_ADDRSTRLEN];
		inet_ntop(AF_INET ,&ip_addr ,str , INET6_ADDRSTRLEN);
		printf("client is connected with port number %d and ip address is %s \n " nthos(client_addr.sin_port),str );
		pthread_create(&tid[i] , NULL ,thread_fn , void(*)&connected_socketId[i] ) ;
		i++;


	}
	close(proxy_socketid);
	return 0;



}

