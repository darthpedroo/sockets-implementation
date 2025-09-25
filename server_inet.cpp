#include <iostream>
#include <vector>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
#include <poll.h>
#include <cstring>

using namespace std;

int main() {
    // 1️⃣ Crear socket TCP
    int server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) {
        perror("socket");
        return 1;
    }

    // 2️⃣ Permitir reutilizar la dirección (evita error al reiniciar rápido)
    int opt = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    // 3️⃣ Configurar dirección y puerto
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(6666);       // puerto 8080
    addr.sin_addr.s_addr = INADDR_ANY; // escuchar en todas las interfaces

    if (bind(server_fd, (sockaddr*)&addr, sizeof(addr)) < 0) {
        perror("bind");
        close(server_fd);
        return 1;
    }

    // 4️⃣ Escuchar conexiones entrantes
    if (listen(server_fd, 10) < 0) {
        perror("listen");
        close(server_fd);
        return 1;
    }

    cout << "Servidor escuchando en puerto 8080..." << endl;

    // 5️⃣ Vector de pollfd: el primer elemento es siempre server_fd
    vector<pollfd> fds;
    fds.push_back({server_fd, POLLIN, 0}); // queremos saber si hay nuevas conexiones

    char buffer[1024]; // buffer para recibir mensajes

    while (true) {
        // 6️⃣ Llamar a poll() para ver qué sockets tienen actividad
        int ret = poll(fds.data(), fds.size(), 1000); // timeout de 1000 ms
        if (ret < 0) {
            perror("poll");
            break;
        } else if (ret == 0) {
            continue; // timeout, no pasó nada
        }

        // 7️⃣ Recorrer todos los sockets en fds
        for (size_t i = 0; i < fds.size(); i++) {
            // Si este socket tiene datos para leer
            if (fds[i].revents & POLLIN) {
                cout << "revents" << fds[i].revents << endl;
                cout << "events" << fds[i].events << endl;
                cout << "fd" << fds[i].fd << endl;

                // 🔹 Caso A: nueva conexión entrante
                if (fds[i].fd == server_fd) {
                    int client_fd = accept(server_fd, nullptr, nullptr);
                    if (client_fd >= 0) {
                        cout << "Nuevo cliente conectado: fd=" << client_fd << endl;
                        // agregar el cliente al vector para vigilarlo
                        fds.push_back({client_fd, POLLIN, 0});
                    }

                // 🔹 Caso B: mensaje de un cliente existente
                } else {
                    ssize_t n = recv(fds[i].fd, buffer, sizeof(buffer), 0);
                    if (n > 0) {
                        // Mostrar mensaje recibido
                        cout << "Cliente " << fds[i].fd << " dice: " << string(buffer, n) << endl;

                        // Reenviar a todos los demás clientes (mini chat)
                        for (auto &pfd : fds) {
                            if (pfd.fd != server_fd && pfd.fd != fds[i].fd) {
                                send(pfd.fd, buffer, n, 0);
                            }
                        }

                    } else {
                        // Cliente se desconectó
                        cout << "Cliente " << fds[i].fd << " desconectado." << endl;
                        close(fds[i].fd);
                        fds.erase(fds.begin() + i);
                        i--; // ajustar índice después de eliminar
                    }
                }
            }
        }
    }

    close(server_fd);
    return 0;
}
