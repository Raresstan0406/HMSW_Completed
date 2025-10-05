#include <U8g2lib.h>
#include <Wire.h>
#include "MAX30100_PulseOximeter.h"
#include "Adafruit_MCP9808.h"
#include "BluetoothSerial.h"
BluetoothSerial SerialBT;
Adafruit_MCP9808 tempsensor;

#define REPORTING_PERIOD_MS     2000

U8G2_SH1106_128X64_NONAME_F_HW_I2C u8g2(U8G2_R0, U8X8_PIN_NONE);

PulseOximeter pox;

uint32_t tsLastReport = 0;

const int buttonPin4 = 4;
const int buttonPin5 = 5;
const int buttonPin23 = 23;

int buttonState4 = 0;         
int buttonState5 = 0;  
int buttonState23 = 0;  

void setup() {
   Serial.begin(115200);
   SerialBT.begin("ESP32_DEMO_HMSW");
   u8g2.begin();
   u8g2.setFont(u8g2_font_helvB08_tr);
   u8g2.clearBuffer();        
   u8g2.drawStr(2, 32, "Welcome to HMSW!"); 
   u8g2.sendBuffer(); 
   pinMode(buttonPin4, INPUT);
   pinMode(buttonPin5, INPUT);
   pinMode(buttonPin23, INPUT);
   pox.begin(); 
   tempsensor.begin(0x18);
}

void loop() 
{
  pox.update();
  buttonState4 = digitalRead(buttonPin4);
  buttonState5 = digitalRead(buttonPin5);
  buttonState23 = digitalRead(buttonPin23);
 
   if (buttonState23 == HIGH) 
    {
      while (buttonState4 == LOW && buttonState5 == LOW)
      {
        buttonState4 = digitalRead(buttonPin4);
        buttonState5 = digitalRead(buttonPin5);
        pox.update();
        if (millis() - tsLastReport > REPORTING_PERIOD_MS) 
        {
          u8g2.clearBuffer();
          u8g2.drawStr(6, 18, "Temperature:");
          u8g2.setCursor(32, 32);
          u8g2.print(tempsensor.readTempC());
          u8g2.sendBuffer();
          String message = ",SpO2: " + String(pox.getSpO2()) + ", Pulse: " + String(pox.getHeartRate()) + ", Temperature: " + String(tempsensor.readTempC());
          SerialBT.print(message);  
          tsLastReport = millis();   
        }
      }
    }
    if (buttonState4 == HIGH) 
    {
          while (buttonState5 == LOW && buttonState23 == LOW)
          {
            buttonState5 = digitalRead(buttonPin5);
            buttonState23 = digitalRead(buttonPin23);
            pox.update();
            if (millis() - tsLastReport > REPORTING_PERIOD_MS) 
            {
              u8g2.clearBuffer();
              u8g2.drawStr(6, 18, "HeartRate:");
              u8g2.setCursor(32, 32);
              u8g2.print(pox.getHeartRate());
              u8g2.sendBuffer();
              String message = ",SpO2: " + String(pox.getSpO2()) + ", Pulse: " + String(pox.getHeartRate()) + ", Temperature: " + String(tempsensor.readTempC());
              SerialBT.print(message); 
              tsLastReport = millis();
            }
          }

    }
    if (buttonState5 == HIGH) 
    {
        while (buttonState4 == LOW && buttonState23 == LOW)
        {
          buttonState4 = digitalRead(buttonPin4);
          buttonState23 = digitalRead(buttonPin23);
          pox.update();
          if (millis() - tsLastReport > REPORTING_PERIOD_MS) 
          {
              u8g2.clearBuffer();
              u8g2.drawStr(6, 18, "SP02:");
              u8g2.setCursor(32, 32);
              u8g2.print(pox.getSpO2());
              u8g2.sendBuffer();
              String message = ",SpO2: " + String(pox.getSpO2()) + ", Pulse: " + String(pox.getHeartRate()) + ", Temperature: " + String(tempsensor.readTempC());
              SerialBT.print(message); 
              tsLastReport = millis();
          }
        }
     }
}
