
#include <graphics.h>
#include <iostream.h>
#include <conio.h>

int main()
{
    int gd = DETECT, gm;
    initgraph(&gd, &gm, "C:\\TURBOC3\\BGI");

    int n, i;
    int bits[20];

    cout << "Enter number of bits (1-20): ";
    cin >> n;

    if (n < 1 || n > 20)
    {
        cout << "Invalid number of bits!";
        getch();
        closegraph();
        return 0;
    }

    cout << "Enter bits (0 and 1): ";

    for (i = 0; i < n; i++)
    {
        cin >> bits[i];

        if (bits[i] != 0 && bits[i] != 1)
        {
            cout << "Invalid bit! Enter only 0 or 1.";
            getch();
            closegraph();
            return 0;
        }
    }

    int x = 50;
    int high = 150;
    int low = 200;
    int width = 60;

    line(30, 200, 700, 200);

    for (i = 0; i < n; i++)
    {
        char ch[2];
        ch[0] = bits[i] + '0';
        ch[1] = '\0';

        outtextxy(x + 20, 270, ch);
        x += width;
    }

    x = 50;
    int prevY = low;

    for (i = 0; i < n; i++)
    {
        int currentY;

        if (bits[i] == 1)
            currentY = high;
        else
            currentY = low;

        if (i == 0)
            line(x, low, x, currentY);
        else if (currentY != prevY)
            line(x, currentY, x, prevY);

        line(x, currentY, x + width, currentY);

        prevY = currentY;
        x += width;
    }

    getch();
    closegraph();

    return 0;
}
