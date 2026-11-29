#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

// Ghost position and movement variables (reduced speeds for a slower glide)
float ghostX = 40.0;
float ghostY = 10.0;
float velocityX = 0.6; // Slower X speed
float velocityY = 0.5; // Slower Y speed

// Ghost dimensions
const int ghostW = 44;
const int ghostH = 48;

// Blink control variables
unsigned long lastBlinkTime = 0;
bool isBlinking = false;
unsigned long blinkDuration = 150; // How long the blink lasts in milliseconds

void setup()
{
    if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C))
    {
        // Try 0x3D if your display doesn't turn on
        for (;;)
            ;
    }
    display.clearDisplay();
    display.display();
}
// --- LARGE GHOST DRAWING FUNCTION WITH BLINK SUPPORT ---
void drawLargeGhost(int x, int y, int w, int h, bool blinking)
{
    int headRadius = w / 2;

    // Main Body
    display.fillCircle(x + headRadius, y + headRadius, headRadius, WHITE);
    display.fillRect(x, y + headRadius, w, h - headRadius, WHITE);

    // Wavy Skirt / Bottom Tentacles
    int skirtY = y + h;
    int numWaves = 4;
    int waveWidth = w / numWaves;
    for (int wIdx = 0; wIdx < numWaves; wIdx++)
    {
        int wx = x + (wIdx * waveWidth);
        display.fillTriangle(wx, skirtY, wx + (waveWidth / 2), skirtY - 5, wx + waveWidth, skirtY, BLACK);
    }

    // Face (Open or Blinking)
    if (!blinking)
    {
        // Normal Open Face
        display.fillCircle(x + (w * 0.3), y + 16, 3, BLACK); // Left eye
        display.fillCircle(x + (w * 0.7), y + 16, 3, BLACK); // Right eye
        display.fillCircle(x + (w * 0.5), y + 25, 2, BLACK); // Mouth
    }
    else
    {
        // Blinking Face (Horizontal lines for closed eyes)
        display.fillRect(x + (w * 0.22), y + 15, 6, 2, BLACK);
        display.fillRect(x + (w * 0.62), y + 15, 6, 2, BLACK);
        display.fillCircle(x + (w * 0.5), y + 25, 2, BLACK); // Mouth stays open slightly
    }
}

void loop()
{
    display.clearDisplay();

    // 1. Move the ghost position diagonally
    ghostX += velocityX;
    ghostY += velocityY;

    // 2. Bounce off the screen edges
    if (ghostX <= 0)
    {
        ghostX = 0;
        velocityX = -velocityX;
    }
    else if (ghostX >= SCREEN_WIDTH - ghostW)
    {
        ghostX = SCREEN_WIDTH - ghostW;
        velocityX = -velocityX;
    }

    if (ghostY <= 0)
    {
        ghostY = 0;
        velocityY = -velocityY;
    }
    else if (ghostY >= SCREEN_HEIGHT - ghostH)
    {
        ghostY = SCREEN_HEIGHT - ghostH;
        velocityY = -velocityY;
    }

    // 3. Handle random blinking timing
    unsigned long currentTime = millis();
    if (!isBlinking && (currentTime - lastBlinkTime > random(2500, 5000)))
    {
        isBlinking = true;
        lastBlinkTime = currentTime;
    }
    else if (isBlinking && (currentTime - lastBlinkTime > blinkDuration))
    {
        isBlinking = false;
        lastBlinkTime = currentTime; // Reset timer for the next blink interval
    }

    // 4. Draw the ghost at its current coordinates
    drawLargeGhost((int)ghostX, (int)ghostY, ghostW, ghostH, isBlinking);

    display.display();
    delay(25); // Frame delay for smooth, slow movement
}
