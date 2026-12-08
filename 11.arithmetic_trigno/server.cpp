
/*
EXPERIMENT 11:
Arithmetic and Trigonometry Calculators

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
2. Select Npcap Loopback Adapter if using the same computer.
3. Start capturing packets.
4. Run the server and client.
5. Perform arithmetic and trigonometry calculations.
6. Apply this display filter:
tcp.port == 5001
*/
server.cpp
/*

#include <iostream>
#include <string>
#include <sstream>
#include <iomanip>
#include <cmath>
#include <winsock2.h>
#include <ws2tcpip.h>

using namespace std;

#define PORT 5001

// Send all bytes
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

// Send a line
bool sendLine(SOCKET s, const string& msg)
{
    string data = msg + "\n";
    return sendAll(s, data.c_str(), (int)data.size());
}

// Receive a line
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

// Arithmetic calculator
void arithmetic(SOCKET client)
{
    string request;

    if (!recvLine(client, request))
        return;

    double a, b, result;
    char op;

    istringstream input(request);

    if (!(input >> a >> op >> b))
    {
        sendLine(client, "Invalid arithmetic expression.");
        return;
    }

    switch (op)
    {
        case '+':
            result = a + b;
            break;

        case '-':
            result = a - b;
            break;

        case '*':
            result = a * b;
            break;

        case '/':
            if (b == 0)
            {
                sendLine(client, "Error: Division by zero.");
                return;
            }

            result = a / b;
            break;

        default:
            sendLine(client, "Invalid operator.");
            return;
    }

    ostringstream output;
    output << fixed << setprecision(4) << "Result = " << result;

    sendLine(client, output.str());
}

// Trigonometry calculator
void trigonometry(SOCKET client)
{
    string request;

    if (!recvLine(client, request))
        return;

    string function;
    double angle;

    istringstream input(request);

    if (!(input >> function >> angle))
    {
        sendLine(client, "Invalid trigonometry input.");
        return;
    }

    const double PI = acos(-1.0);

    // Convert degrees into radians
    double radians = angle * PI / 180.0;

    double result;

    if (function == "sin")
    {
        result = sin(radians);
    }
    else if (function == "cos")
    {
        result = cos(radians);
    }
    else if (function == "tan")
    {
        if (abs(cos(radians)) < 1e-12)
        {
            sendLine(client, "Tangent is undefined for this angle.");
            return;
        }

        result = tan(radians);
    }
    else
    {
        sendLine(client, "Invalid function. Use sin, cos or tan.");
        return;
    }

    ostringstream output;
    output << fixed << setprecision(4) << "Result = " << result;

    sendLine(client, output.str());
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

    // Bind
    if (bind(server, (sockaddr*)&serverAddress,
             sizeof(serverAddress)) == SOCKET_ERROR)
    {
        cout << "Bind failed." << endl;
        closesocket(server);
        WSACleanup();
        return 1;
    }

    // Listen
    if (listen(server, 5) == SOCKET_ERROR)
    {
        cout << "Listen failed." << endl;
        closesocket(server);
        WSACleanup();
        return 1;
    }

    cout << "Calculator Server Started..." << endl;
    cout << "Waiting for client..." << endl;

    sockaddr_in clientAddress{};
    int clientLength = sizeof(clientAddress);

    // Accept connection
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

    cout << "Client connected!" << endl;

    // Process client requests
    while (true)
    {
        string command;

        if (!recvLine(client, command))
            break;

        if (command == "ARITHMETIC")
        {
            arithmetic(client);
        }
        else if (command == "TRIG")
        {
            trigonometry(client);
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
#include <string>
#include <winsock2.h>
#include <ws2tcpip.h>

using namespace std;

#define PORT 5001

// Change IP address for another computer
#define SERVER_IP "127.0.0.1"

// Send all bytes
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

// Send a line
bool sendLine(SOCKET s, const string& msg)
{
    string data = msg + "\n";
    return sendAll(s, data.c_str(), (int)data.size());
}

// Receive a line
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

// Arithmetic calculator
void arithmetic(SOCKET client)
{
    double a, b;
    char op;

    cout << "Enter first number: ";
    cin >> a;

    cout << "Enter operator (+, -, *, /): ";
    cin >> op;

    cout << "Enter second number: ";
    cin >> b;

    // Send command
    if (!sendLine(client, "ARITHMETIC"))
        return;

    // Send expression
    string request = to_string(a) + " " +
                     string(1, op) + " " +
                     to_string(b);

    if (!sendLine(client, request))
        return;

    string response;

    if (recvLine(client, response))
        cout << "Server Response: " << response << endl;
    else
        cout << "Connection lost." << endl;
}

// Trigonometry calculator
void trigonometry(SOCKET client)
{
    string function;
    double angle;

    cout << "Enter function (sin/cos/tan): ";
    cin >> function;

    cout << "Enter angle in degrees: ";
    cin >> angle;

    // Send command
    if (!sendLine(client, "TRIG"))
        return;

    // Send function and angle
    string request = function + " " + to_string(angle);

    if (!sendLine(client, request))
        return;

    string response;

    if (recvLine(client, response))
        cout << "Server Response: " << response << endl;
    else
        cout << "Connection lost." << endl;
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

    // Convert server IP
    if (inet_pton(AF_INET, SERVER_IP,
                  &serverAddress.sin_addr) != 1)
    {
        cout << "Invalid server IP." << endl;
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

    cout << "Connected to Calculator Server!" << endl;

    int choice;

    while (true)
    {
        cout << "\n===== TCP CALCULATOR =====" << endl;
        cout << "1. Arithmetic Calculator" << endl;
        cout << "2. Trigonometry Calculator" << endl;
        cout << "3. Exit" << endl;

        cout << "Enter your choice: ";
        cin >> choice;

        if (choice == 1)
        {
            arithmetic(client);
        }
        else if (choice == 2)
        {
            trigonometry(client);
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