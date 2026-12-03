#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_ADDRESS 0x3C // alt 0x3D

#ifndef LED_BUILTIN
#define LED_BUILTIN 2
#endif

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

enum Mood
{
    MOOD_HAPPY,
    MOOD_ANGRY,
    MOOD_NEUTRAL,
    MOOD_MUSIC_BOOSTED,
    MOOD_SLEEPING,
    MOOD_COUNT
};

Mood currentMood = MOOD_NEUTRAL;
unsigned long lastMoodChange = 0;
unsigned long lastAnimTick = 0;
const unsigned long MOOD_INTERVAL_MS = 15000;
const unsigned long ANIM_INTERVAL_MS = 140;

int animFrame = 0;
bool ledState = false;

void drawMusicNote(int x, int y)
{
    display.fillCircle(x, y + 7, 2, SSD1306_WHITE);
    display.drawFastVLine(x + 2, y, 8, SSD1306_WHITE);
    display.drawLine(x + 2, y, x + 5, y + 2, SSD1306_WHITE);
    display.drawLine(x + 2, y + 2, x + 5, y + 4, SSD1306_WHITE);
}

void drawPixelZ(int x, int y, int scale = 1)
{
    int w = 4 * scale;
    display.fillRect(x, y, w, scale, SSD1306_WHITE);
    for (int i = 1; i < w - 1; i++)
    {
        display.fillRect(x + w - 1 - i, y + i, scale, scale, SSD1306_WHITE);
    }
    display.fillRect(x, y + w - scale, w, scale, SSD1306_WHITE);
}

void drawNeutralEyes()
{
    // Periodic blink every ~22 frames, plus subtle pupil glance
    bool blinking = ((animFrame % 24) == 22 || (animFrame % 24) == 23);
    int lookX = 0;
    int phase = (animFrame / 12) % 4;
    if (phase == 1)
        lookX = -2;
    else if (phase == 3)
        lookX = 2;

    int leftX = 28 + lookX;
    int rightX = 76 + lookX;
    int eyeY = 20;
    int w = 24;
    int h = 24;

    // Subtle top brows
    display.fillRect(leftX + 5, eyeY - 6, 14, 2, SSD1306_WHITE);
    display.fillRect(rightX + 5, eyeY - 6, 14, 2, SSD1306_WHITE);

    if (blinking)
    {
        // Closed eyelid line
        display.fillRoundRect(leftX, eyeY + 10, w, 4, 2, SSD1306_WHITE);
        display.fillRoundRect(rightX, eyeY + 10, w, 4, 2, SSD1306_WHITE);
    }
    else
    {
        // Open pixel eyes
        display.fillRoundRect(leftX, eyeY, w, h, 4, SSD1306_WHITE);
        display.fillRoundRect(rightX, eyeY, w, h, 4, SSD1306_WHITE);

        // Highlight cutouts that shift subtly with lookX
        display.fillRect(leftX + 13 + lookX / 2, eyeY + 4, 5, 5, SSD1306_BLACK);
        display.fillRect(rightX + 13 + lookX / 2, eyeY + 4, 5, 5, SSD1306_BLACK);
    }

    // Cheek dashes
    display.fillRect(leftX - 2, eyeY + 28, 12, 2, SSD1306_WHITE);
    display.fillRect(rightX + 14, eyeY + 28, 12, 2, SSD1306_WHITE);

    // Center mouth dot
    display.fillRect(62, 38, 4, 4, SSD1306_WHITE);
}

void drawHappyEyes()
{
    // Cheerful bounce + gentle brow hop
    int bounce = (animFrame % 4 < 2) ? 0 : -2;
    int browHop = (animFrame % 8 < 4) ? 0 : -1;

    int leftX = 26;
    int rightX = 74;
    int eyeY = 28 + bounce;

    // Upward-tilted brows
    for (int i = 0; i < 14; i++)
    {
        int yOff = i / 3 + browHop;
        display.fillRect(leftX + 3 + i, eyeY - 10 - yOff, 2, 3, SSD1306_WHITE);
        display.fillRect(rightX + 14 - i, eyeY - 10 - yOff, 2, 3, SSD1306_WHITE);
    }

    // Cheerful ^ ^ arcs
    for (int t = 0; t < 4; t++)
    {
        display.drawCircle(leftX + 14, eyeY + 10, 12 - t, SSD1306_WHITE);
        display.drawCircle(rightX + 14, eyeY + 10, 12 - t, SSD1306_WHITE);
    }
    display.fillRect(leftX, eyeY + 10, 30, 16, SSD1306_BLACK);
    display.fillRect(rightX, eyeY + 10, 30, 16, SSD1306_BLACK);

    // Blush bars (pulse slightly in width)
    int blushExtra = (animFrame % 6 < 3) ? 0 : 2;
    display.fillRoundRect(leftX + 2 - blushExtra / 2, eyeY + 14, 22 + blushExtra, 6, 2, SSD1306_WHITE);
    display.fillRoundRect(rightX + 4 - blushExtra / 2, eyeY + 14, 22 + blushExtra, 6, 2, SSD1306_WHITE);

    // Center mouth dot
    display.fillRect(62, 38 + bounce / 2, 4, 4, SSD1306_WHITE);
}

void drawAngryEyes()
{
    // Tense jitter / micro-shake
    int jitterX = ((animFrame % 2) == 0) ? -1 : 1;
    int jitterY = ((animFrame % 4) == 0) ? -1 : 0;

    int leftX = 26 + jitterX;
    int rightX = 74 - jitterX;
    int eyeY = 22 + jitterY;

    // Sharp inward-slanted eyebrows
    for (int i = 0; i < 18; i++)
    {
        int ySlant = i / 2;
        display.fillRect(leftX + 2 + i, eyeY - 8 + ySlant, 2, 3, SSD1306_WHITE);
        display.fillRect(rightX + 19 - i, eyeY - 8 + ySlant, 2, 3, SSD1306_WHITE);
    }

    // Intense narrowed eyes
    display.fillRoundRect(leftX + 2, eyeY + 4, 24, 18, 4, SSD1306_WHITE);
    display.fillRoundRect(rightX + 2, eyeY + 4, 24, 18, 4, SSD1306_WHITE);

    // Cut top-inner corner for angry glare
    display.fillTriangle(leftX + 14, eyeY + 4, leftX + 26, eyeY + 4, leftX + 26, eyeY + 12, SSD1306_BLACK);
    display.fillTriangle(rightX + 2, eyeY + 4, rightX + 14, eyeY + 4, rightX + 2, eyeY + 12, SSD1306_BLACK);

    // Glare highlight cutouts
    display.fillRect(leftX + 8, eyeY + 8, 4, 4, SSD1306_BLACK);
    display.fillRect(rightX + 16, eyeY + 8, 4, 4, SSD1306_BLACK);

    // Lower accents
    display.fillRect(leftX, eyeY + 26, 16, 2, SSD1306_WHITE);
    display.fillRect(rightX + 12, eyeY + 26, 16, 2, SSD1306_WHITE);

    // Firm center dot
    display.fillRect(62, 40, 4, 4, SSD1306_WHITE);
}

void drawMusicBoostedEyes()
{
    int beat = animFrame % 4;
    int bob = (beat == 0 || beat == 1) ? -2 : 1;
    int leftX = 28;
    int rightX = 76;
    int eyeY = 22 + bob;

    // Tilted brows
    display.fillRect(leftX + 4, eyeY - 7, 12, 3, SSD1306_WHITE);
    display.fillRect(rightX + 8, eyeY - 7, 12, 3, SSD1306_WHITE);

    // Wide energetic eyes
    display.fillRoundRect(leftX, eyeY, 24, 22, 5, SSD1306_WHITE);
    display.fillRoundRect(rightX, eyeY, 24, 22, 5, SSD1306_WHITE);

    // Sparkle cutouts inside eyes
    display.fillRect(leftX + 5, eyeY + 6, 4, 4, SSD1306_BLACK);
    display.fillRect(leftX + 13, eyeY + 5, 6, 6, SSD1306_BLACK);
    display.fillRect(rightX + 5, eyeY + 6, 4, 4, SSD1306_BLACK);
    display.fillRect(rightX + 13, eyeY + 5, 6, 6, SSD1306_BLACK);

    // Pumping bass/equalizer bars underneath
    int barH = (beat == 0) ? 7 : (beat == 1) ? 5
                             : (beat == 2)   ? 3
                                             : 5;
    display.fillRect(leftX, eyeY + 25, 24, barH, SSD1306_WHITE);
    display.fillRect(rightX, eyeY + 25, 24, barH, SSD1306_WHITE);

    // Floating notes drifting and bobbing
    int noteDrift = (animFrame % 8) - 4;
    drawMusicNote(10, 14 + noteDrift / 2);
    drawMusicNote(18, 42 - noteDrift / 2);
    drawMusicNote(106, 12 - noteDrift / 2);
    drawMusicNote(112, 40 + noteDrift / 2);

    // Center mouth dot
    display.fillRect(62, 38 + bob / 2, 4, 4, SSD1306_WHITE);
}

void drawSleepingEyes()
{
    // Slow, calm breathing motion
    int breath = (animFrame % 12 < 6) ? 0 : 1;
    int leftX = 26;
    int rightX = 74;
    int eyeY = 30 + breath;

    // Relaxed brows
    display.fillRect(leftX + 2, eyeY - 12, 16, 2, SSD1306_WHITE);
    display.fillRect(rightX + 10, eyeY - 12, 16, 2, SSD1306_WHITE);

    // Closed peaceful eyelids
    display.fillRoundRect(leftX, eyeY, 26, 4, 2, SSD1306_WHITE);
    display.fillRoundRect(rightX, eyeY, 26, 4, 2, SSD1306_WHITE);

    // Outer lash ticks
    display.fillRect(leftX - 3, eyeY + 1, 3, 2, SSD1306_WHITE);
    display.fillRect(rightX + 26, eyeY + 1, 3, 2, SSD1306_WHITE);

    // Soft lower cheek pads
    display.fillRoundRect(leftX + 3, eyeY + 10, 20, 5, 2, SSD1306_WHITE);
    display.fillRoundRect(rightX + 3, eyeY + 10, 20, 5, 2, SSD1306_WHITE);

    // Rising 'z's
    int zRise = (animFrame % 8);
    drawPixelZ(102, 26 - zRise, 1);
    drawPixelZ(109, 18 - zRise, 1);
    drawPixelZ(116, 10 - zRise, 1);

    // Center mouth dot
    display.fillRect(62, 38 + breath, 4, 4, SSD1306_WHITE);
}

void renderCurrentMood()
{
    display.clearDisplay();

    switch (currentMood)
    {
    case MOOD_HAPPY:
        drawHappyEyes();
        break;
    case MOOD_ANGRY:
        drawAngryEyes();
        break;
    case MOOD_NEUTRAL:
        drawNeutralEyes();
        break;
    case MOOD_MUSIC_BOOSTED:
        drawMusicBoostedEyes();
        break;
    case MOOD_SLEEPING:
        drawSleepingEyes();
        break;
    default:
        drawNeutralEyes();
        break;
    }

    display.display();
}

const char *moodName(Mood m)
{
    switch (m)
    {
    case MOOD_HAPPY:
        return "Happy";
    case MOOD_ANGRY:
        return "Angry";
    case MOOD_NEUTRAL:
        return "Neutral";
    case MOOD_MUSIC_BOOSTED:
        return "Music boosted";
    case MOOD_SLEEPING:
        return "Sleeping";
    default:
        return "Unknown";
    }
}

void pickRandomMood()
{
    Mood nextMood;
    do
    {
        nextMood = static_cast<Mood>(random(MOOD_COUNT));
    } while (nextMood == currentMood && MOOD_COUNT > 1);

    currentMood = nextMood;
    animFrame = 0; // Start each mood's animation cleanly from frame 0
    Serial.print("New mood: ");
    Serial.println(moodName(currentMood));
}

void setup()
{
    Serial.begin(115200);
    Wire.begin(21, 22);
    pinMode(LED_BUILTIN, OUTPUT);

    if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDRESS))
    {
        Serial.println("OLED not found!");
        for (;;)
            ;
    }

    randomSeed(analogRead(34) ^ micros());

    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(12, 28);
    display.println("Booting Moods...");
    display.display();
    delay(800);

    pickRandomMood();
    renderCurrentMood();
    lastMoodChange = millis();
    lastAnimTick = millis();
}

void loop()
{
    unsigned long now = millis();

    if (now - lastAnimTick >= ANIM_INTERVAL_MS)
    {
        lastAnimTick = now;
        animFrame++;

        if (animFrame % 4 == 0)
        {
            ledState = !ledState;
            digitalWrite(LED_BUILTIN, ledState ? HIGH : LOW);
        }

        renderCurrentMood();
    }

    if (now - lastMoodChange >= MOOD_INTERVAL_MS)
    {
        lastMoodChange = now;
        pickRandomMood();
        renderCurrentMood();
    }
}