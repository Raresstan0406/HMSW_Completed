#include <BLEDevice.h>
#include <BLEUtils.h>
#include <BLEServer.h>
//#include <Arduino_GFX_Library.h>
#include "Arduino_GFX.h"
#include "display/Arduino_GC9A01.h"
#include "databus/Arduino_ESP32SPI.h"
#include <Wire.h>
#include <CST816S.h>
#include "MAX30100_PulseOximeter.h"
#include "Adafruit_MCP9808.h"

#define SERVICE_UUID "4fafc201-1fb5-459e-8fcc-c5c9c331914b"
#define CHARACTERISTIC_UUID "beb5483e-36e1-4688-b7f5-ea07361b26a8"

BLECharacteristic *pCharacteristic;  
BLEServer *pServer;  

Adafruit_MCP9808 tempsensor;

#define REPORTING_PERIOD_MS     10000

#define REPORTING_PERIOD_WATCH     60000

#define REPORTING_PERIOD_filter     1000

PulseOximeter pox;

uint32_t tsLastReport_pox = 0;
uint32_t tsLastReport_filter = 0;
uint32_t tsLastReport_watch = 0;

CST816S touch(8, 9, 21, 20);

#define GFX_CS   7
#define GFX_DC   2
#define GFX_RST  1
#define GFX_SCK  4
#define GFX_MOSI 6
#define GFX_BL 3

Arduino_DataBus *bus = new Arduino_ESP32SPI(GFX_DC, GFX_CS, GFX_SCK, GFX_MOSI, -1);
Arduino_GFX *gfx = new Arduino_GC9A01(bus, GFX_RST, 0, true);

int hours = 0;
int mins = 0;

const int buttonPin10 = 10;
int buttonState10 = 0;

int analogInPin  = 0;  
int sensorValue; 
float voltage;
int bat_percentage;

class MyServerCallbacks: public BLEServerCallbacks {
    void onConnect(BLEServer* pServer) {
        Serial.println("conectat");
    }
    void onDisconnect(BLEServer* pServer) {
        Serial.println("deconectat");
    }
};

float bpmWindow[10];
int bpmIndex = 0;
bool windowFull = false;
float filteredBPM;

float getFilteredBPM(float newBPM) {
  bpmWindow[bpmIndex++] = newBPM;
  if (bpmIndex >= 10) {
    bpmIndex = 0;
    windowFull = true;
  }

  float sum = 0;
  int count = windowFull ? 10 : bpmIndex;
  for (int i = 0; i < count; i++) {
    sum += bpmWindow[i];
  }
  return sum / count;
}

void setup(void)
{
  Serial.begin(115200);
  pinMode(buttonPin10, INPUT);
  touch.begin();
  BLEDevice::init("ESP32_FINAL_HMSW");
  pServer = BLEDevice::createServer();
  pServer->setCallbacks(new MyServerCallbacks());
  BLEService *pService = pServer->createService(SERVICE_UUID);
  pCharacteristic = pService->createCharacteristic(
        CHARACTERISTIC_UUID,
        BLECharacteristic::PROPERTY_READ | 
        BLECharacteristic::PROPERTY_NOTIFY
    );
  pCharacteristic->setValue("");
  pService->start();
  BLEAdvertising *pAdvertising = pServer->getAdvertising();
  pAdvertising->start();

#ifdef GFX_EXTRA_PRE_INIT
  GFX_EXTRA_PRE_INIT();
#endif
  if (!gfx->begin())
  {
    Serial.println("gfx->begin() failed!");
  }
  gfx->fillScreen(BLUE);

#ifdef GFX_BL
  pinMode(GFX_BL, OUTPUT);
  digitalWrite(GFX_BL, HIGH);
#endif

  while(1)
  { 
    gfx->setCursor(30, 70);
    gfx->setTextColor(0xffff, BLUE);
    gfx->setTextSize(2, 2, 2);
    gfx->println("Set the hour:");
    buttonState10 = digitalRead(buttonPin10);
    if(buttonState10 == HIGH)
    {
      hours++;
      gfx->setCursor(70, 100);
      gfx->setTextColor(0xffff, BLUE);
      gfx->setTextSize(4, 4, 4);
      gfx->println(hours);
      delay(200);
    }
    if (touch.available()){

      if (touch.data.gestureID == SWIPE_LEFT)
      {
            break;
      }
    }
  }
  gfx->fillScreen(BLUE);
  gfx->setCursor(20, 100);
  gfx->setTextColor(0xffff, BLUE);
  gfx->setTextSize(3, 3 , 3);
  gfx->println("Loading...");
  delay(2000);
  gfx->fillScreen(BLUE);
  while(1)
  { 
    gfx->setCursor(30, 70);
    gfx->setTextColor(0xffff, BLUE);
    gfx->setTextSize(2, 2, 2 );
    gfx->println("Set the minutes:");
    buttonState10 = digitalRead(buttonPin10);
    if(buttonState10 == HIGH)
    {
      mins++;
      gfx->setCursor(70, 100);
      gfx->setTextColor(0xffff, BLUE);
      gfx->setTextSize(4, 4 , 4);
      gfx->println(mins);
      delay(200);
    }
    if (touch.available()){
      
      if (touch.data.gestureID == SWIPE_LEFT)
      {
            break;
      }
    }
  }
  gfx->fillScreen(BLUE);
  pox.begin(); 
  tempsensor.begin(0x18);
}

float mapfloat(float x, float in_min, float in_max, float out_min, float out_max)
{
  return (x - in_min) * (out_max - out_min) / (in_max - in_min) + out_min;
}

void loop()
{
    gfx->setCursor(60, 170);
    gfx->setTextColor(0x07E0, BLUE);
    gfx->setTextSize(4, 4 , 4);
    if(hours<10 && mins<10){
       gfx->println("0"+ String(hours) + ":" + "0" +String(mins));
      }
    else if(mins<10){
       gfx->println( String(hours) + ":" +"0"+ String(mins));
      }    
    else if(hours<10){
       gfx->println("0"+ String(hours) + ":" + String(mins));
      }
    else{
        gfx->println(String(hours) + ":" + String(mins));
      }
  if (millis() - tsLastReport_watch > REPORTING_PERIOD_WATCH)
  {
      mins++;
      if(mins == 60)
      {
        mins = 0;
        hours++;
        if(hours == 24)
        {
          hours = 0;
        }
       }
       tsLastReport_watch = millis();
  }
  
    pox.update();
    if (millis() - tsLastReport_filter > REPORTING_PERIOD_filter) 
     {
        if (pox.getHeartRate() >0 && pox.getHeartRate() <= 150) 
        {
        filteredBPM = getFilteredBPM(pox.getHeartRate());          
        }           
       tsLastReport_filter=millis();
     }
     if (millis() - tsLastReport_pox > REPORTING_PERIOD_MS) 
          { 
                
      sensorValue = analogRead(analogInPin);
      voltage = (((sensorValue * 3.3) / 4096) * 2 ); 
      bat_percentage =  int( mapfloat(voltage, 2.8, 4.2, 0, 100)); 
      
      if (bat_percentage >= 100)
      {
                bat_percentage = 100;
                gfx->setCursor(90, 210);
                gfx->setTextColor(0xFFE0, BLUE);
                gfx->setTextSize(2, 2 , 2);
                gfx->println(String(bat_percentage) + "%   ");
      }
      else if (bat_percentage <= 0)
      {
            bat_percentage = 0;
            gfx->setCursor(90, 210);
            gfx->setTextColor(0xFFE0, BLUE);
            gfx->setTextSize(2, 2 , 2);
            gfx->println(String(bat_percentage) + "%   ");
      }
      else if (bat_percentage <= 99 && bat_percentage >= 10)
      {     
            int bat = bat_percentage/10;
            if(bat % 2 == 1)
            {
              if (bat == 1)
              {
                gfx->setCursor(90, 210);
                gfx->setTextColor(0xFFE0, BLUE);
                gfx->setTextSize(2, 2, 2);
                gfx->println(">" + String((bat)*10) + "%   ");
              }
              else
              {
                gfx->setCursor(90, 210);
                gfx->setTextColor(0xFFE0, BLUE);
                gfx->setTextSize(2, 2, 2);
                gfx->println(">" + String((bat-1)*10) + "%   ");
              }
            }
            else
            {
              
              gfx->setCursor(90, 210);
              gfx->setTextColor(0xFFE0, BLUE);
              gfx->setTextSize(2, 2, 2);
              gfx->println(">" + String(bat*10) + "%   ");
            } 
      }
      else
      {
            bat_percentage = 10;
            gfx->setCursor(90, 210);
            gfx->setTextColor(0xFFE0, BLUE);
            gfx->setTextSize(2, 2, 2);
            gfx->println("<" +String(bat_percentage) + "%   ");
      }
                gfx->setCursor(55, 20);
                gfx->setTextColor(0x07E0, BLUE);
                gfx->setTextSize(2, 2, 2);
                gfx->println("Temp:");
                if( tempsensor.readTempC()>= 34.00 && tempsensor.readTempC()<=37.00)
                {
                  gfx->setCursor(60, 40);
                  gfx->setTextColor(0xffff, BLUE);
                  gfx->setTextSize(3, 3, 3);
                  gfx->println(String(tempsensor.readTempC(), 1)+"*C");
                }
                else
                {
                  gfx->setCursor(60, 40);
                  gfx->setTextColor(0xFDA0, BLUE);
                  gfx->setTextSize(3, 3, 3);
                  gfx->println(String(tempsensor.readTempC(), 1)+"*C");
                }
                gfx->setCursor(55, 70);
                gfx->setTextColor(0x07E0, BLUE);
                gfx->setTextSize(2, 2, 2);
                gfx->println("Pulse: ");
                if(filteredBPM >= 60.00 && filteredBPM<=100.00)
                {
                   gfx->setCursor(60, 90);
                   gfx->setTextColor(0xffff, BLUE);
                   gfx->setTextSize(3, 3, 3);
                   gfx->println(String(filteredBPM,0)+"BPM   ");
                }
                else if ((filteredBPM>=40 && filteredBPM < 60.00) || (filteredBPM>100 && filteredBPM<=120.00))
                {
                   gfx->setCursor(60, 90);
                   gfx->setTextColor(0xFDA0, BLUE);
                   gfx->setTextSize(3, 3, 3);
                   gfx->println(String(filteredBPM,0)+"BPM   ");
                }
                else
                {
                   gfx->setCursor(60, 90);
                   gfx->setTextColor(0xf800, BLUE);
                   gfx->setTextSize(3, 3 , 3 );
                   gfx->println(String(filteredBPM,0)+"BPM   ");
                }
                gfx->setCursor(55, 120);
                gfx->setTextColor(0x07E0, BLUE);
                gfx->setTextSize(2, 2 , 2 );
                gfx->println("SPO2: ");
                gfx->setCursor(60, 140);
                gfx->setTextSize(3, 3, 3);
                if (pox.getSpO2()>=100)
                {
                  gfx->setTextColor(0xffff, BLUE);
                  gfx->println(String(99)+"%   ");
                }
                else if (pox.getSpO2()==0)
                {
                  gfx->setTextColor(0xf800, BLUE);
                  gfx->println(String(pox.getSpO2())+"%   ");
                }
                else
                {
                   if (pox.getSpO2()<90)
                   {
                    gfx->setTextColor(0xf800, BLUE);
                    gfx->println(String(pox.getSpO2())+"%   ");
                   }
                   else if (pox.getSpO2()>=90 && pox.getSpO2()<93)
                   {
                    gfx->setTextColor(0xFDA0, BLUE);
                    gfx->println(String(pox.getSpO2())+"%   ");
                   }
                   else
                   {
                    gfx->setTextColor(0xffff, BLUE);
                    gfx->println(String(pox.getSpO2())+"%   ");
                   }
                }
                 if (pServer->getConnectedCount() > 0) {
                  float temperature = tempsensor.readTempC();  
                  float pulse = filteredBPM;       
                  int spo2 = pox.getSpO2();                   

                  String dataString = "T:" + String(temperature, 1) + 
                            " P:" + String(pulse, 0) + 
                            " S:" + String(spo2);
        
                  pCharacteristic->setValue(dataString.c_str());
                  pCharacteristic->notify();  

         
              }
                tsLastReport_pox = millis();
          }
}
