#include <SPI.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <avr/sleep.h>
#include <avr/power.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64

#define OLED_RESET     -1
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

const int buzzer = 8;
const int redPin = 9;
const int greenPin = 10;
const int bluePin = 11;

#define NOTE_C4  262
#define NOTE_D4  294
#define NOTE_E4  330
#define NOTE_F4  349
#define NOTE_G4  392
#define NOTE_A4  440
#define NOTE_AS4 466
#define NOTE_C5  523

int melody[] = {
  NOTE_C4, NOTE_C4, NOTE_D4, NOTE_C4, NOTE_F4, NOTE_E4,
  NOTE_C4, NOTE_C4, NOTE_D4, NOTE_C4, NOTE_G4, NOTE_F4,
  NOTE_C4, NOTE_C4, NOTE_C5, NOTE_A4, NOTE_F4, NOTE_E4, NOTE_D4,
  NOTE_AS4, NOTE_AS4, NOTE_A4, NOTE_F4, NOTE_G4, NOTE_F4
};

int durations[] = {
  4, 8, 4, 4, 4, 2,
  4, 8, 4, 4, 4, 2,
  4, 8, 4, 4, 4, 4, 2,
  4, 8, 4, 4, 4, 1
};

const int noteCount = sizeof(durations) / sizeof(durations[0]);

// LED brightness (0-255). Lower = less current.
const int LED_MAX = 80;

void setup() {
  // Turn off the ADC since this sketch never reads an analog pin
  power_adc_disable();

  pinMode(buzzer, OUTPUT);
  pinMode(redPin, OUTPUT);
  pinMode(greenPin, OUTPUT);
  pinMode(bluePin, OUTPUT);

  Wire.begin();
  Wire.setClock(400000); // faster I2C = shorter display update bursts

  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    // Don't spin forever burning battery if the OLED fails to init —
    // just go to sleep instead.
    shutDownEverything();
  }

  // Lower display contrast to cut its current draw a bit.
  display.ssd1306_command(SSD1306_SETCONTRAST);
  display.ssd1306_command(0x60);

  display.setTextColor(SSD1306_WHITE);
  display.setTextWrap(true);

  runBirthdaySequence();

  // Sequence is done — power everything down so the battery
  // isn't drained by an idle loop running forever.
  shutDownEverything();
}

void loop() {
  // Intentionally empty. The MCU is asleep after setup().
  // Press the reset button to replay the sequence.
}

// Lighter-weight delay that puts the CPU into idle sleep while
// waiting. Safe to use even while tone() is playing, since the
// hardware timer driving the buzzer keeps running in idle mode.
void idleDelay(unsigned long ms) {
  unsigned long start = millis();
  while (millis() - start < ms) {
    set_sleep_mode(SLEEP_MODE_IDLE);
    sleep_enable();
    sleep_cpu();
    sleep_disable();
  }
}

void runBirthdaySequence() {
  // 1. Opening Message
  display.clearDisplay();
  display.setCursor(0, 5);
  display.setTextSize(2);
  display.println(F(" Have the \n best day \n   ever! "));
  display.setCursor(0, 48);
  display.setTextSize(1);
  display.println(F(""));
  display.println(F(" You are amazing :)"));
  display.display();

  for (int i = 0; i < noteCount; i++) {
    int wait = 1000 / durations[i];

    // Flicker lights during the song (scaled to LED_MAX
    // instead of full HIGH to cut current draw)
    analogWrite(redPin,   random(0, 2) * LED_MAX);
    analogWrite(greenPin, random(0, 2) * LED_MAX);
    analogWrite(bluePin,  random(0, 2) * LED_MAX);

    tone(buzzer, melody[i], wait);

    int pauseBetweenNotes = wait * 15 / 10;
    idleDelay(pauseBetweenNotes);

    noTone(buzzer);
  }

  // 2. SONG OVER: Set candle to a warm fire orange (dimmed)
  analogWrite(redPin, LED_MAX);
  analogWrite(greenPin, LED_MAX * 35 / 255); // keep original ratio, scaled down
  analogWrite(bluePin, 0);

  // 3. 5-Second Countdown Loop (5... 4... 3... 2... 1...)
  for (int countdown = 5; countdown > 0; countdown--) {
    display.clearDisplay();
    display.setCursor(0, 5);
    display.setTextSize(1);
    display.println(F("   Think of a wish..."));
    display.println(F(""));
    display.setTextSize(4);
    display.print(F("   "));
    display.println(countdown);
    display.display();

    idleDelay(1000);
  }

  // 4. THE CHOSEN MOMENT: "BLOW!"
  display.clearDisplay();
  display.setCursor(0, 15);
  display.setTextSize(4);
  display.println(F("BLOW!"));
  display.display();

  idleDelay(1500);

  // 5. SHUT OFF LIGHTS
  analogWrite(redPin, 0);
  analogWrite(greenPin, 0);
  analogWrite(bluePin, 0);

  idleDelay(1000);

  display.clearDisplay();
  display.display();
  idleDelay(500);
}

void shutDownEverything() {
  // Make sure LEDs and buzzer are fully off
  analogWrite(redPin, 0);
  analogWrite(greenPin, 0);
  analogWrite(bluePin, 0);
  noTone(buzzer);

  // Turn the OLED panel off (cuts most of its current draw)
  display.ssd1306_command(SSD1306_DISPLAYOFF);

  // Put the AVR into its lowest power sleep mode.
  // It will stay here until the board is reset/power-cycled.
  set_sleep_mode(SLEEP_MODE_PWR_DOWN);
  power_all_disable();
  sleep_enable();
  sleep_cpu();
}
