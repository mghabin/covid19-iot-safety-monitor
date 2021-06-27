#include <Adafruit_MLX90614.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Blynk.h>
#include <ESP8266WiFi.h>
#include <BlynkSimpleEsp8266.h>
#include <LiquidCrystal_I2C.h>

#define BLYNK_PRINT Serial

const int lcdColumns = 16;
const int lcdRows = 2;
const int LED1 = 14;    // Red LED Pin
const int LED2 = 12;    // Green LED Pin

WidgetLED led1(V3);
WidgetLED led2(V4);

Adafruit_MLX90614 mlx = Adafruit_MLX90614();
LiquidCrystal_I2C lcd(0x27, lcdColumns, lcdRows);

const int votageInputPin = A0;
const float esp8266Voltage = 3.3; //Operating voltage of ESP8266. either 3.3V or 5.0V
int value, sec;
float voltage;

int counter = 0, timeout = 0;
float objectTemp[10], ambientTemp[10];
float objectReading, ambientReading, averageObejctTemp, averageAmbientTemp;
const float threshold = 37.5;

// Blynk auth token and Wi-Fi credentials live in secrets.h (not committed).
// Copy secrets.example.h to secrets.h and fill in your own values.
#include "secrets.h"
const char auth[] = BLYNK_AUTH_TOKEN;
const char ssid[] = WIFI_SSID;
const char pass[] = WIFI_PASSWORD;


void setup()
{
  lcd.init();             // initialize LCD
  lcd.backlight();        // turn on LCD backlight
  lcd.clear();
  pinMode(LED1, OUTPUT);
  pinMode(LED2, OUTPUT);
  Serial.begin(74880);     // Debug console
  mlx.begin();            //Initialize MLX90614
  Blynk.begin(auth, ssid, pass);
//  Blynk.notify("The device is conncected and Started");
  // You can also specify server:
  //Blynk.begin(auth, ssid, pass, "blynk-cloud.com", 80);
  //Blynk.begin(auth, ssid, pass, IPAddress(192,168,1,100), 8080);
}

void loop() {

  Blynk.run();
  if (timeout > 0) {
    for (int i = 0 ; i < 10 ; i++) {
      objectTemp[i] = 0;
      ambientTemp[i] = 0;
    }
    timeout = 0;
    counter = 0;
  }
  
  objectReading = mlx.readObjectTempC();
  ambientReading = mlx.readAmbientTempC();
  //  Serial.println(objectReading);

  value = analogRead(votageInputPin);// read the input
  voltage =  value * (esp8266Voltage / 1023.0);//get the voltage from the value above
  //  Serial.println(voltage);
  objectReading = objectReading - (voltage - 3) * 0.6;
  ambientReading = ambientReading - (voltage - 3) * 0.6;
  //  Serial.println(objectReading);

  objectTemp[counter] = objectReading;
  ambientTemp[counter] = ambientReading;
  counter++;

  for (int i = 0 ; i < counter ; i++) {
    if (abs(objectReading - objectTemp[i]) > 2) {
      timeout++;
      lcd.clear();
      lcd.setCursor(0, 0);
      lcd.print (" Can't Detect!");
      lcd.setCursor(0, 1);
      lcd.print (" Move Closer!!! ");
      break;
    }
  }

  if (counter == 10 && timeout == 0) {
    counter = 0;
    averageObejctTemp = 0;
    averageAmbientTemp = 0;
    for (int i = 0 ; i < 10 ; i++) {
      averageObejctTemp += objectTemp[i];
      averageAmbientTemp += ambientTemp[i];
    }
    averageObejctTemp /= 10;
    averageAmbientTemp /= 10;
    
    averageObejctTemp += 0.6;
    

    if (averageObejctTemp > threshold) {
      lcd.clear();
      lcd.setCursor(0, 0);
      lcd.print ("Object= ");
      lcd.setCursor (9, 0);
      lcd.print (averageObejctTemp, 2);
      lcd.setCursor (13, 0);
      lcd.print (char(223));
      lcd.print ("C");

      lcd.setCursor(0, 1);
      lcd.print ("High Temperature!");
      digitalWrite(LED1, HIGH);
      
      led1.on();
      Blynk.virtualWrite(V1, averageAmbientTemp);
      Blynk.virtualWrite(V2, averageObejctTemp);
      Blynk.notify("High Temperature Detected");
        
      

    }
    else if (averageObejctTemp < 30 || averageObejctTemp > 42) {
      lcd.clear();
      lcd.setCursor(0, 0);
      lcd.print ("Ambient= ");
      lcd.setCursor (9, 0);
      lcd.print (averageAmbientTemp, 2);
      lcd.setCursor (14, 0);
      lcd.print (char(223));
      lcd.print ("C");

      lcd.setCursor(0, 1);
      lcd.print ("No Object Found!");

      Blynk.virtualWrite(V1, averageAmbientTemp);
      Blynk.virtualWrite(V2, averageObejctTemp);
    }
    else {
      lcd.clear();
      lcd.setCursor(0, 0);
      lcd.print ("Ambient= ");
      lcd.setCursor (9, 0);
      lcd.print (averageAmbientTemp, 2);
      lcd.setCursor (14, 0);
      lcd.print (char(223));
      lcd.print ("C");

      lcd.setCursor(0, 1);
      lcd.print ("Object= ");
      lcd.setCursor (8, 1);
      lcd.print (averageObejctTemp, 2);
      lcd.print (char(223));
      lcd.print ("C");
      digitalWrite(LED2, HIGH);
      // for app
      led2.on();
      Blynk.virtualWrite(V1, averageAmbientTemp);
      Blynk.virtualWrite(V2, averageObejctTemp);
      
      
    }
    delay(400);
    digitalWrite(LED1, LOW);
    digitalWrite(LED2, LOW);
    led1.off();
    led2.off();
  }
  delay(25);
}
