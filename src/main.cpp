#include<WiFi.h>
#include<HTTPClient.h>
#include<ArduinoJson.h>
#include<OneWire.h>
#include<DallasTemperature.h>
#include<Wire.h>
#include<LiquidCrystal_I2C.h>

const char* ssid="Neema";
const char* pwd="abhishek";
const char* url="http://10.131.236.119:5000/api/reading";

const int TEMP_PIN=4; 
const int LDR_PIN=34;
const int LEVEL_PIN=35;
const int RELAY_PIN=26;
const int BUZZ_PIN=27;
const int GREEN_PIN=25;
const int RED_PIN=14;
const int PH_PIN=32;

bool havePh=false;
bool relayLow=true;

int idrDark =4000;
int idrBright=300;
int levelDry=200;
int levelWet=2500;

float temp=27.0;
float light=0;
int level=0;
float ph=7.0;
float deVal=0;

String state="START";
bool pumpOn=false;
bool alarmOn=false;
bool linked=false;

unsigned long lastSend=0;
unsigned long lastTry=0;
unsigned long lastLcd=0;
unsigned long lastBeep=0;

OneWire wire(TEMP-PIN);
DallasTemperature ds(&wire);
LiquidCrystal-12C lcd(0x27,16,2);