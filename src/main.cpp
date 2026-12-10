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

