/*
EXPERIMENT 19:
Multithreaded UDP Chat Server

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
2. Select your active Wi-Fi or Ethernet interface.
3. Start packet capture.
4. Run the server and clients.
5. Exchange chat messages.
6. Apply this display filter:
udp.port == 5003
*/
server.cpp
/*

#include <iostream>
#include <string>
#include <vector>
#include <thread>
#include <mutex>
#include <winsock2.h>
#include <ws2tcpip.h>

using namespace std;

#define PORT 5003
#define BUFFER_SIZE 1024

struct Client
{
    sockaddr_in address;
    int clientNumber;
};

vector<Client> clients;
mutex clientsMutex;

// Check whether two clients have the same address and port
bool sameClient(const sockaddr_in& a, const sockaddr_in& b)
{
    return a.sin_addr.s_addr == b.sin_addr.s_addr &&
           a.sin_port == b.sin_port;
}

// Add a new client if it is not already registered
int addClient(const sockaddr_in& address)
{
    lock_guard<mutex> lock(clientsMutex);

    for (const Client& client : clients)
    {
        if (sameClient(client.address, address))
            return client.clientNumber;
    }

    int number = (int)clients.size() + 1;

    Client newClient;
    newClient.address = address;
    newClient.clientNumber = number;

    clients.push_back(newClient);

    cout << "Client " << number << " connected.\n";

    return number;
}

// Broadcast a message to all registered clients
void broadcastMessage(SOCKET serverSocket,
                      const string& message)
{
    lock_guard<mutex> lock(clientsMutex);

    for (const Client& client : clients)
    {
        int sent = sendto(
            serverSocket,
            message.c_str(),
            (int)message.size(),
            0,
            (sockaddr*)&client.address,
            sizeof(client.address)
        );

        if (sent == SOCKET_ERROR)
        {
            cout << "Message sending failed.\n";
        }
    }
}

// Receive messages continuously
void receiveMessages(SOCKET serverSocket)
{
    char buffer[BUFFER_SIZE];

    while (true)
    {
        sockaddr_in clientAddress{};
        int addressLength = sizeof(clientAddress);

        int bytesReceived = recvfrom(
            serverSocket,
            buffer,
            BUFFER_SIZE - 1,
            0,
            (sockaddr*)&clientAddress,
            &addressLength
        );

        if (bytesReceived == SOCKET_ERROR)
        {
            cout << "Receive error.\n";
            continue;
        }

        buffer[bytesReceived] = '\0';

        string message(buffer);

        int clientNumber = addClient(clientAddress);

        if (message == "/exit")
        {
            cout << "Client " << clientNumber
                 << " left the chat.\n";

            {
                lock_guard<mutex> lock(clientsMutex);

                for (auto it = clients.begin();
                     it != clients.end(); ++it)
                {
                    if (sameClient(it->address, clientAddress))
                    {
                        clients.erase(it);
                        break;
                    }
                }
            }

            broadcastMessage(
                serverSocket,
                "Client " + to_string(clientNumber)
                + " left the chat."
            );

            continue;
        }

        string completeMessage =
            "Client " + to_string(clientNumber)
            + ": " + message;

        cout << completeMessage << "\n";

        broadcastMessage(serverSocket, completeMessage);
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

    // Create UDP socket
    SOCKET serverSocket = socket(AF_INET, SOCK_DGRAM, 0);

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

    cout << "===== UDP MULTITHREADED CHAT SERVER =====\n";
    cout << "Server listening on port " << PORT << "\n";
    cout << "Waiting for clients...\n\n";

    // Start receiving messages in a separate thread
    thread receiver(receiveMessages, serverSocket);

    // Server administrator can also send messages
    while (true)
    {
        string message;

        if (!getline(cin, message))
            break;

        if (message == "/exit")
            break;

        broadcastMessage(
            serverSocket,
            "Server: " + message
        );
    }

    cout << "Server shutting down...\n";

    closesocket(serverSocket);

    if (receiver.joinable())
        receiver.detach();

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

#define PORT 5003
#define BUFFER_SIZE 1024

// Change this IP for another computer
#define SERVER_IP "127.0.0.1"

atomic<bool> running(true);

SOCKET clientSocket;
sockaddr_in serverAddress;

// Receive messages in a separate thread
void receiveMessages()
{
    char buffer[BUFFER_SIZE];

    while (running)
    {
        sockaddr_in senderAddress{};
        int senderLength = sizeof(senderAddress);

        int bytesReceived = recvfrom(
            clientSocket,
            buffer,
            BUFFER_SIZE - 1,
            0,
            (sockaddr*)&senderAddress,
            &senderLength
        );

        if (bytesReceived == SOCKET_ERROR)
        {
            if (running)
                cout << "\nReceive error.\n";

            break;
        }

        buffer[bytesReceived] = '\0';

        cout << "\n" << buffer << "\n";
        cout << "You: " << flush;
    }
}

// Send messages in the main thread
void sendMessages()
{
    while (running)
    {
        string message;

        cout << "You: ";

        if (!getline(cin, message))
            message = "/exit";

        int sent = sendto(
            clientSocket,
            message.c_str(),
            (int)message.size(),
            0,
            (sockaddr*)&serverAddress,
            sizeof(serverAddress)
        );

        if (sent == SOCKET_ERROR)
        {
            cout << "Message sending failed.\n";
            running = false;
            break;
        }

        if (message == "/exit")
        {
            running = false;
            break;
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

    // Create UDP socket
    clientSocket = socket(AF_INET, SOCK_DGRAM, 0);

    if (clientSocket == INVALID_SOCKET)
    {
        cout << "Socket creation failed.\n";
        WSACleanup();
        return 1;
    }

    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(PORT);

    inet_pton(AF_INET, SERVER_IP,
              &serverAddress.sin_addr);

    // Register client with server
    string joinMessage = "JOIN";

    sendto(
        clientSocket,
        joinMessage.c_str(),
        (int)joinMessage.size(),
        0,
        (sockaddr*)&serverAddress,
        sizeof(serverAddress)
    );

    cout << "Connected to UDP chat server.\n";
    cout << "Type your messages below.\n";
    cout << "Type /exit to leave the chat.\n\n";

    // Start receiving thread
    thread receiver(receiveMessages);

    // Main thread sends messages
    sendMessages();

    // Stop receiving thread
    closesocket(clientSocket);

    if (receiver.joinable())
        receiver.join();

    WSACleanup();

    cout << "\nChat closed.\n";

    return 0;
}

*/