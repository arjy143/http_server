#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <iostream>
#include <bits/socket-constants.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <signal.h>
#include <arpa/inet.h>


volatile int g_shutdown_requested = 0;

static void signal_handler(int sig)
{
    (void)sig;
    const char msg[] = "\nShutdown requested (Ctrl+C)...\n";
    // Use write() in signal handler - it's async-signal-safe
    write(STDOUT_FILENO, msg, sizeof(msg) - 1);
    g_shutdown_requested = 1;
}

void signal_init(void)
{
    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = signal_handler;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;

    sigaction(SIGINT, &sa, NULL);
    sigaction(SIGTERM, &sa, NULL);

    // Don't let a write to a closed client socket kill the whole server.
    signal(SIGPIPE, SIG_IGN);
}

int main(int argc, char* argv[]) 
{
    std::cout << "Hello from http_server!\n";
    for (int i = 1; i < argc; ++i) {
        std::cout << "  arg " << i << ": " << argv[i] << '\n';
    }

    #ifdef _WIN32
        WSADATA wsa;
        if (WSAStartup(MAKEWORD(2,2), &wsa) != 0)
        {
            LOG_ERROR("Failed to initialize WinSock");
            return;
        }
    #endif

    // log_init(config->verbose);
    signal_init();

    struct sockaddr_in address;
    int addr_len = sizeof(address);

    int server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd <= 0)
    {
        // LOG_ERROR("Socket creation failed");
        return;
    }

    // Allow socket reuse to avoid "Address already in use" errors
    int opt = 1;
    #ifdef _WIN32
        setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, (const char*)&opt, sizeof(opt));
    #else
        setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    #endif

    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(3000);

    if (bind(server_fd, (struct sockaddr *)&address, sizeof(address)) < 0)
    {
        // LOG_ERROR("Bind failed on port %d", config->port);
        close(server_fd);
        return;
    }

    if (listen(server_fd, SOMAXCONN) < 0)
    {
        // LOG_ERROR("Listen failed");
        close(server_fd);
        return;
    }

    // LOG_INFO("Server listening on port %d", config->port);
    // LOG_INFO("Document root: %s", config->doc_root);
    // LOG_INFO("Worker threads: %d", config->num_threads);

    while (!g_shutdown_requested)
    {
        int client_fd = accept(server_fd, (struct sockaddr *)&address, (socklen_t*)&addr_len);
        if (client_fd < 0)
        {
            if (g_shutdown_requested)
            {
                break;
            }
            // LOG_WARN("Accept failed");
            continue;
        }

        // Get client IP for logging
        char client_ip[INET_ADDRSTRLEN];
        inet_ntop(AF_INET, &address.sin_addr, client_ip, sizeof(client_ip));
        // LOG_DEBUG("Connection from %s", client_ip);

    }

    // LOG_INFO("Shutting down server...");
    close(server_fd);

    #ifdef _WIN32
        WSACleanup();
    #endif

}
