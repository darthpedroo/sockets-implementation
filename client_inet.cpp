#include <iostream>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
#include <poll.h>
#include <cstring>
#include <vector>

using namespace std;

int main() {
    // 1️⃣ Crear socket TCP
    int client_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (client_fd < 0) {
        perror("socket");
        return 1;
    }

    // 2️⃣ Configurar dirección del servidor
    sockaddr_in serverAddr{};
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(6666);           // puerto del servidor
    serverAddr.sin_addr.s_addr = htonl(INADDR_LOOPBACK); // 127.0.0.1

    // 3️⃣ Conectar al servidor
    if (connect(client_fd, (sockaddr*)&serverAddr, sizeof(serverAddr)) < 0) {
        perror("connect");
        close(client_fd);
        return 1;
    }

    cout << "Conectado al servidor en 127.0.0.1:8080" << endl;

    // 4️⃣ Configurar pollfd para stdin y socket
    vector<pollfd> fds;
    
    fds.push_back({STDIN_FILENO, POLLIN, 0}); // teclado
    fds.push_back({client_fd, POLLIN, 0});    // socket

    char buffer[1024];

    while (true) {
        // 5️⃣ Esperar a que haya datos en stdin o socket
        int ret = poll(fds.data(), fds.size(), 1000);
        if (ret < 0) {
            perror("poll");
            break;
        } else if (ret == 0) {
            continue; // timeout
        }

        // 6️⃣ Revisar cada descriptor
        for (auto &pfd : fds) {
            if (pfd.revents & POLLIN) {

                // 🔹 Caso A: datos desde el teclado
                if (pfd.fd == STDIN_FILENO) {
                    string msg;
                    getline(cin, msg);
                    if (msg == "exit") {
                        cout << "Saliendo..." << endl;
                        close(client_fd);
                        return 0;
                    }
                    send(client_fd, msg.c_str(), msg.size(), 0);

                // 🔹 Caso B: datos desde el servidor
                } else if (pfd.fd == client_fd) {
                    ssize_t n = recv(client_fd, buffer, sizeof(buffer), 0);
                    if (n > 0) {
                        cout << "Servidor: " << string(buffer, n) << endl;
                    } else {
                        cout << "Servidor desconectado." << endl;
                        close(client_fd);
                        return 0;
                    }
                }
            }
        }
    }

    close(client_fd);
    return 0;
}
