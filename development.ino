#include <Wire.h>  // establishes communication with OLED using I2C
#include <Adafruit_GFX.h>  // function for drawing text and graphics 
#include <Adafruit_SSD1306.h> // function for the SSD1306 display 

// OLED display dimensions 
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64 

// OLED reset pin
#define OLED_RESET -1

// OLED I2C address 
#define SCREEN_ADDRESS 0x3C

// ESP32-C3 I2C pins 
#define SDA_PIN 8 // change
#define SCL_PIN 9 // change 

//Create OLED display object 
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// Sensor Pins
const int flexPin = 1; //change 
const int fsrPin = 0;  // change

//Cutting stages 
const int TOTAL_STAGES = 3; 
const char* stageNames[TOTAL_STAGES] = {
  "APPROACH",
  "GRASP",
  "STABILIZE"
};

int currentStage = -1; // keeps track of current display 

// Sensor readings 
int flexReading = 0;
int fsrRawReading = 0; 
int fsrReading = 0;  // remember for testing 4095-fsrReading was used

// Flex sensor initial thresholds 
enum FlexPosition {
  Flex_Unknown,
  Flex_Straight,
  Flex_Slightlybent,
  Flex_Fullybent,
};
FlexPosition flexPosition = Flex_Unknown;

// Fsr sensor initial thresholds 
enum PressureLevel {
  Pressure_Unknown,
  No_Pressure,
  Low_Pressure,
  Firm_Pressure,
};

PressureLevel pressureLevel = Pressure_Unknown;

// Alert status 
bool alertActive = false;

// Transition settings
int candidateStage = -1;
unsigned long transitionStartTime = 0;
const unsigned long transitionDelay = 500;

// Sensor sampling settings 
unsigned long lastReadTime = 0;
const unsigned long sensorInterval = 100; // same as test 

// Serial monitor settings 
unsigned long lastPrintTime = 0;
const unsigned long printInterval = 500;


void setup() {
  Serial.begin(115200);
  delay(1500);

  analogReadResolution(12);

  // Initialise pins 
  Wire.setSDA(SDA_PIN);
  Wire.setSCL(SCL_PIN);
  Wire.begin();

  

  
  // Initialise OLED object
  if(!display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS)){
    Serial.println("OLED connection failed");
    while (true){
      delay(100);
    }
  }

  Serial.println("STEADY automatic stage detection");
  Serial.println();
  Serial.println("Available stages:");
  Serial.println("Approach  Grasp and Stabilize");
  Serial.println();
  Serial.println("A = Display alert");
  Serial.println("C = Clear alert and return to stage");
  Serial.println();
  Serial.println("time, flex, fsr, flex category, pressure category, stage");

  showHomeScreen();

}

void loop() {

  //Check serial monitor 
  checkSerialCommands();

  // Read sensors 
  if(millis() - lastReadTime >= sensorInterval){
    lastReadTime = millis();
    readSensors();
    classifySensors();

    if(!alertActive) {
      updateCuttingStage();
    }
  }

  //Print sensor information
  if (millis() - lastPrintTime >= printInterval){
    lastPrintTime  = millis();
    printSensorData();
  }

}

void readSensors(){
  flexReading = analogRead(flexPin);
  fsrRawReading = analogRead(fsrPin);
  fsrReading = 4095 - fsrRawReading;
}

void classifyFlex(){  // changea as needed 
  if (flexReading >= 120 && flexReading <= 220){
    flexPosition = Flex_Straight;
  }
  else if (flexReading >= 280 && flexReading <= 650){
    flexPosition = Flex_Slightlybent;
  }
  else if (flexReading >= 850 && flexReading <= 1100){
    flexPosition = Flex_Fullybent;
  }
  else {
    flexPosition = Flex_Unknown;
  }
}

void classifyPressure(){ // change as needed
  if (fsrReading >= 0 && fsrReading <= 100){
    pressureLevel = No_Pressure;
  }
  else if(fsrReading >= 1000 && fsrReading <= 2850){
    pressureLevel = Low_Pressure;
  }
  else if(fsrReading >= 2900 && fsrReading <= 3800){
    pressureLevel = Firm_Pressure;
  }
  else{
    pressureLevel = Pressure_Unknown;
  }
}

void classifySensors(){
  classifyFlex();
  classifyPressure();
}

void updateCuttingStage() {

  int nextStage = currentStage;

  // Home screen to approach
  if (currentStage == -1) {
    if (
      flexPosition == Flex_Slightlybent &&
      pressureLevel == No_Pressure
    ) {
      nextStage = 0;
    }
  }

  // CUTTING STAGES
  else {
    // Stabilize 
    if (
      flexPosition == Flex_Fullybent &&
      pressureLevel == Firm_Pressure
    ) {
      nextStage = 2;
    }

    // Grasp
    else if (
      flexPosition == Flex_Slightlybent &&
      pressureLevel == Low_Pressure
    ) {
      nextStage = 1;
    }
    //Approach
    else if (
      flexPosition == Flex_Slightlybent &&
      pressureLevel == No_Pressure
    ) {
      nextStage = 0;
    }

  }
  // confirm stage shanges 
  if (nextStage != currentStage) {
    confirmStageChange(true, nextStage);
  }
  else {
    confirmStageChange(false, nextStage);
  }
}

void confirmStageChange(bool condition, int nextStage){
  if(!condition){
    candidateStage = -1;
    return;

    //if the sensor reading is not within any of the ranges, remain on current stage
  }

  if (candidateStage != nextStage){
    candidateStage = nextStage;
    transitionStartTime = millis();

    //start timing when a new transition condition is detected
  }

  // confirm transition after 500ms 

  if (millis() - transitionStartTime >= transitionDelay){
    if(currentStage != nextStage){
      currentStage = nextStage;
      showStage(currentStage);
      Serial.print("Stage changed to: ");
      Serial.println(stageNames[currentStage]);
    }
    candidateStage = -1; 
  }
}

void showHomeScreen() {
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextWrap(false);

  // Outer border
  display.drawRoundRect(2, 2, 124, 60, 5, SSD1306_WHITE);

  // Main title
  display.setTextSize(2);
  display.setCursor(28, 14);
  display.println("STEADY");

  // Divider
  display.drawLine(14, 37, 114, 37, SSD1306_WHITE);

  // Tagline
  display.setTextSize(1);

  display.setCursor(28, 43);
  display.println("YOUR CUTTING");

  display.setCursor(37, 53);
  display.println("ASSISTANT");

  display.display();
}

void showStage(int stageIndex){
  display.clearDisplay();

  // Project name display 
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0,0);
  display.println("STEADY");

  // Stage number display 
  display.setCursor(85,0);
  display.print(stageIndex + 1);
  display.print("/");
  display.println(TOTAL_STAGES);

  // Display separator 
  display.drawLine(0, 14, 127, 14, SSD1306_WHITE);

  // Display header
  display.setCursor(0,23);
  display.println("CURRENT STAGE: ");

  // Display current stage
  display.setTextSize(2);
  display.setCursor(0, 42);
  display.println(stageNames[stageIndex]);

  // Initiate graphics on OLED screen
  display.display();
}

void showAlert(){
  display.clearDisplay();

  // Project name display 
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0,0);
  display.println("STEADY");

  // Display separator 
  display.drawLine(0, 14, 127, 14, SSD1306_WHITE);

  // Alert heading 
  display.setTextSize(2);
  display.setCursor(0, 21);
  display.println("ISSUE");
  
  display.setCursor(0, 39);
  display.println("DETECTED!");

  // Initiate OLED display
  display.display();
}

void checkSerialCommands() {

  if (Serial.available() > 0) {
    char command = Serial.read();

    if (command == 'A' || command == 'a') {
      alertActive = true;
      showAlert();
      Serial.println("Manual alert activated.");
    }

    else if (command == 'C' || command == 'c') {
      alertActive = false;
      showStage(currentStage);
      Serial.println("Alert cleared.");
    }

  }

}

// PRINT SENSOR INFORMATION

void printSensorData() {
  Serial.print(millis());
  Serial.print(",");
  Serial.print(flexReading);
  Serial.print(",");
  Serial.print(fsrReading);
  Serial.print(",");

  // Flex category
  if (flexPosition == Flex_Straight) {
    Serial.print("STRAIGHT");
  }
  else if (flexPosition == Flex_Slightlybent) {
    Serial.print("SLIGHTLY_BENT");
  }
  else if (flexPosition == Flex_Fullybent) {
    Serial.print("FULLY_BENT");
  }
  else {
    Serial.print("UNKNOWN");
  }
  Serial.print(",");

  // Pressure category
  if (pressureLevel == No_Pressure) {
    Serial.print("NO_PRESSURE");
  }
  else if (pressureLevel == Low_Pressure) {
    Serial.print("LOW_PRESSURE");
  }
  else if (pressureLevel == Firm_Pressure) {
    Serial.print("FIRM_PRESSURE");
  }
  else {
    Serial.print("UNKNOWN");
  }
  Serial.print(",");

  Serial.println(stageNames[currentStage]);

}


