#include <graphics.h> 
#include <iostream.h> 
#include <conio.h> 
int main(){ 
    int gd = DETECT, gm; 
    initgraph(&gd, &gm, "C:\\TURBOC3\\BGI"); 
    int n, i; 
    int bits[20]; 
    cout << "Enter number of bits (1-20): "; 
    cin >> n; 
    if(n < 1 || n > 20){ 
        cout << "Invalid number of bits!"; 
        getch(); 
        closegraph(); 
        return 0; 
    } 
    cout << "Enter bits (0 and 1): "; 
    for(i = 0; i < n; i++){ 
        cin >> bits[i]; 
        if(bits[i] != 0 && bits[i] != 1){ 
            cout << "Invalid bit! Enter only 0 or 1."; 
            getch(); 
            closegraph(); 
            return 0; 
        } 
    } 
    int x = 50; 
    int high = 150; 
    int zero = 200; 
    int low = 250; 
    int width = 60; 
    int currentY = zero; 
    int prevY = zero; 
    int lastMark = 0; 
    line(30, zero, 700, zero); 
    for(i = 0; i < n; i++){ 
        char ch[2]; 
        ch[0] = bits[i] + '0'; 
        ch[1] = '\0'; 
        outtextxy(x + 20, 280, ch); 
        x += width; 
    } 
    x = 50; 
    for(i = 0; i < n; i++){ 
        if(bits[i] == 1){ 
            if(lastMark == 0){ 
                currentY = high; 
                lastMark = 1; 
            } 
            else if(lastMark == 1){ 
                currentY = low; 
                lastMark = -1; 
            } 
            else{ 
                currentY = high; 
                lastMark = 1; 
            } 
        } 
        else{ 
            currentY = zero; 
        } 
        if(currentY != prevY) 
            line(x, prevY, x, currentY); 
        line(x, currentY, x + width, currentY); 
        prevY = currentY; 
        x += width; 
    } 
    getch(); 
    closegraph(); 
    return 0; 
} 