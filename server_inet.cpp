#include <cstring>
#include <iostream>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
#include <thread>
#include <vector>
#include <fcntl.h>   // fcntl()
#include <errno.h>   // errno, EAGAIN, EWOULDBLOCK

using namespace std;

int MAX_CLIENTS = 5;
int MAX_MSG_SIZE = 1024;

vector<thread>thread_pool;
vector<int>client_pool;

void make_nonblocking(int fd) {
    int flags = fcntl(fd, F_GETFL, 0);
    if (flags < 0) flags = 0;
    fcntl(fd, F_SETFL, flags | O_NONBLOCK);
}

int handle_client(int client_fd){

    char buffer[MAX_MSG_SIZE];
    while(1){
        
        ssize_t bytes_received = recv(client_fd, buffer, sizeof(buffer), 0);
        if (bytes_received > 0) {
            cout << "Mensaje recibido del cliente: "
                 << string(buffer, bytes_received) << endl;

            // Reenviar a los demás clientes
            for (int i = 0; i < client_pool.size(); i++) {
                if (client_pool[i] != client_fd) {
                    ssize_t bytes_sent = send(client_pool[i], buffer, bytes_received, 0);
                    if (bytes_sent < 0) {
                        if (errno == EAGAIN || errno == EWOULDBLOCK) {
                            // el socket no está listo para escribir
                            continue;
                        }
                        cerr << "Error al enviar datos al socket" << endl;
                        return 1;
                    }
                }
            }
        } else if (bytes_received == 0) {
            cout << "Cliente desconectado." << endl;
            break;
        } else {
            if (errno == EAGAIN || errno == EWOULDBLOCK) {
                // No hay datos ahora, esperamos un poco
                this_thread::sleep_for(chrono::milliseconds(100));
                continue;
            } else {
                cerr << "Error al recibir datos del socket" << endl;
                break;
            }
        }
    }
    close(client_fd);

}

int main(){
    int server_socket = socket(AF_INET, SOCK_STREAM, 0);
    if (server_socket == -1) {
        cerr << "Error al crear el socket" << endl;
        return 1;
    }
    make_nonblocking(server_socket);
    sockaddr_in serverAddress;
    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(9768);
    serverAddress.sin_addr.s_addr = INADDR_ANY;

    int bind_result = ::bind(server_socket, (struct sockaddr*)& serverAddress,
sizeof(serverAddress));

    if (bind_result < 0) {
        cerr << "Error al vincular el socket" << endl;
        return 1;
    }

    int listen_result = listen(server_socket, MAX_CLIENTS); // 5 es el número máximo de conexiones en cola
    if (listen_result < 0) {
        cerr << "Error al escuchar en el socket" << endl;
        return 1;
    } else {
        cout << "Escuchando en el socket..." << endl;
    }

    while(1){
        int client_fd = accept(server_socket, nullptr, nullptr);

        if (client_fd < 0){
            if (errno == EAGAIN || errno == EWOULDBLOCK){
                this_thread::sleep_for(chrono::milliseconds(200));
                continue;
            } else {
                cerr << "Error al aceptar  la conexion" << endl;
                break;
            }
        }
        make_nonblocking(client_fd);
        client_pool.push_back(client_fd);
        cout << "Nuevo cliente conectado: fd=" << client_fd << endl;
        thread th = thread(handle_client, client_fd);
        thread_pool.push_back(move(th));
    }
    close(server_socket);
    for (auto& th: thread_pool) {
            if (th.joinable()) { th.join(); }
        }    
    return 0;
}