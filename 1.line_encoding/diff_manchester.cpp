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
    int low = 250; 
    int axis = 200; 
    int width = 60; 
    int half = width / 2; 
    line(30, axis, 700, axis); 
    int temp = x; 
    for(i = 0; i < n; i++){ 
        char ch[2]; 
        ch[0] = bits[i] + '0'; 
        ch[1] = '\0'; 
        outtextxy(temp + 20, 270, ch); 
        temp += width; 
    } 
    int currentY = high; 
    int prevEnd = currentY; 
    for(i = 0; i < n; i++){ 
        if(i == 0){ 
            line(x, axis, x, currentY); 
        } 
        if(bits[i] == 0){ 
            if(currentY == high) 
                currentY = low; 
            else 
                currentY = high; 
        } 
        if(i == 0 || currentY != prevEnd){ 
            line(x, prevEnd, x, currentY); 
        } 
        line(x, currentY, x + half, currentY); 
        int firstHalf = currentY; 
        if(currentY == high) 
            currentY = low; 
        else 
            currentY = high; 
        line(x + half, firstHalf, x + half, currentY); 
        line(x + half, currentY, x + width, currentY); 
        prevEnd = currentY; 
        x += width; 
    } 
    line(x, prevEnd, x, axis); 
    getch(); 
closegraph(); 
return 0; 
} 