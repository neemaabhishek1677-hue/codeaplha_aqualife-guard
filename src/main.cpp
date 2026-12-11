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
float level=0;
float ph=7.0;
float doVal=0;

String state="START";
bool pumpOn=false;
bool alarmOn=false;
bool linked=false;
bool beepNow=false;

unsigned long lastSend=0;
unsigned long lastTry=0;
unsigned long lastLcd=0;
unsigned long lastBeep=0;

OneWire wire(TEMP_PIN);
DallasTemperature ds(&wire);
LiquidCrystal_I2C lcd(0x27,16,2);

//sensor

float readLight(){
    int raw=analogRead(LDR_PIN);
    float v=(float)(idrDark-raw)*100.0/(float)(idrDark-idrBright);
   if(v<0)
   v=0;
   if(v>100) 
   v=100;
return v;
}

//readboard 
float readLevel(){
    int raw=analogRead(LEVEL_PIN);
    float v=(float)(raw-levelDry)*100.0/(float)(levelWet-levelDry);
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
        sum += analogRead(PH_PIN);
       delay(5);
    }
    float volt=(sum/20.0)*3.3/4095.0;
    float v=7.0+(1.65-volt)/0.18;
    if(v<0) 
    v=0;
    if(v>14)
    v=14;
    return v;

}

//same formula as serven so offline and online agree

float estimate(){
    float sat=14.652-0.41022*temp+0.007911*temp*temp-0.000077774*temp*temp*temp;
    float lf=0.42+0.58*(light/100.0);
    float pf=1.0-(ph-7.0)*0.03;
    if(ph<7.0)
    {
        pf=1.0-(7.0-ph)*0.08;
        if(pf<0.75)
        pf=0.75;
    }
    float d=sat*lf*pf;
    if(d<0)
    d=0;
if(d>14)
d=14;
return d;
}
void pump(bool on){
    pumpOn=on;
    if(relayLow) 
    digitalWrite(RELAY_PIN,on?LOW:HIGH);
    else
    digitalWrite(RELAY_PIN,on?HIGH:LOW);

}
void leds(){
    if(state=="SAFE")
    {
        digitalWrite(GREEN_PIN,HIGH);
        digitalWrite(RED_PIN,LOW);

    }else
    {
        digitalWrite(GREEN_PIN,LOW);
        digitalWrite(RED_PIN,HIGH);

    }}
    void buzzer()
    {
        if(!alarmOn)
        {
            noTone(BUZZ_PIN);
            beepNow=false;
             return;
        }

    
    unsigned long gap =beepNow?400:700;
    if(millis()-lastBeep>=gap){
        lastBeep=millis();
        beepNow=!beepNow;
        if(beepNow)tone(BUZZ_PIN,2200);
        else noTone(BUZZ_PIN);
    }
}

//wifi
void wifi()
{
Serial.print("Joining");
Serial.println(ssid);
WiFi.mode(WIFI_STA);
WiFi.begin(ssid, pwd);


unsigned long t0=millis();
while(WiFi.status()!=WL_CONNECTED && millis()-t0<15000)
{
    delay(300);
    Serial.print(".");
}
Serial.println();

if(WiFi.status()==WL_CONNECTED){
    Serial.print("ip");
    Serial.println(WiFi.localIP());
}
else{
    Serial.println("no wifi,offline mode");

}}

bool sendData(){
    if(WiFi.status()!=WL_CONNECTED)
    return false;
JsonDocument out;
out["temp"]=temp;
out["light"]=light;
out["water"]=level;
out["ph"]=ph;


String body;
serializeJson(out,body);

HTTPClient http;
http.setTimeout(3000);
if(!http.begin(url))
return false;
http.addHeader("Content-Type","application/json");

int code=http.POST(body);
bool ok=false;

if(code==200)
{
    JsonDocument in;
    if(!deserializeJson(in, http.getString()))
    {
pumpOn=in["aerator"] | false;
alarmOn=in["alarm"] | false;
doVal=in["do"] | 0.0;
state=String((const char*)(in["status"] | "UNKNOWN"));
ok=true;
    }
}
else{
    Serial.print("http ");
    Serial.println(code);
}
http.end();
return ok;
}

void offline(){
    doVal=estimate();

    bool hot=temp>=30.0;
    bool dark=light<40.0;
    pumpOn=(doVal<5.0) || (hot && dark);
    alarmOn=(doVal<3.0);
    if(doVal<3.0)
    state="CRITICAL";
else if(doVal<5.0)
state ="WARNING";
else state="SAFE";
}

//ICD

void show(){
    char a[24];
    char b[24];
    snprintf(a,sizeof(a),"T%.1fC L%2.0f%% %s",temp,light,linked?"ON ":"OFF");
    snprintf(b,sizeof(b),"DO%.1f %.4s P%s",doVal,state.c_str(),pumpOn?"ON":"OFF");

    lcd.setCursor(0,0);
    lcd.print("                ");
    lcd.setCursor(0,1);
    lcd.print("                ");
    lcd.setCursor(0,0);
    lcd.print(a);
    lcd.setCursor(0,1);
    lcd.print(b);
}

//setup

void setup()
{
    Serial.begin(115200);
    delay(300);
    Serial.println();
    Serial.println("aqualife guard");

    pinMode(RELAY_PIN,OUTPUT);
    pinMode(BUZZ_PIN,OUTPUT);
    pinMode(GREEN_PIN,OUTPUT);
    pinMode(RED_PIN,OUTPUT);
    pinMode(LDR_PIN,INPUT);
    pinMode(LEVEL_PIN,INPUT);
    
    pump(false);
    digitalWrite(GREEN_PIN,LOW);
    digitalWrite(RED_PIN,LOW);
    Wire.begin(21,22);
    lcd.init();
    lcd.backlight();
    lcd.setCursor(0,0);
    lcd.print("Aqualife Guard");
    lcd.setCursor(0,1);
    lcd.print("starting");

    ds.begin();
    ds.setResolution(12);
    Serial.print("temp sensores");
    Serial.println(ds.getDeviceCount());
    wifi();

}

void loop(){
if(WiFi.status()!=WL_CONNECTED && millis() - lastTry >10000)
    {
        lastTry=millis();
        wifi();
    }
    if(millis()-lastSend>=2000)
    {
        lastSend=millis();
        ds.requestTemperatures();
        float t=ds.getTempCByIndex(0);
       if(t>-50.0 && t<90.0)
        temp=t;

        light=readLight();
        level=readLevel();
        if(havePh) 
        ph=readPh();
linked=sendData();
    if(!linked) offline();

        pump(pumpOn);
        leds();
        Serial.print("t=");
        Serial.print(temp,2);
        Serial.print("l=");
        Serial.print(light,0);
        Serial.print("w=");
        Serial.print(level,0);
        Serial.print("do");
        Serial.print(doVal,2);
        Serial.print(" ");
        Serial.print(state);
        Serial.print(" pump=");
        Serial.print(pumpOn);
        Serial.print(" net=");
        Serial.println(linked);

    }
    buzzer();
    if(millis()-lastLcd>=500)
    {
    lastLcd=millis();
    show();
    }
}
