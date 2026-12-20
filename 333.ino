#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <RTClib.h>
#include <SPI.h>
#include <SD.h>
#include <DHT.h>

// ---------------- LCD ----------------
LiquidCrystal_I2C lcd(0x27, 16, 2);
#define LCD_REFRESH 700
unsigned long lastLCD = 0;
String lastL1="", lastL2="";

// ---------------- RTC & SD ----------------
RTC_DS3231 rtc;
#define SD_CS 53
File logFile;
unsigned long lastSDLog = 0;
#define SD_INTERVAL 3000

// ---------------- MOTOR ----------------
#define IN1 26
#define IN2 27
#define IN3 28
#define IN4 29
#define ENA 5
#define ENB 6
int motorSpeed = 90;

// ---------------- ULTRASONIC ----------------
#define TRIG_FRONT 30
#define ECHO_FRONT 31
#define TRIG_BACK  32
#define ECHO_BACK  33
#define TRIG_LEFT  34
#define ECHO_LEFT  35
#define TRIG_RIGHT 36
#define ECHO_RIGHT 37

long fDist, bDist, lDist, rDist;
unsigned long lastUltraRead = 0;
#define ULTRA_INTERVAL 10

// ---------------- DHT22 ----------------
#define DHTPIN 44
#define DHTTYPE DHT22
DHT dht(DHTPIN, DHTTYPE);
float temperature;

// ---------------- LIFI ----------------
#define LDR1_PIN A0
#define LDR2_PIN A2
#define LDR_THRESHOLD 250
int ldr1Val, ldr2Val;

// ---------------- LEDS ----------------
#define FRONT_LED 48
#define BACK_LED  49
#define BACK_LEFT_TAIL 2
#define BACK_RIGHT_TAIL 3

bool lightsState=false;

// ---------------- BUZZER ----------------
#define BUZZER 42

bool beeping=false;
int beepStep=0;
unsigned long beepTimer=0;
unsigned long lastBeepCycle=0;
#define BEEP_GAP 400
unsigned long lastWarningBeep=0;
unsigned long lastLDRBeep=0;

// ---------------- TOUCH ----------------
#define TOUCH_PIN 43
bool buzzerMuted=false;
String currentAlert="";
String lastAlert="";

// ---------------- BLUETOOTH ----------------
char cmd;

// ================= ULTRASONIC =================
long getDistanceFast(int trig,int echo){
digitalWrite(trig,LOW);
delayMicroseconds(2);
digitalWrite(trig,HIGH);
delayMicroseconds(8);
digitalWrite(trig,LOW);

long duration = pulseIn(echo,HIGH,8000);
if(duration==0) return 0;
return duration*0.034/2;
}

void setSpeed(){
analogWrite(ENA,motorSpeed);
analogWrite(ENB,motorSpeed);
}

void stopMotors(){
analogWrite(ENA,0);
analogWrite(ENB,0);
digitalWrite(IN1,0);
digitalWrite(IN2,0);
digitalWrite(IN3,0);
digitalWrite(IN4,0);
}

void startBeepCycle(){
beeping=true;
beepStep=0;
beepTimer=millis();
}
void handleBeeper(){
if(!beeping) return;

if(millis()-beepTimer>=120){
beepTimer=millis();
beepStep++;

if(beepStep%2) tone(BUZZER,2800);
else noTone(BUZZER);

if(beepStep>=6){
noTone(BUZZER);
beeping=false;
lastBeepCycle=millis();
}
}
}

// ================= SD LOGGING =================
void logEvent(String event,long dist){

if(millis()-lastSDLog < SD_INTERVAL) return;

lastSDLog = millis();

DateTime now=rtc.now();

logFile=SD.open("log.csv",FILE_WRITE);

if(logFile){

if(logFile.size()==0){

logFile.println("DATE,TIME,EVENT,DIST(cm),TEMP(C),FRONT_INT,BACK_INT");

}

logFile.print(now.timestamp(DateTime::TIMESTAMP_DATE)); logFile.print(",");
logFile.print(now.timestamp(DateTime::TIMESTAMP_TIME)); logFile.print(",");
logFile.print(event); logFile.print(",");
logFile.print(dist); logFile.print(",");
logFile.print(temperature); logFile.print(",");
logFile.print(ldr1Val); logFile.print(",");
logFile.println(ldr2Val);

logFile.close();
}
}

// ================= LCD =================
void lcdShow(String l1,String l2){

if(millis()-lastLCD < LCD_REFRESH) return;

if(l1!=lastL1){
lcd.setCursor(0,0);
lcd.print(l1);
for(int i=l1.length();i<16;i++) lcd.print(" ");
lastL1=l1;
}

if(l2!=lastL2){
lcd.setCursor(0,1);
lcd.print(l2);
for(int i=l2.length();i<16;i++) lcd.print(" ");
lastL2=l2;
}

lastLCD = millis();
}

void setup(){

Serial.begin(9600);
Serial1.begin(9600);

pinMode(IN1,OUTPUT); pinMode(IN2,OUTPUT);
pinMode(IN3,OUTPUT); pinMode(IN4,OUTPUT);
pinMode(ENA,OUTPUT); pinMode(ENB,OUTPUT);

pinMode(TRIG_FRONT,OUTPUT); pinMode(ECHO_FRONT,INPUT);
pinMode(TRIG_BACK,OUTPUT);  pinMode(ECHO_BACK,INPUT);
pinMode(TRIG_LEFT,OUTPUT);  pinMode(ECHO_LEFT,INPUT);
pinMode(TRIG_RIGHT,OUTPUT); pinMode(ECHO_RIGHT,INPUT);

pinMode(BUZZER,OUTPUT);
pinMode(TOUCH_PIN,INPUT);

pinMode(FRONT_LED,OUTPUT);
pinMode(BACK_LED,OUTPUT);
digitalWrite(FRONT_LED,LOW);
digitalWrite(BACK_LED,LOW);

pinMode(BACK_LEFT_TAIL,OUTPUT);
pinMode(BACK_RIGHT_TAIL,OUTPUT);

lcd.init();
lcd.backlight();
lcd.print("SMART CAR READY");
delay(1200);
lcd.clear();

rtc.begin();
if(rtc.lostPower()){
rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
}

SD.begin(SD_CS);
dht.begin();

stopMotors();
}

void loop(){

// LED CONTROL
digitalWrite(FRONT_LED,lightsState);
digitalWrite(BACK_LED,lightsState);

// TOUCH
if(digitalRead(TOUCH_PIN)==HIGH){
buzzerMuted=true;
beeping=false;
noTone(BUZZER);
}

// ULTRASONIC
if(millis()-lastUltraRead>=ULTRA_INTERVAL){
lastUltraRead=millis();
fDist=getDistanceFast(TRIG_FRONT,ECHO_FRONT);
bDist=getDistanceFast(TRIG_BACK,ECHO_BACK);
lDist=getDistanceFast(TRIG_LEFT,ECHO_LEFT);
rDist=getDistanceFast(TRIG_RIGHT,ECHO_RIGHT);
}

// -------- TAIL LIGHT CONTROL --------

static int lastLeftBrightness = -1;
static int lastRightBrightness = -1;

int leftBrightness  = 60;
int rightBrightness = 60;

bool anyObstacle = false;

if((fDist>0 && fDist<15) ||
   (bDist>0 && bDist<15) ||
   (lDist>0 && lDist<15) ||
   (rDist>0 && rDist<15) ||
   (temperature>100))
{
    anyObstacle = true;
}

if(anyObstacle){
    leftBrightness  = 255;
    rightBrightness = 255;
}

if(leftBrightness != lastLeftBrightness){
    analogWrite(BACK_LEFT_TAIL,leftBrightness);
    lastLeftBrightness = leftBrightness;
}

if(rightBrightness != lastRightBrightness){
    analogWrite(BACK_RIGHT_TAIL,rightBrightness);
    lastRightBrightness = rightBrightness;
}


// TEMP + LDR

temperature=dht.readTemperature();
ldr1Val=analogRead(LDR1_PIN);
ldr2Val=analogRead(LDR2_PIN);

bool frontHigh=(ldr1Val<LDR_THRESHOLD);
bool backHigh=(ldr2Val<LDR_THRESHOLD);
bool tempHigh=(temperature>60);

bool obstacle=false, warning=false;
currentAlert="NONE";

// -------- EMERGENCY --------

if(tempHigh){
obstacle=true;
currentAlert="TEMP";
lcdShow("TEMP HIGH ALERT","T:"+String(temperature));
logEvent("TEMP_HIGH",0);
}
else if(fDist>0 && fDist<15){
obstacle=true; stopMotors();
currentAlert="FRONT";
lcdShow("FRONT OBSTACLE","DIS: "+String(fDist));
logEvent("FRONT_OBS",fDist);
}
else if(lDist>0 && lDist<15){
obstacle=true; stopMotors();
currentAlert="LEFT";
lcdShow("LEFT OBSTACLE","DIS: "+String(lDist));
logEvent("LEFT_OBS",lDist);
}
else if(rDist>0 && rDist<15){
obstacle=true; stopMotors();
currentAlert="RIGHT";
lcdShow("RIGHT OBSTACLE","DIS: "+String(rDist));
logEvent("RIGHT_OBS",rDist);
}
else if(bDist>0 && bDist<15){
obstacle=true; stopMotors();
currentAlert="BACK";
lcdShow("BACK OBSTACLE","DIS: "+String(bDist));
logEvent("BACK_OBS",bDist);
}

// -------- WARNING --------
else if(fDist>=15 && fDist<20){
warning=true;
currentAlert="FRONT_WARNING";
lcdShow("FRONT WARNING","DIS: "+String(fDist));
}
else if(lDist>=15 && lDist<20){
warning=true;
currentAlert="LEFT_WARNING";
lcdShow("LEFT WARNING","DIS: "+String(lDist));
}
else if(rDist>=15 && rDist<20){
warning=true;
currentAlert="RIGHT_WARNING";
lcdShow("RIGHT WARNING","DIS: "+String(rDist));
}
else if(bDist>=15 && bDist<20){
warning=true;
currentAlert="BACK_WARNING";
lcdShow("BACK WARNING","DIS: "+String(bDist));
}

// LIFI
else if(frontHigh){
lcdShow("FRONT BLOCK","INT:"+String(ldr1Val));
logEvent("FRONT_HIGH",0);
}
else if(backHigh){
lcdShow("BACK BLOCK","INT:"+String(ldr2Val));
logEvent("BACK_HIGH",0);
}
else{
lcdShow("F:"+String(fDist)+" B:"+String(bDist),
"L:"+String(lDist)+" R:"+String(rDist));
}

// ALERT RESET
if(currentAlert!=lastAlert){
buzzerMuted=false;
lastAlert=currentAlert;
}

// WARNING BEEP
if(warning && !buzzerMuted){
if(millis()-lastWarningBeep>1300){
tone(BUZZER,2900);
delay(120);
noTone(BUZZER);
lastWarningBeep=millis();
}
}

// OBSTACLE BEEP
if((obstacle||frontHigh||backHigh)&&!buzzerMuted){
if(!beeping && millis()-lastBeepCycle>BEEP_GAP){
startBeepCycle();
}
}

handleBeeper();

// BLUETOOTH
if(Serial1.available()){

cmd=Serial1.read();

if(cmd=='F'){
setSpeed();
digitalWrite(IN1,1); digitalWrite(IN2,0);
digitalWrite(IN3,1); digitalWrite(IN4,0);
}
else if(cmd=='B'){
setSpeed();
digitalWrite(IN1,0); digitalWrite(IN2,1);
digitalWrite(IN3,0); digitalWrite(IN4,1);
}
else if(cmd=='L'){
setSpeed();
digitalWrite(IN1,0); digitalWrite(IN2,1);
digitalWrite(IN3,1); digitalWrite(IN4,0);
}
else if(cmd=='R'){
setSpeed();
digitalWrite(IN1,1); digitalWrite(IN2,0);
digitalWrite(IN3,0); digitalWrite(IN4,1);
}
else if(cmd=='S'){
stopMotors();
}

// BLUETOOTH LIGHT
else if(cmd=='X') lightsState=true;
else if(cmd=='x') lightsState=false;

// BLUETOOTH HORN
else if(cmd=='Y'){
tone(BUZZER,2800);
delay(120);
noTone(BUZZER);
}
}
delay(40);
}