#define BLYNK_TEMPLATE_ID "YOUR_TEMPLATE_ID" //Here details of BLYNK CONSOLE Platform
#define BLYNK_TEMPLATE_NAME "YOUR_TEMPLATE_NAME"
#define BLYNK_AUTH_TOKEN "YOUR_AUTH_TOKEN"

#include <WiFi.h>
#include <BlynkSimpleEsp32.h>
#include <DHT.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

char ssid[] = "Wokwi-GUEST";
char pass[] = "";

#define DHTPIN 4
#define DHTTYPE DHT22

#define LDR_PIN 34

#define LIGHT_LED 18
#define FAN_LED   19
#define BUZZER    23

#define TEMP_LIMIT 30

DHT dht(DHTPIN, DHTTYPE);

LiquidCrystal_I2C lcd(0x27,16,2);

BlynkTimer timer;

bool autoMode = true;

bool manualLight = false;
bool manualFan = false;

bool lightState = false;
bool fanState = false;

int ldrThreshold = 2000;


// Startup Buzzer

void startupBeep()
{
  tone(BUZZER, 1000);
  delay(150);
  noTone(BUZZER);

  delay(100);

  tone(BUZZER, 1500);
  delay(150);
  noTone(BUZZER);
}


// BLYNK CONTROLS

BLYNK_WRITE(V4)
{
  autoMode = param.asInt();
}

BLYNK_WRITE(V5)
{
  manualLight = param.asInt();
}

BLYNK_WRITE(V6)
{
  manualFan = param.asInt();
}


// LCD DISPLAY

void updateLCD(float temp,float hum)
{
  lcd.clear();

  lcd.setCursor(0,0);
  lcd.print("T:");
  lcd.print(temp,1);
  lcd.print((char)223);
  lcd.print("C");

  lcd.print(" H:");
  lcd.print((int)hum);

  lcd.setCursor(0,1);

  lcd.print(lightState ? "L:ON " : "L:OFF");

  lcd.print(" ");

  lcd.print(fanState ? "F:ON" : "F:OFF");
}


// MAIN SENSOR TASK

void readSensors()
{
  float temp = dht.readTemperature();
  float hum  = dht.readHumidity();

  int ldr = analogRead(LDR_PIN);

  if(isnan(temp) || isnan(hum))
  {
    return;
  }

  
  // AUTO MODE
  
  if(autoMode)
  {
    lightState = (ldr > ldrThreshold);

    fanState = (temp > TEMP_LIMIT);
  }

  
  // MANUAL MODE
  
  else
  {
    lightState = manualLight;
    fanState   = manualFan;
  }

  digitalWrite(LIGHT_LED, lightState);
  digitalWrite(FAN_LED, fanState);

  
  // Temperature Alarm
  
  if(temp > 35)
  {
    tone(BUZZER, 2000, 300);
    Blynk.virtualWrite(V8, 255);
  }
  else
  {
    Blynk.virtualWrite(V8, 0);
  }

  
  // Blynk Updates
  
  Blynk.virtualWrite(V0, temp);
  Blynk.virtualWrite(V1, hum);

  Blynk.virtualWrite(V2, lightState);
  Blynk.virtualWrite(V3, fanState);

  Blynk.virtualWrite(V7, ldr);

  updateLCD(temp, hum);

  Serial.print("Temp: ");
  Serial.print(temp);

  Serial.print(" Hum: ");
  Serial.print(hum);

  Serial.print(" LDR: ");
  Serial.println(ldr);
}


// SETUP

void setup()
{
  Serial.begin(115200);

  pinMode(LIGHT_LED, OUTPUT);
  pinMode(FAN_LED, OUTPUT);
  pinMode(BUZZER, OUTPUT);

  lcd.init();
  lcd.backlight();

  lcd.setCursor(0,0);
  lcd.print("Smart Home");

  lcd.setCursor(0,1);
  lcd.print("Starting...");

  dht.begin();

  startupBeep();

  Blynk.begin(
    BLYNK_AUTH_TOKEN,
    ssid,
    pass
  );

  lcd.clear();
  lcd.print("WiFi Connected");

  delay(1000);

  timer.setInterval(
    2000L,
    readSensors
  );
}


// LOOP

void loop()
{
  Blynk.run();
  timer.run();
}
