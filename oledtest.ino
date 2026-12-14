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
#define SDA_PIN 4 // change accrodingly 
#define SCL_PIN 5 // change accordingly 

//Create OLED display object 
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

//Cutting stages 
const int TOTAL_STAGES = 5; 
const char* stageNames[TOTAL_STAGES] = {
  "APPROACH",
  "GRASP",
  "STABILIZE",
  "RELEASE",
  "REPOSITION"
};

int currentStage = 0; // keeps track of current display 
bool alertActive = false;

void setup() {
  Serial.begin(115200);

  // Initialise pins 
  Wire.setSDA(SDA_PIN);
  Wire.setSCL(SCL_PIN);
  Wire.begin();

  // Wire.begin();   code for raspberry pi

  
  // Initialise OLED object
  if(!display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS)){
    Serial.println("OLED connection failed");
    while (true){
      delay(100);
    }
  }

  Serial.println("STEADY started");
  Serial.println();
  Serial.println("Commands:");
  Serial.println("Enter 1 to 5 for cutting stage");
  Serial.println("A = Display alert");
  Serial.println("C = Clear alert and return to stage");

  showStage(currentStage);

}

void loop() {

  // check if the command has been recieved 
  if (Serial.available()> 0){
    char command = Serial.read();

    // check whether the command is between 1 and 5 
    if(command >= '1' && command <= '5'){
      currentStage = command - '1';

      // only update stage display if alert is inactive
      if(!alertActive){
         showStage(currentStage);
      }
     
      Serial.print("Current Stage: ");
      Serial.println(stageNames[currentStage]);
    }

    else if (command == 'A' || command == 'a'){
      alertActive = true;
      showAlert();
      Serial.println("Alert: Issue detected");
    }

    else if (command == 'C' || command == 'c'){
      alertActive = false;
      showStage(currentStage);
      Serial.println("Alert cleared");
    }
  }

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