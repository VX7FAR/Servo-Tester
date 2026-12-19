/*
1 -> 21
2 -> 10
3 -> 7
4 -> 5
5 -> 4
6 -> 3
*/

#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_SSD1306.h>
#include <Adafruit_GFX.h>
#include "animation.h"
#include <string.h>
#include <Servo.h>

String mode = "manual";

enum current_mode
{
  sweep,
  manual,
  reset
};
current_mode device_mode = manual;
unsigned timer;
float frame_time;
unsigned long last_milis;

size_t SCREEN_WIDTH = 128;
size_t SCREEN_LENGTH = 32;
uint8_t ADDRESS = 0x3C; // Set to whatever your address is, normally it is 0x3C
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_LENGTH, &Wire, -1);

bool sweep_pressed = false; // This refers to the mode button
uint8_t sweep_pin = 3;
bool manual_pressed = false;
uint8_t manual_pin = 7;
int pot_value = 0;
int previous_pot;
uint8_t potpin = A0;

float servo_pulse;
Servo servoout;

const uint8_t *start_animation[] = {frame0, frame1, frame2, frame3, frame4, frame5, frame6, frame7, frame8, frame9, frame10, frame11};

void setup()
{
  servoout.attach(12);

  Serial.begin(9600);
  if (!display.begin(SSD1306_SWITCHCAPVCC, ADDRESS))
  {
    while (true)
    {
      Serial.println("Display not found");
    }
  }

  display.clearDisplay();
  display.setTextWrap(false);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);

  pinMode(3, OUTPUT);
  pinMode(sweep_pin, INPUT_PULLUP);
  pinMode(7, OUTPUT);
  pinMode(manual_pin, INPUT_PULLUP);

  servoout.write(0);

  // Remove the code below till the end of setup() if you dont want animation
   for(int i=0; i<12; i++){
     display.clearDisplay();
     display.setCursor(0,0);
     display.drawBitmap(0,0,start_animation[i], 128, 32, SSD1306_WHITE);
     display.display();
     delay(125);
   }
  display.clearDisplay();
}

void loop()
{
  display.clearDisplay();
  frame_time = millis() - last_milis;
  last_milis = millis();

  sweep_pressed = !digitalRead(sweep_pin);
  manual_pressed = !digitalRead(manual_pin);
  pot_value = analogRead(potpin);

  servo_pulse = 1.0 + (pot_value / 1023.0);

  if (sweep_pressed && manual_pressed)
  {
    device_mode = reset;
  }
  else
  {
    if (sweep_pressed)
    {
      device_mode = sweep;
    }
    if (manual_pressed)
    {
      device_mode = manual;
    }
  }

  if (device_mode == reset)
  {
    timer += frame_time;
    if (timer < 1500)
    {
      servoout.write(0);
      Serial.println("RESET MODE");
      display.setTextSize(3);
      display.setCursor(0,0);
      display.println("RESET");
    }
    else
    {
      timer = 0;
      device_mode = manual;
    }
  }
  else if (device_mode == sweep)
  {
    while (device_mode == sweep)
    {
      display.clearDisplay();
      display.setCursor(0,0);
      display.setTextSize(2);
      display.println("+ SWEEP");
      display.display();
      for (int i = 0; i <= 180; i++)
      {
        if (device_mode == sweep)
        {
          servoout.write(i);
          Serial.print("RSWEEP: ");
          Serial.println(i);
          if (!digitalRead(manual_pin))
          {
            device_mode = manual;
            break;
          }
        }
      }
      display.clearDisplay();
      display.setCursor(0,0);
      display.setTextSize(2);
      display.println("- SWEEP");
      display.display();
      for (int i = 180; i >= 0; i--)
      {
        if (device_mode == sweep)
        {
          servoout.write(i);
          Serial.print("RSWEEP: ");
          Serial.println(i);
          if (!digitalRead(manual_pin))
          {
            device_mode = manual;
            break;
          }
        }
      }
    }
  }
  else if (device_mode == manual)
  {
    Serial.print("POT: ");
    Serial.println(servo_pulse);
    servoout.write(servo_pulse * 180.0);

    display.setTextSize(2);
    display.setCursor(0,0);
    display.println("MANUAL MODE");
    display.setTextSize(1);
    display.print("ANGLE: ");
    display.print(180.0 * (servo_pulse - 1.0));
    display.println(" deg");
    display.print("PULSE: ");
    display.println(servo_pulse);
  }

  // Serial.println(servo_pulse);
  display.display();
}