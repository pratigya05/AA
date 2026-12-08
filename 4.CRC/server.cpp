
/*
EXPERIMENT 4:
Error Detection using CRC (Cyclic Redundancy Check)

8-bit ASCII + TCP Client-Server Communication

GENERATOR:
1101

COMPILE COMMAND:
g++ server.cpp -o server.exe -lws2_32
g++ client.cpp -o client.exe -lws2_32

RUN COMMAND:
.\server.exe
.\client.exe

IMPORTANT:
Start server before running client.
Server listens on TCP port 8081.

WIRESHARK:
1. Select Npcap Loopback Adapter.
2. Start capturing packets.
3. Apply filter: tcp.port == 8081
4. Run server first, then client.
*/
server.cpp
/*
#include <iostream>
#include <string>
#include <winsock2.h>

using namespace std;

const string generator = "1101";

// Perform modulo-2 division
string calculateRemainder(string codeword) {

    int n = generator.length();

    for (int i = 0;
         i <= (int)codeword.length() - n; i++) {

        if (codeword[i] == '1') {

            for (int j = 0; j < n; j++) {

                codeword[i + j] =
                    (codeword[i + j] == generator[j])
                    ? '0' : '1';
            }
        }
    }

    return codeword.substr(
        codeword.length() - (n - 1)
    );
}

// Check whether input contains only binary digits
bool isBinary(string data) {

    for (char bit : data) {

        if (bit != '0' && bit != '1')
            return false;
    }

    return true;
}

// Receive one complete line
bool receiveLine(SOCKET s, string& message) {

    message.clear();
    char ch;

    while (true) {

        int bytes = recv(s, &ch, 1, 0);

        if (bytes <= 0)
            return false;

        if (ch == '\n')
            return true;

        message += ch;

        if (message.length() > 200)
            return false;
    }
}

// Send complete message
bool sendLine(SOCKET s, const string& message) {

    string data = message + "\n";
    int total = 0;

    while (total < (int)data.length()) {

        int sent = send(s, data.c_str() + total,
                        (int)data.length() - total, 0);

        if (sent <= 0)
            return false;

        total += sent;
    }

    return true;
}

int main() {

    WSADATA wsa;
    SOCKET serverSocket, clientSocket;

    sockaddr_in server = {};
    sockaddr_in client = {};

    // Initialize Winsock
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {

        cout << "Winsock initialization failed!";
        return 1;
    }

    // Create TCP socket
    serverSocket = socket(AF_INET, SOCK_STREAM, 0);

    if (serverSocket == INVALID_SOCKET) {

        cout << "Socket creation failed!";

        WSACleanup();
        return 1;
    }

    // Configure server address
    server.sin_family = AF_INET;
    server.sin_addr.s_addr = INADDR_ANY;
    server.sin_port = htons(8081);

    // Bind socket
    if (bind(serverSocket, (sockaddr*)&server,
             sizeof(server)) == SOCKET_ERROR) {

        cout << "Binding failed!";

        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    // Listen for connection
    if (listen(serverSocket, 1) == SOCKET_ERROR) {

        cout << "Listen failed!";

        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    cout << "CRC Server Started..." << endl;
    cout << "Waiting for client connection..." << endl;

    int clientSize = sizeof(client);

    // Accept client
    clientSocket = accept(serverSocket,
                          (sockaddr*)&client,
                          &clientSize);

    if (clientSocket == INVALID_SOCKET) {

        cout << "Client connection failed!";

        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    cout << "\nClient connected successfully!" << endl;
    cout << "Generator Polynomial: "
         << generator << endl;

    // Receive and verify frames
    while (true) {

        string receivedCodeword;

        if (!receiveLine(clientSocket, receivedCodeword)) {
            break;
        }

        cout << "\nReceived Codeword: "
             << receivedCodeword << endl;

        // Validate length
        if (receivedCodeword.length() != 11) {

            cout << "Invalid codeword length!" << endl;

            sendLine(clientSocket, "ERROR: Invalid frame length.");
            continue;
        }

        // Validate binary data
        if (!isBinary(receivedCodeword)) {

            cout << "Invalid binary data!" << endl;

            sendLine(clientSocket, "ERROR: Invalid binary frame.");
            continue;
        }

        // Calculate receiver-side CRC remainder
        string remainder =
            calculateRemainder(receivedCodeword);

        cout << "CRC Remainder: "
             << remainder << endl;

        // Check remainder
        if (remainder == "000") {

            cout << "No error detected!" << endl;

            // Extract original 8-bit data
            string dataBits = receivedCodeword.substr(0, 8);

            int asciiValue = 0;

            for (char bit : dataBits) {
                asciiValue = asciiValue * 2 + (bit - '0');
            }

            cout << "Recovered ASCII Bits: "
                 << dataBits << endl;

            cout << "ASCII Value: "
                 << asciiValue << endl;

            cout << "Recovered Character: "
                 << char(asciiValue) << endl;

            cout << "Data accepted successfully!" << endl;

            // Send acknowledgement
            if (!sendLine(clientSocket,
                          "ACK: No error detected. Data accepted.")) {
                cout << "Acknowledgement failed!" << endl;
            }

            break;
        }

        else {

            cout << "Error detected in received data!" << endl;
            cout << "Requesting retransmission..." << endl;

            // CRC detects error; sender retransmits original frame
            if (!sendLine(clientSocket,
                          "ERROR: CRC mismatch. Retransmission required.")) {
                cout << "Error response failed!" << endl;
                break;
            }
        }
    }

    // Close sockets
    closesocket(clientSocket);
    closesocket(serverSocket);

    WSACleanup();

    return 0;
}
*/
client.cpp
/*
#include <iostream>
#include <string>
#include <vector>
#include <winsock2.h>

using namespace std;

const string generator = "1101";

// Perform modulo-2 division and return CRC remainder
string calculateCRC(string data) {

    int n = generator.length();

    // Append zeros equal to generator degree
    string dividend = data + string(n - 1, '0');

    for (int i = 0; i <= (int)dividend.length() - n; i++) {

        if (dividend[i] == '1') {

            for (int j = 0; j < n; j++) {

                dividend[i + j] =
                    (dividend[i + j] == generator[j])
                    ? '0' : '1';
            }
        }
    }

    return dividend.substr(dividend.length() - (n - 1));
}

// Convert character into 8-bit binary
string toBinary(unsigned char ch) {

    string binary = "";

    for (int i = 7; i >= 0; i--) {
        binary += ((ch >> i) & 1) ? '1' : '0';
    }

    return binary;
}

// Send complete message
bool sendLine(SOCKET s, const string& message) {

    string data = message + "\n";
    int total = 0;

    while (total < (int)data.length()) {

        int sent = send(s, data.c_str() + total,
                        (int)data.length() - total, 0);

        if (sent <= 0)
            return false;

        total += sent;
    }

    return true;
}

// Receive one complete line
bool receiveLine(SOCKET s, string& message) {

    message.clear();
    char ch;

    while (true) {

        int bytes = recv(s, &ch, 1, 0);

        if (bytes <= 0)
            return false;

        if (ch == '\n')
            return true;

        message += ch;

        if (message.length() > 200)
            return false;
    }
}

int main() {

    WSADATA wsa;
    SOCKET clientSocket;
    sockaddr_in server = {};

    // Initialize Winsock
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cout << "Winsock initialization failed!";
        return 1;
    }

    // Create TCP socket
    clientSocket = socket(AF_INET, SOCK_STREAM, 0);

    if (clientSocket == INVALID_SOCKET) {

        cout << "Socket creation failed!";
        WSACleanup();
        return 1;
    }

    // Server configuration
    server.sin_family = AF_INET;
    server.sin_port = htons(8081);
    server.sin_addr.s_addr = inet_addr("127.0.0.1");

    cout << "CRC Client Started!" << endl;

    // Connect to server
    if (connect(clientSocket, (sockaddr*)&server,
                sizeof(server)) == SOCKET_ERROR) {

        cout << "Connection failed! Start server first.";

        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    cout << "Connected to server successfully!" << endl;

    // Take character input
    char character;

    cout << "\nEnter a character: ";
    cin >> character;

    // Convert character to 8-bit ASCII
    string data = toBinary(
        static_cast<unsigned char>(character)
    );

    cout << "\nCharacter: " << character << endl;
    cout << "ASCII Value: "
         << (int)(unsigned char)character << endl;

    cout << "8-bit ASCII Data: "
         << data << endl;

    cout << "Generator: "
         << generator << endl;

    // Calculate CRC
    string crc = calculateCRC(data);

    cout << "CRC Bits: " << crc << endl;

    // Append CRC to original data
    string originalCodeword = data + crc;

    cout << "Generated CRC Codeword: "
         << originalCodeword << endl;

    // Copy codeword for transmission
    string transmittedCodeword = originalCodeword;

    // Introduce optional error
    char choice;

    cout << "\nDo you want to introduce an error? (y/n): ";
    cin >> choice;

    if (choice == 'y' || choice == 'Y') {

        int position;

        cout << "Enter error position (1 to 11, from left): ";
        cin >> position;

        if (position < 1 || position > 11) {

            cout << "Invalid position!";

            closesocket(clientSocket);
            WSACleanup();
            return 1;
        }

        // Flip the selected bit
        int index = position - 1;

        transmittedCodeword[index] =
            transmittedCodeword[index] == '0' ? '1' : '0';

        cout << "Modified Codeword: "
             << transmittedCodeword << endl;
    }

    // Send transmitted codeword
    if (!sendLine(clientSocket, transmittedCodeword)) {

        cout << "Sending failed!";

        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    cout << "\nCodeword sent to server!" << endl;

    // Receive server response
    string response;

    if (!receiveLine(clientSocket, response)) {

        cout << "Server response not received!";

        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    cout << "\nServer Response: "
         << response << endl;

    // If error is detected, retransmit original data
    if (response.find("ERROR") == 0) {

        cout << "\nRetransmitting original codeword..." << endl;

        if (!sendLine(clientSocket, originalCodeword)) {

            cout << "Retransmission failed!";

            closesocket(clientSocket);
            WSACleanup();
            return 1;
        }

        // Receive acknowledgement
        if (receiveLine(clientSocket, response)) {

            cout << "Server Response: "
                 << response << endl;
        }
    }

    cout << "\nCommunication completed!" << endl;

    // Close connection
    closesocket(clientSocket);
    WSACleanup();

    return 0;
}
*/