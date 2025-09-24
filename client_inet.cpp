#include <cstring>
#include <iostream>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
#include <thread>
#include <vector>
#include <fcntl.h>
#include <errno.h>
using namespace std;

int MAX_CLIENTS = 5;
int MAX_MSG_SIZE = 1024;
vector<thread>thread_pool;

void make_nonblocking(int fd) {
    int flags = fcntl(fd, F_GETFL, 0);
    if (flags < 0) flags = 0;
    fcntl(fd, F_SETFL, flags | O_NONBLOCK);
}

int handle_write(int client_fd){
   while(1){
    string message;
    getline(cin, message);
    ssize_t bytes_sent = send(client_fd, message.c_str(), strlen(message.c_str()), 0);
    
    if (bytes_sent < 0){
        if (errno == EAGAIN || errno == EWOULDBLOCK){
            this_thread::sleep_for(chrono::milliseconds(100));
            continue;
        } else {
            perror("Error doing send");
            return 1;
        }
    }
   }
   return 0;
}

int handle_recieve(int client_fd){
    char buffer[MAX_MSG_SIZE];
    while(1){
    ssize_t bytes_received = recv(client_fd, buffer, sizeof(buffer), 0);
    
    if (bytes_received > 0){
        cout << "Respuesta del servidor: " << string(buffer, bytes_received) << endl; 
    } else if (bytes_received == 0){
        cout << "Servidor cerró la conexión." << endl;
        break;
    } else {
        if (errno == EAGAIN || errno == EWOULDBLOCK){
            this_thread::sleep_for(chrono::milliseconds(100));
            continue;
        } else {
            perror("recv");
            return 1;
        }
    }

    }
    return 0;
}

int main(){
    // 1. Creamos el socket
    int client_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (client_fd == -1) {
        cerr << "Error al crear el socket" << endl;
        return 1;
    }

    // 2. Conectamos al servidor
    sockaddr_in serverAddress;
    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(9768);
    serverAddress.sin_addr.s_addr = INADDR_ANY;


    if (connect(client_fd, (sockaddr*)&serverAddress, sizeof(serverAddress)) == -1) {
        perror("connect");
        close(client_fd);
        return 1;
    }

    make_nonblocking(client_fd);

    thread th_write(handle_write,client_fd);
    thread th_read(handle_recieve, client_fd);

    if(th_write.joinable()) th_write.join();
    if(th_read.joinable()) th_read.join();

    close(client_fd);
    return 0;
}