#include "resp_parser.h"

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

#include <unordered_map>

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

int main() {

    unordered_map<string, string> store;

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

        cout << "Client connected!\n";

        string pending;

        // 7. Receive data from this client
        char buffer[1024];
        bool protocol_error = false;

        while (true) {

            ssize_t bytes_received =
                recv(client_fd, buffer, sizeof(buffer), 0);

            if (bytes_received > 0) {

                // Append the newly received bytes
                pending.append(buffer, static_cast<size_t>(bytes_received));

                // Process all complete commands in the buffer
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

                    // Remove only the command we just parsed
                    pending.erase(0, consumed);

                    // Convert command name to uppercase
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

                    // PING command
                    if (command == "PING" && args.size() == 1) {

                        if (!send_all(client_fd, "+PONG\r\n")) {
                            protocol_error = true;
                            break;
                        }

                    }

                    // SET key value
                    else if (command == "SET" && args.size() == 3) {

                        string key = args[1];
                        string value = args[2];

                        store[key] = value;

                        if (!send_all(client_fd, "+OK\r\n")) {
                            protocol_error = true;
                            break;
                        }

                    }

                    // GET key
                    else if (command == "GET" && args.size() == 2) {

                        string key = args[1];

                        auto it = store.find(key);

                        if (it != store.end()) {

                            // Return a RESP bulk string
                            string response =
                                "$" + to_string(it->second.size()) +
                                "\r\n" + it->second + "\r\n";

                            if (!send_all(client_fd, response)) {
                                protocol_error = true;
                                break;
                            }

                        }
                        else {

                            // RESP null bulk string
                            if (!send_all(client_fd, "$-1\r\n")) {
                                protocol_error = true;
                                break;
                            }

                        }

                    }

                    // DEL key
                    else if (command == "DEL" && args.size() == 2) {

                        string key = args[1];

                        size_t deleted = store.erase(key);

                        string response = ":" + to_string(deleted) + "\r\n";

                        if (!send_all(client_fd, response)) {
                            protocol_error = true;
                            break;
                        }

                    }

                    // Unknown command or incorrect number of arguments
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

        // 8. Close this client
        close(client_fd);
    }

    close(server_fd);
    return 0;
}
