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
    int x = 20; 
    int high = 150; 
    int low = 250; 
    int width = 30; 
    int half = width / 2; 
    line(10, 200, 630, 200); 
    int temp = x; 
    for(i = 0; i < n; i++){ 
        char ch[2]; 
        ch[0] = bits[i] + '0'; 
        ch[1] = '\0'; 
        outtextxy(temp + 10, 270, ch); 
        temp += width; 
    } 
    int startY, endY; 
    int prevEnd = -1; 
    for(i = 0; i < n; i++){ 
        if(bits[i] == 0){ 
            startY = high; 
            endY = low; 
        } 
        else{ 
            startY = low; 
            endY = high; 
        } 
        if(i == 0){ 
            line(x, 200, x, startY); 
        } 
        else{ 
            if(prevEnd != startY) 
                line(x, prevEnd, x, startY); 
        } 
        line(x, startY, x + half, startY); 
        line(x + half, startY, x + half, endY); 
        line(x + half, endY, x + width, endY); 
        prevEnd = endY; 
        x += width; 
    } 
    line(x, prevEnd, x, 200); 
    getch(); 
    closegraph(); 
    return 0; 
} 