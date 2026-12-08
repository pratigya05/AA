
/*
EXPERIMENT 10:
TCP Hello and File Transfer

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
2. Select Npcap Loopback Adapter if both programs are running on the same computer.
3. Start packet capture.
4. Run the server and client.
5. Test Hello and File Transfer.
6. Apply this display filter:
tcp.port == 5000
*/
server.cpp
/*

#include <iostream>
#include <fstream>
#include <string>
#include <winsock2.h>
#include <ws2tcpip.h>

using namespace std;

#define PORT 5000
#define BUFFER_SIZE 4096

// Send all bytes reliably
bool sendAll(SOCKET s, const char* data, int len)
{
    int total = 0;

    while (total < len)
    {
        int n = send(s, data + total, len - total, 0);

        if (n <= 0)
            return false;

        total += n;
    }

    return true;
}

// Receive exactly the required number of bytes
bool recvAll(SOCKET s, char* data, int len)
{
    int total = 0;

    while (total < len)
    {
        int n = recv(s, data + total, len - total, 0);

        if (n <= 0)
            return false;

        total += n;
    }

    return true;
}

// Send a message ending with newline
bool sendLine(SOCKET s, const string& msg)
{
    string data = msg + "\n";

    return sendAll(s, data.c_str(), (int)data.size());
}

// Receive a newline-terminated message
bool recvLine(SOCKET s, string& msg)
{
    msg.clear();
    char ch;

    while (true)
    {
        int n = recv(s, &ch, 1, 0);

        if (n <= 0)
            return false;

        if (ch == '\n')
            return true;

        if (msg.size() >= 4096)
            return false;

        msg += ch;
    }
}

// Part A: Say Hello
void hello(SOCKET client)
{
    string message;

    if (!recvLine(client, message))
        return;

    cout << "Client says: " << message << endl;

    sendLine(client, "Hello Client! Welcome to TCP communication.");
}

// Part B: File Transfer
void fileTransfer(SOCKET client)
{
    string filename;

    if (!recvLine(client, filename))
        return;

    ifstream file(filename, ios::binary);

    if (!file)
    {
        sendLine(client, "ERROR");
        return;
    }

    // Find file size
    file.seekg(0, ios::end);
    streamoff size = file.tellg();

    if (size < 0)
    {
        sendLine(client, "ERROR");
        return;
    }

    file.seekg(0, ios::beg);

    // Send successful status
    if (!sendLine(client, "OK"))
        return;

    // Send file size
    if (!sendLine(client, to_string((long long)size)))
        return;

    char buffer[BUFFER_SIZE];
    long long remaining = (long long)size;

    // Send file contents
    while (remaining > 0)
    {
        int chunk = (int)min(
            (long long)BUFFER_SIZE,
            remaining
        );

        file.read(buffer, chunk);

        int bytesRead = (int)file.gcount();

        if (bytesRead <= 0)
        {
            cout << "Error reading file." << endl;
            return;
        }

        if (!sendAll(client, buffer, bytesRead))
        {
            cout << "File transfer failed." << endl;
            return;
        }

        remaining -= bytesRead;
    }

    cout << "File transferred successfully!" << endl;
}

int main()
{
    WSADATA wsa;

    // Initialize Winsock
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0)
    {
        cout << "WSAStartup failed." << endl;
        return 1;
    }

    // Create TCP socket
    SOCKET server = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);

    if (server == INVALID_SOCKET)
    {
        cout << "Socket creation failed." << endl;
        WSACleanup();
        return 1;
    }

    sockaddr_in serverAddress{};

    serverAddress.sin_family = AF_INET;
    serverAddress.sin_addr.s_addr = INADDR_ANY;
    serverAddress.sin_port = htons(PORT);

    // Bind socket
    if (bind(server, (sockaddr*)&serverAddress,
             sizeof(serverAddress)) == SOCKET_ERROR)
    {
        cout << "Bind failed." << endl;
        closesocket(server);
        WSACleanup();
        return 1;
    }

    // Listen for connections
    if (listen(server, 5) == SOCKET_ERROR)
    {
        cout << "Listen failed." << endl;
        closesocket(server);
        WSACleanup();
        return 1;
    }

    cout << "Server started..." << endl;
    cout << "Waiting for client connection..." << endl;

    sockaddr_in clientAddress{};
    int clientLength = sizeof(clientAddress);

    // Accept client connection
    SOCKET client = accept(
        server,
        (sockaddr*)&clientAddress,
        &clientLength
    );

    if (client == INVALID_SOCKET)
    {
        cout << "Accept failed." << endl;
        closesocket(server);
        WSACleanup();
        return 1;
    }

    cout << "Client connected successfully!" << endl;

    // Menu loop
    while (true)
    {
        string command;

        if (!recvLine(client, command))
            break;

        if (command == "HELLO")
        {
            hello(client);
        }
        else if (command == "FILE")
        {
            fileTransfer(client);
        }
        else if (command == "EXIT")
        {
            cout << "Client disconnected." << endl;
            break;
        }
        else
        {
            sendLine(client, "Invalid command.");
        }
    }

    shutdown(client, SD_BOTH);

    closesocket(client);
    closesocket(server);

    WSACleanup();

    return 0;
}

*/
client.cpp
/*

#include <iostream>
#include <fstream>
#include <string>
#include <algorithm>
#include <winsock2.h>
#include <ws2tcpip.h>

using namespace std;

#define PORT 5000
#define BUFFER_SIZE 4096

// Change this IP when using another computer
#define SERVER_IP "127.0.0.1"

// Send all bytes reliably
bool sendAll(SOCKET s, const char* data, int len)
{
    int total = 0;

    while (total < len)
    {
        int n = send(s, data + total, len - total, 0);

        if (n <= 0)
            return false;

        total += n;
    }

    return true;
}

// Receive exactly the required number of bytes
bool recvAll(SOCKET s, char* data, int len)
{
    int total = 0;

    while (total < len)
    {
        int n = recv(s, data + total, len - total, 0);

        if (n <= 0)
            return false;

        total += n;
    }

    return true;
}

// Send a newline-terminated message
bool sendLine(SOCKET s, const string& msg)
{
    string data = msg + "\n";

    return sendAll(s, data.c_str(), (int)data.size());
}

// Receive a newline-terminated message
bool recvLine(SOCKET s, string& msg)
{
    msg.clear();
    char ch;

    while (true)
    {
        int n = recv(s, &ch, 1, 0);

        if (n <= 0)
            return false;

        if (ch == '\n')
            return true;

        if (msg.size() >= 4096)
            return false;

        msg += ch;
    }
}

// Part A: Say Hello
void hello(SOCKET client)
{
    sendLine(client, "HELLO");

    sendLine(client, "Hello Server!");

    string response;

    if (recvLine(client, response))
    {
        cout << "Server says: " << response << endl;
    }
    else
    {
        cout << "Failed to receive server response." << endl;
    }
}

// Part B: File Transfer
void receiveFile(SOCKET client)
{
    string filename;

    cout << "Enter filename: ";
    cin >> filename;

    // Send file transfer command
    if (!sendLine(client, "FILE"))
        return;

    // Send requested filename
    if (!sendLine(client, filename))
        return;

    string status;

    if (!recvLine(client, status))
    {
        cout << "Server connection lost." << endl;
        return;
    }

    if (status == "ERROR")
    {
        cout << "File not found on server." << endl;
        return;
    }

    if (status != "OK")
    {
        cout << "Invalid server response." << endl;
        return;
    }

    // Receive file size
    string sizeText;

    if (!recvLine(client, sizeText))
    {
        cout << "Could not receive file size." << endl;
        return;
    }

    long long fileSize;

    try
    {
        size_t pos;
        fileSize = stoll(sizeText, &pos);

        if (pos != sizeText.size() || fileSize < 0)
        {
            cout << "Invalid file size." << endl;
            return;
        }
    }
    catch (...)
    {
        cout << "Invalid file size received." << endl;
        return;
    }

    // Create output file
    string outputName = "received_" + filename;

    ofstream output(outputName, ios::binary);

    if (!output)
    {
        cout << "Cannot create output file." << endl;
        return;
    }

    char buffer[BUFFER_SIZE];
    long long remaining = fileSize;

    // Receive file contents
    while (remaining > 0)
    {
        int chunk = (int)min(
            (long long)BUFFER_SIZE,
            remaining
        );

        if (!recvAll(client, buffer, chunk))
        {
            cout << "File reception failed." << endl;
            output.close();
            return;
        }

        output.write(buffer, chunk);

        if (!output)
        {
            cout << "Error writing received file." << endl;
            output.close();
            return;
        }

        remaining -= chunk;
    }

    output.close();

    cout << "File received successfully!" << endl;
    cout << "Saved as: " << outputName << endl;
}

int main()
{
    WSADATA wsa;

    // Initialize Winsock
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0)
    {
        cout << "WSAStartup failed." << endl;
        return 1;
    }

    // Create TCP socket
    SOCKET client = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);

    if (client == INVALID_SOCKET)
    {
        cout << "Socket creation failed." << endl;
        WSACleanup();
        return 1;
    }

    sockaddr_in serverAddress{};

    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(PORT);

    // Convert server IP address
    if (inet_pton(AF_INET, SERVER_IP,
                  &serverAddress.sin_addr) != 1)
    {
        cout << "Invalid server IP address." << endl;
        closesocket(client);
        WSACleanup();
        return 1;
    }

    // Connect to server
    if (connect(client, (sockaddr*)&serverAddress,
                sizeof(serverAddress)) == SOCKET_ERROR)
    {
        cout << "Connection failed." << endl;
        closesocket(client);
        WSACleanup();
        return 1;
    }

    cout << "Connected to server successfully!" << endl;

    int choice;

    while (true)
    {
        cout << "\n===== TCP MENU =====" << endl;
        cout << "1. Say Hello" << endl;
        cout << "2. File Transfer" << endl;
        cout << "3. Exit" << endl;

        cout << "Enter your choice: ";
        cin >> choice;

        if (choice == 1)
        {
            hello(client);
        }
        else if (choice == 2)
        {
            receiveFile(client);
        }
        else if (choice == 3)
        {
            sendLine(client, "EXIT");
            break;
        }
        else
        {
            cout << "Invalid choice!" << endl;
        }
    }

    shutdown(client, SD_BOTH);

    closesocket(client);

    WSACleanup();

    return 0;
}

*/