/*
EXPERIMENT 18:
Multithreaded TCP Chat Server

COMPILE COMMAND:
g++ server.cpp -o server.exe -lws2_32
g++ client.cpp -o client.exe -lws2_32

RUN COMMAND:
.\server.exe
.\client.exe

IMPORTANT:
Start server before running client.

WIRESHARK:
1. Open Wireshark.
2. Select the active Wi-Fi or Ethernet interface.
3. Start packet capture.
4. Run the server and clients.
5. Exchange messages between clients.
6. Apply this display filter:
tcp.port == 5002
*/
server.cpp
/*

#include <iostream>
#include <string>
#include <vector>
#include <thread>
#include <mutex>
#include <algorithm>
#include <winsock2.h>
#include <ws2tcpip.h>

using namespace std;

#define PORT 5002
#define BUFFER_SIZE 1024

vector<SOCKET> clients;
mutex clientsMutex;

// Send all bytes
bool sendAll(SOCKET sock, const char* data, int length)
{
    int totalSent = 0;

    while (totalSent < length)
    {
        int sent = send(sock, data + totalSent,
                        length - totalSent, 0);

        if (sent <= 0)
            return false;

        totalSent += sent;
    }

    return true;
}

// Broadcast message to all connected clients
void broadcastMessage(const string& message)
{
    string data = message + "\n";

    lock_guard<mutex> lock(clientsMutex);

    for (SOCKET client : clients)
    {
        if (!sendAll(client, data.c_str(), (int)data.size()))
        {
            cout << "Message sending failed to a client.\n";
        }
    }
}

// Handle each client in a separate thread
void handleClient(SOCKET clientSocket, int clientNumber)
{
    cout << "Client " << clientNumber << " connected.\n";

    string welcome = "Welcome! You are Client "
                     + to_string(clientNumber);

    string welcomeData = welcome + "\n";
    sendAll(clientSocket, welcomeData.c_str(),
            (int)welcomeData.size());

    char buffer[BUFFER_SIZE];
    string pendingData;

    while (true)
    {
        int bytesReceived = recv(clientSocket, buffer,
                                 BUFFER_SIZE, 0);

        if (bytesReceived <= 0)
            break;

        pendingData.append(buffer, bytesReceived);

        size_t newlinePosition;

        while ((newlinePosition = pendingData.find('\n'))
               != string::npos)
        {
            string message = pendingData.substr(
                0, newlinePosition
            );

            pendingData.erase(0, newlinePosition + 1);

            if (message == "/exit")
            {
                cout << "Client " << clientNumber
                     << " disconnected.\n";
                goto disconnect;
            }

            string completeMessage =
                "Client " + to_string(clientNumber)
                + ": " + message;

            cout << completeMessage << "\n";

            broadcastMessage(completeMessage);
        }
    }

disconnect:

    {
        lock_guard<mutex> lock(clientsMutex);

        clients.erase(
            remove(clients.begin(), clients.end(),
                   clientSocket),
            clients.end()
        );
    }

    closesocket(clientSocket);

    broadcastMessage(
        "Client " + to_string(clientNumber) + " left the chat."
    );
}

int main()
{
    WSADATA wsaData;

    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0)
    {
        cout << "WSAStartup failed.\n";
        return 1;
    }

    // Create TCP socket
    SOCKET serverSocket = socket(AF_INET, SOCK_STREAM, 0);

    if (serverSocket == INVALID_SOCKET)
    {
        cout << "Socket creation failed.\n";
        WSACleanup();
        return 1;
    }

    sockaddr_in serverAddress{};
    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(PORT);
    serverAddress.sin_addr.s_addr = htonl(INADDR_ANY);

    // Bind socket
    if (bind(serverSocket, (sockaddr*)&serverAddress,
             sizeof(serverAddress)) == SOCKET_ERROR)
    {
        cout << "Bind failed.\n";
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    // Listen for clients
    if (listen(serverSocket, SOMAXCONN) == SOCKET_ERROR)
    {
        cout << "Listen failed.\n";
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    cout << "===== MULTITHREADED CHAT SERVER =====\n";
    cout << "Server listening on port " << PORT << "\n";
    cout << "Waiting for clients...\n\n";

    int clientNumber = 0;

    while (true)
    {
        sockaddr_in clientAddress{};
        int clientLength = sizeof(clientAddress);

        SOCKET clientSocket = accept(
            serverSocket,
            (sockaddr*)&clientAddress,
            &clientLength
        );

        if (clientSocket == INVALID_SOCKET)
        {
            cout << "Accept failed.\n";
            continue;
        }

        clientNumber++;

        {
            lock_guard<mutex> lock(clientsMutex);
            clients.push_back(clientSocket);
        }

        // Create a separate thread for each client
        thread clientThread(
            handleClient, clientSocket, clientNumber
        );

        clientThread.detach();
    }

    closesocket(serverSocket);
    WSACleanup();

    return 0;
}
*/
client.cpp
/*

#include <iostream>
#include <string>
#include <thread>
#include <atomic>
#include <winsock2.h>
#include <ws2tcpip.h>

using namespace std;

#define PORT 5002
#define BUFFER_SIZE 1024

// Change this IP when connecting from another computer
#define SERVER_IP "127.0.0.1"

atomic<bool> running(true);

// Receive messages continuously in a separate thread
void receiveMessages(SOCKET clientSocket)
{
    char buffer[BUFFER_SIZE];
    string pendingData;

    while (running)
    {
        int bytesReceived = recv(
            clientSocket, buffer, BUFFER_SIZE, 0
        );

        if (bytesReceived <= 0)
        {
            cout << "\nDisconnected from server.\n";
            running = false;
            break;
        }

        pendingData.append(buffer, bytesReceived);

        size_t newlinePosition;

        while ((newlinePosition = pendingData.find('\n'))
               != string::npos)
        {
            string message = pendingData.substr(
                0, newlinePosition
            );

            pendingData.erase(0, newlinePosition + 1);

            cout << "\n" << message << "\n";
            cout << "You: " << flush;
        }
    }
}

int main()
{
    WSADATA wsaData;

    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0)
    {
        cout << "WSAStartup failed.\n";
        return 1;
    }

    // Create TCP socket
    SOCKET clientSocket = socket(AF_INET, SOCK_STREAM, 0);

    if (clientSocket == INVALID_SOCKET)
    {
        cout << "Socket creation failed.\n";
        WSACleanup();
        return 1;
    }

    sockaddr_in serverAddress{};
    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(PORT);

    inet_pton(AF_INET, SERVER_IP, &serverAddress.sin_addr);

    // Connect to server
    if (connect(clientSocket, (sockaddr*)&serverAddress,
                sizeof(serverAddress)) == SOCKET_ERROR)
    {
        cout << "Connection failed. Start the server first.\n";
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    cout << "Connected to chat server!\n";
    cout << "Type your messages below.\n";
    cout << "Type /exit to leave the chat.\n\n";

    // Start receiving messages in a separate thread
    thread receiver(
        receiveMessages, clientSocket
    );

    // Main thread sends messages
    while (running)
    {
        string message;

        cout << "You: ";

        if (!getline(cin, message))
        {
            message = "/exit";
        }

        if (!running)
            break;

        string data = message + "\n";

        int totalSent = 0;
        bool sendOK = true;

        while (totalSent < (int)data.size())
        {
            int sent = send(
                clientSocket,
                data.c_str() + totalSent,
                (int)data.size() - totalSent,
                0
            );

            if (sent <= 0)
            {
                cout << "Message sending failed.\n";
                running = false;
                sendOK = false;
                break;
            }

            totalSent += sent;
        }

        if (!sendOK || message == "/exit")
        {
            running = false;
            shutdown(clientSocket, SD_SEND);
            break;
        }
    }

    // Wait for receiving thread to finish
    if (receiver.joinable())
        receiver.join();

    closesocket(clientSocket);
    WSACleanup();

    cout << "Chat closed.\n";

    return 0;
}

*/