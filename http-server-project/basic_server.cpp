#include <iostream>
#include <cstring>
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>


int main(){

int server_fd= socket(AF_INET ,SOCK_STREAM ,0);
if(server_fd < 0) {
	perror("socket failed");
	return 1;
}

struct sockaddr_in address;
address.sin_family=AF_INET;
address.sin_addr.s_addr=INADDR_ANY;
address.sin_port=htons(8080);

if(bind(server_fd ,(struct sockaddr*) &address , sizeof(address))<0){
		perror("bind unsuceessfull");
		return 1;
		}
	
if(listen(server_fd ,3)<0){
perror("listen failed");
return 1;


}


std::cout << "server listeen suceessfully "<< std::endl;

int addrlen=sizeof(address);
int client_fd =accept(server_fd ,(struct sockaddr *) &address ,(socklen_t *)&addrlen);

if(client_fd <0){
perror("accepted failed");
return 1;
}
 const char* response = 
        "HTTP/1.1 200 OK\r\n"
        "Content-Type: text/html\r\n"
        "Content-Length: 48\r\n"
        "\r\n"
        "<html><body><h1>Hello, Ajay!</h1></body></html>";
    
    send(client_fd, response, strlen(response), 0);
    
    // 7. Clean up
    close(client_fd);
    close(server_fd);
    
    return 0;
}

