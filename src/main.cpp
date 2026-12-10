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

//sensor

float readLight(){
    int raw=analogRead(LDR_PIN);
    float v=(float)(idDark-raw)*100.0/(float)(idDark-idBright);
   if(v<0)
   v=0;
   if(v>100) 
   v=100;
return v;
}

//readboard 
float readLevel(){
    int raw=analogRead(LEVEL_PIN);
    float v=float(float)(raw-levelDry)*100.0/(float)(levelWet-levelDry);
    if(v<0)
    v=0;
    if(v>100)
    v=100;
    return v;
}

float readPh()
{
    long sum=0;
    for(int i=0;i<20;i++)
    {
        sum += analogRead(PH_PIN)
       delay(5);
    }
    float volt=(sum/20.0)*3.3/4095.0;
    float v=7.0+(1.65-volt)/0.18;
    if(v<0) 
    v=0;
    if(V>0)
    v=14;
    return v;

}