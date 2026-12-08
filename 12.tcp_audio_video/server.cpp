
/*
EXPERIMENT 12:
TCP Audio and Video Transfer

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
3. Start capturing packets.
4. Run the server and client.
5. Transfer an audio or video file.
6. Apply this display filter:
tcp.port == 5001
*/
server.cpp
/*

#include <iostream>
#include <fstream>
#include <string>
#include <cstdint>
#include <cstring>
#include <winsock2.h>
#include <ws2tcpip.h>

using namespace std;

#define PORT 5001
#define BUFFER_SIZE 4096

// Send all bytes reliably
bool sendAll(SOCKET sock, const char* data, int length)
{
    int totalSent = 0;

    while (totalSent < length)
    {
        int sent = send(sock, data + totalSent,
                        length - totalSent, 0);

        if (sent == SOCKET_ERROR || sent == 0)
            return false;

        totalSent += sent;
    }

    return true;
}

// Receive all required bytes
bool recvAll(SOCKET sock, char* data, int length)
{
    int totalReceived = 0;

    while (totalReceived < length)
    {
        int received = recv(sock, data + totalReceived,
                            length - totalReceived, 0);

        if (received <= 0)
            return false;

        totalReceived += received;
    }

    return true;
}

// Send a text message ending with newline
bool sendLine(SOCKET sock, const string& message)
{
    string data = message + "\n";
    return sendAll(sock, data.c_str(), (int)data.size());
}

// Receive a newline-terminated message
bool recvLine(SOCKET sock, string& message)
{
    message.clear();
    char ch;

    while (true)
    {
        if (!recvAll(sock, &ch, 1))
            return false;

        if (ch == '\n')
            return true;

        if (ch != '\r')
            message += ch;

        if (message.size() > 1024)
            return false;
    }
}

// Convert file size into 8 network-order bytes
void encodeSize(uint64_t size, char buffer[8])
{
    for (int i = 7; i >= 0; i--)
    {
        buffer[7 - i] = (char)((size >> (i * 8)) & 0xFF);
    }
}

bool validFileName(const string& name)
{
    return !name.empty() &&
           name.find("..") == string::npos &&
           name.find('/') == string::npos &&
           name.find('\\') == string::npos;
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
    if (listen(serverSocket, 5) == SOCKET_ERROR)
    {
        cout << "Listen failed.\n";
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    cout << "TCP FILE SERVER STARTED\n";
    cout << "Port: " << PORT << "\n";
    cout << "Waiting for clients...\n\n";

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
            cout << "Client connection failed.\n";
            continue;
        }

        cout << "Client connected successfully.\n";

        while (true)
        {
            string request;

            if (!recvLine(clientSocket, request))
                break;

            if (request == "EXIT")
                break;

            // Request format: AUDIO|filename or VIDEO|filename
            size_t separator = request.find('|');

            if (separator == string::npos)
            {
                cout << "Invalid request.\n";
                break;
            }

            string fileType = request.substr(0, separator);
            string fileName = request.substr(separator + 1);

            if ((fileType != "AUDIO" && fileType != "VIDEO") ||
                !validFileName(fileName))
            {
                char status = 0;
                sendAll(clientSocket, &status, 1);
                sendLine(clientSocket, "Invalid file request.");
                continue;
            }

            cout << "\nRequested " << fileType
                 << " file: " << fileName << "\n";

            // Open file in binary mode
            ifstream file(fileName, ios::binary);

            if (!file)
            {
                char status = 0;
                sendAll(clientSocket, &status, 1);
                sendLine(clientSocket, "File not found on server.");
                cout << "File not found.\n";
                continue;
            }

            // Find file size
            file.seekg(0, ios::end);
            streamoff position = file.tellg();

            if (position < 0)
            {
                char status = 0;
                sendAll(clientSocket, &status, 1);
                sendLine(clientSocket, "Unable to read file size.");
                file.close();
                continue;
            }

            uint64_t fileSize = (uint64_t)position;
            file.seekg(0, ios::beg);

            // Send success status
            char status = 1;

            if (!sendAll(clientSocket, &status, 1))
            {
                file.close();
                break;
            }

            // Send file size
            char sizeBuffer[8];
            encodeSize(fileSize, sizeBuffer);

            if (!sendAll(clientSocket, sizeBuffer, 8))
            {
                file.close();
                break;
            }

            cout << "File size: " << fileSize << " bytes\n";
            cout << "Sending file...\n";

            // Send file data in chunks
            char buffer[BUFFER_SIZE];
            uint64_t totalSent = 0;

            while (totalSent < fileSize)
            {
                uint64_t remaining = fileSize - totalSent;

                int bytesToRead = (remaining < BUFFER_SIZE)
                    ? (int)remaining : BUFFER_SIZE;

                file.read(buffer, bytesToRead);

                int bytesRead = (int)file.gcount();

                if (bytesRead != bytesToRead)
                {
                    cout << "File reading error.\n";
                    break;
                }

                if (!sendAll(clientSocket, buffer, bytesRead))
                {
                    cout << "File sending failed.\n";
                    break;
                }

                totalSent += bytesRead;
            }

            file.close();

            if (totalSent == fileSize)
            {
                cout << "File transferred successfully!\n";
                cout << "Total bytes sent: " << totalSent << "\n";
            }
            else
            {
                cout << "File transfer incomplete.\n";
                break;
            }
        }

        cout << "Client disconnected.\n\n";
        closesocket(clientSocket);
    }

    closesocket(serverSocket);
    WSACleanup();

    return 0;
}
*/
client.cpp
/*

#include <iostream>
#include <fstream>
#include <string>
#include <cstdint>
#include <cstring>
#include <winsock2.h>
#include <ws2tcpip.h>

using namespace std;

#define PORT 5001
#define BUFFER_SIZE 4096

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

// Receive all required bytes
bool recvAll(SOCKET sock, char* data, int length)
{
    int totalReceived = 0;

    while (totalReceived < length)
    {
        int received = recv(sock, data + totalReceived,
                            length - totalReceived, 0);

        if (received <= 0)
            return false;

        totalReceived += received;
    }

    return true;
}

// Send a newline-terminated message
bool sendLine(SOCKET sock, const string& message)
{
    string data = message + "\n";
    return sendAll(sock, data.c_str(), (int)data.size());
}

// Receive a newline-terminated message
bool recvLine(SOCKET sock, string& message)
{
    message.clear();
    char ch;

    while (true)
    {
        if (!recvAll(sock, &ch, 1))
            return false;

        if (ch == '\n')
            return true;

        if (ch != '\r')
            message += ch;

        if (message.size() > 1024)
            return false;
    }
}

// Convert 8 network-order bytes into file size
uint64_t decodeSize(const char buffer[8])
{
    uint64_t size = 0;

    for (int i = 0; i < 8; i++)
    {
        size = (size << 8) |
               (unsigned char)buffer[i];
    }

    return size;
}

bool validFileName(const string& name)
{
    return !name.empty() &&
           name.find("..") == string::npos &&
           name.find('/') == string::npos &&
           name.find('\\') == string::npos;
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

    // For programs running on the same computer
    inet_pton(AF_INET, "127.0.0.1",
              &serverAddress.sin_addr);

    // Connect to server
    if (connect(clientSocket, (sockaddr*)&serverAddress,
                sizeof(serverAddress)) == SOCKET_ERROR)
    {
        cout << "Connection failed. Start the server first.\n";
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    cout << "Connected to TCP server successfully!\n";

    while (true)
    {
        cout << "\n===== FILE TRANSFER MENU =====\n";
        cout << "1. Audio File Transfer\n";
        cout << "2. Video File Transfer\n";
        cout << "3. Exit\n";
        cout << "Enter your choice: ";

        string choice;
        getline(cin, choice);

        if (choice == "3")
        {
            sendLine(clientSocket, "EXIT");
            break;
        }

        string fileType;

        if (choice == "1")
            fileType = "AUDIO";
        else if (choice == "2")
            fileType = "VIDEO";
        else
        {
            cout << "Invalid choice. Try again.\n";
            continue;
        }

        string fileName;

        cout << "Enter filename: ";
        getline(cin, fileName);

        if (!validFileName(fileName))
        {
            cout << "Enter a valid filename.\n";
            continue;
        }

        string outputName = "received_" + fileName;

        // Create output file before requesting transfer
        ofstream outputFile(outputName, ios::binary);

        if (!outputFile)
        {
            cout << "Cannot create output file.\n";
            continue;
        }

        // Send file request
        string request = fileType + "|" + fileName;

        if (!sendLine(clientSocket, request))
        {
            cout << "Request sending failed.\n";
            outputFile.close();
            break;
        }

        // Receive status
        char status;

        if (!recvAll(clientSocket, &status, 1))
        {
            cout << "Server connection lost.\n";
            outputFile.close();
            break;
        }

        if (status == 0)
        {
            string errorMessage;

            if (recvLine(clientSocket, errorMessage))
                cout << "Server: " << errorMessage << "\n";
            else
                cout << "Server connection lost.\n";

            outputFile.close();
            continue;
        }

        // Receive file size
        char sizeBuffer[8];

        if (!recvAll(clientSocket, sizeBuffer, 8))
        {
            cout << "Could not receive file size.\n";
            outputFile.close();
            break;
        }

        uint64_t fileSize = decodeSize(sizeBuffer);

        cout << "\nFile size: " << fileSize << " bytes\n";
        cout << "Receiving " << fileType << " file...\n";

        // Receive file data
        char buffer[BUFFER_SIZE];
        uint64_t totalReceived = 0;
        bool transferOK = true;

        while (totalReceived < fileSize)
        {
            uint64_t remaining = fileSize - totalReceived;

            int bytesToReceive = (remaining < BUFFER_SIZE)
                ? (int)remaining : BUFFER_SIZE;

            if (!recvAll(clientSocket, buffer, bytesToReceive))
            {
                cout << "File receiving failed.\n";
                transferOK = false;
                break;
            }

            outputFile.write(buffer, bytesToReceive);

            if (!outputFile)
            {
                cout << "File writing failed.\n";
                transferOK = false;
                break;
            }

            totalReceived += bytesToReceive;
        }

        outputFile.close();

        if (transferOK && totalReceived == fileSize)
        {
            cout << "\nFile transferred successfully!\n";
            cout << "Saved as: " << outputName << "\n";
            cout << "Total bytes received: "
                 << totalReceived << "\n";
        }
        else
        {
            cout << "File transfer incomplete.\n";
            break;
        }
    }

    closesocket(clientSocket);
    WSACleanup();

    cout << "\nClient disconnected.\n";

    return 0;
}
*/