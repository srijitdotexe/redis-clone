#include "resp_parser.h"
#include "storage.h"

#include <iostream>
#include <cstring>
#include <cerrno>

#include <string>

#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>

#include <vector>

#include <algorithm>
#include <cctype>

#include <thread>

using namespace std;

bool send_all(int client_fd, const string& response) {

    size_t total_sent = 0;

    while (total_sent < response.size()) {

        ssize_t bytes_sent = send(
            client_fd,
            response.data() + total_sent,
            response.size() - total_sent,
            MSG_NOSIGNAL
        );

        if (bytes_sent == -1 && errno == EINTR) {
            continue;
        }

        if (bytes_sent <= 0) {
            return false;
        }

        total_sent += static_cast<size_t>(bytes_sent);
    }

    return true;
}

void handle_client(int client_fd, Storage& store) {

    cout << "Client connected!\n";

    string pending;

    char buffer[1024];
    bool protocol_error = false;

    while (true) {

        ssize_t bytes_received =
            recv(client_fd, buffer, sizeof(buffer), 0);

        if (bytes_received > 0) {

            pending.append(buffer, static_cast<size_t>(bytes_received));

            while (true) {

                vector<string> args;
                size_t consumed = 0;

                ParseResult result =
                    parse_resp_command(pending, args, consumed);

                if (result == ParseResult::Incomplete) {
                    break;
                }

                if (result == ParseResult::Invalid) {
                    send_all(client_fd, "-ERR protocol error\r\n");
                    protocol_error = true;
                    break;
                }

                pending.erase(0, consumed);

                string command = args[0];

                transform(
                    command.begin(),
                    command.end(),
                    command.begin(),
                    [](unsigned char c) {
                        return static_cast<char>(toupper(c));
                    }
                );

                cout << "Command received: " << command << '\n';

                if (command == "PING" && args.size() == 1) {

                    if (!send_all(client_fd, "+PONG\r\n")) {
                        protocol_error = true;
                        break;
                    }

                }
                else if (command == "SET" && args.size() == 3) {

                    string key = args[1];
                    string value = args[2];

                    store.set(key, value);

                    if (!send_all(client_fd, "+OK\r\n")) {
                        protocol_error = true;
                        break;
                    }

                }
                else if (command == "GET" && args.size() == 2) {

                    string key = args[1];
                    string value;

                    if (store.get(key, value)) {

                        string response =
                            "$" + to_string(value.size()) +
                            "\r\n" + value + "\r\n";

                        if (!send_all(client_fd, response)) {
                            protocol_error = true;
                            break;
                        }
                    }
                    else {

                        if (!send_all(client_fd, "$-1\r\n")) {
                            protocol_error = true;
                            break;
                        }
                    }

                }
                else if (command == "DEL" && args.size() == 2) {

                    string key = args[1];

                    bool deleted = store.del(key);

                    string response = deleted ? ":1\r\n" : ":0\r\n";

                    if (!send_all(client_fd, response)) {
                        protocol_error = true;
                        break;
                    }

                }
                else {

                    if (!send_all(client_fd, "-ERR unknown command\r\n")) {
                        protocol_error = true;
                        break;
                    }

                }
            }

            if (protocol_error) {
                break;
            }
        }
        else if (bytes_received == 0) {

            cout << "Client disconnected.\n";
            break;

        }
        else {

            if (errno == EINTR) {
                continue;
            }

            cerr << "Receive failed: "
                 << strerror(errno) << '\n';
            break;
        }
    }

    close(client_fd);
}

int main() {

    Storage store;

    // 1. Create TCP socket
    int server_fd = socket(AF_INET, SOCK_STREAM, 0);

    if (server_fd == -1) {
        cerr << "Socket creation failed\n";
        return 1;
    }

    // 2. Allow port reuse
    int opt = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR,
               &opt, sizeof(opt));

    // 3. Configure server address
    sockaddr_in server_addr{};
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(6379);
    server_addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);

    // 4. Bind
    if (bind(server_fd,
             reinterpret_cast<sockaddr*>(&server_addr),
             sizeof(server_addr)) == -1) {
        cerr << "Bind failed: " << strerror(errno) << '\n';
        close(server_fd);
        return 1;
    }

    // 5. Listen
    if (listen(server_fd, 10) == -1) {
        cerr << "Listen failed\n";
        close(server_fd);
        return 1;
    }

    cout << "Server listening on port 6379...\n";

    // 6. Accept clients
    while (true) {

        int client_fd = accept(server_fd, nullptr, nullptr);

        if (client_fd == -1) {
            if (errno == EINTR) continue;

            cerr << "Accept failed\n";
            continue;
        }

        thread client_thread([client_fd, &store]() {
            handle_client(client_fd, store);
        });

        client_thread.detach();
    }

    close(server_fd);
    return 0;
}
