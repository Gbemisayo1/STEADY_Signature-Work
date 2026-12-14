
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Adafruit_ADS1X15.h>


// ==========================================
// 1. OLED SETTINGS
// ==========================================

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64

#define OLED_RESET -1
#define SCREEN_ADDRESS 0x3C

// Raspberry Pi Pico 2 I2C pins
#define SDA_PIN 4
#define SCL_PIN 5

Adafruit_SSD1306 display(
  SCREEN_WIDTH,
  SCREEN_HEIGHT,
  &Wire,
  OLED_RESET
);


// ==========================================
// 2. ADS1115 SETTINGS
// ==========================================

Adafruit_ADS1115 ads;

// FSR channels
const int fsrThumbChannel = 3;   // A3
const int fsrIndexChannel = 2;   // A2
const int fsrMiddleChannel = 1;  // A1


// ==========================================
// 3. FLEX SENSOR PINS
// ==========================================

const int flexThumbPin = 26;
const int flexIndexPin = 27;
const int flexMiddlePin = 28;


// ==========================================
// 4. SENSOR READINGS
// ==========================================

// Flex readings
int thumbFlexReading = 0;
int indexFlexReading = 0;
int middleFlexReading = 0;

// FSR readings
int16_t thumbFSRReading = 0;
int16_t indexFSRReading = 0;
int16_t middleFSRReading = 0;

// Number of readings to average
const int numberOfReadings = 10;


// ==========================================
// 5. CUTTING STAGES
// ==========================================

const int TOTAL_STAGES = 3;

const char* stageNames[TOTAL_STAGES] = {
  "APPROACH",
  "GRASP",
  "STABILIZE"
};

// Current displayed stage
int currentStage = -1;


// ==========================================
// 6. SENSOR CLASSIFICATION
// ==========================================

// Stage values
const int UNKNOWN_STAGE = -1;
const int APPROACH = 0;
const int GRASP = 1;
const int STABILIZE = 2;


// ==========================================
// 7. THRESHOLDS
// ==========================================

// THUMB FSR
const int thumbFSRApproachMax = 11346;
const int thumbFSRGraspMax = 12152;

// THUMB FLEX
const int thumbFlexStabilizeMax = 225;
const int thumbFlexGraspMax = 231;


// INDEX FSR
const int indexFSRApproachMax = 11390;
const int indexFSRGraspMax = 12193;

// INDEX FLEX
const int indexFlexApproachMax = 168;
const int indexFlexGraspMax = 179;


// MIDDLE FSR
const int middleFSRApproachMax = 11273;
const int middleFSRGraspMax = 12052;

// MIDDLE FLEX
const int middleFlexApproachMax = 515;
const int middleFlexGraspMax = 681;


// ==========================================
// 8. VOTING SCORES
// ==========================================

int approachScore = 0;
int graspScore = 0;
int stabilizeScore = 0;

// Minimum score needed to recognise a stage
const int minimumStageScore = 4;


// ==========================================
// 9. ALERT SETTINGS
// ==========================================

bool alertActive = false;


// ==========================================
// 10. STAGE TRANSITION SETTINGS
// ==========================================

int candidateStage = -1;

unsigned long transitionStartTime = 0;

const unsigned long transitionDelay = 500;


// ==========================================
// 11. SAMPLING SETTINGS
// ==========================================

unsigned long lastReadTime = 0;

const unsigned long sensorInterval = 100;

unsigned long lastPrintTime = 0;

const unsigned long printInterval = 500;


// ==========================================
// 12. SETUP
// ==========================================

void setup() {

  Serial.begin(115200);

  delay(1500);

  // Set Pico ADC resolution
  analogReadResolution(12);


  // Initialise I2C
  Wire.setSDA(SDA_PIN);
  Wire.setSCL(SCL_PIN);
  Wire.begin();


  // Initialise OLED
  if (!display.begin(
    SSD1306_SWITCHCAPVCC,
    SCREEN_ADDRESS
  )) {

    Serial.println("OLED connection failed");

    while (true) {
      delay(100);
    }
  }


  // Initialise ADS1115
  if (!ads.begin(0x48, &Wire)) {

    Serial.println("ADS1115 connection failed");

    while (true) {
      delay(100);
    }
  }

  // ADS1115 gain
  ads.setGain(GAIN_ONE);

  // ADS1115 data rate
  ads.setDataRate(RATE_ADS1115_860SPS);


  // Serial information
  Serial.println("STEADY Automatic Stage Detection");

  Serial.println();

  Serial.println("Flex sensors: GP26, GP27, GP28");

  Serial.println("FSR sensors: A3, A2, A1");

  Serial.println();

  Serial.println("A = Display alert");

  Serial.println("C = Clear alert and return to stage");

  Serial.println();

  Serial.println(
    "time,thumb_FSR,thumb_flex,index_FSR,index_flex,middle_FSR,middle_flex,approach_score,grasp_score,stabilize_score,current_stage"
  );


  // Display home screen
  showHomeScreen();

}


// ==========================================
// 13. MAIN LOOP
// ==========================================

void loop() {

  // Check serial commands
  checkSerialCommands();


  // Read and classify sensors
  if (millis() - lastReadTime >= sensorInterval) {

    lastReadTime = millis();

    readSensors();

    classifySensors();

    if (!alertActive) {
      updateCuttingStage();
    }
  }


  // Print sensor information
  if (millis() - lastPrintTime >= printInterval) {

    lastPrintTime = millis();

    printSensorData();
  }

}


// ==========================================
// 14. READ ALL SIX SENSORS
// ==========================================

void readSensors() {

  // Reset totals
  long thumbFlexTotal = 0;
  long indexFlexTotal = 0;
  long middleFlexTotal = 0;

  long thumbFSRTotal = 0;
  long indexFSRTotal = 0;
  long middleFSRTotal = 0;


  // Collect 10 readings from each sensor
  for (int i = 0; i < numberOfReadings; i++) {

    // FLEX SENSORS
    thumbFlexTotal += analogRead(flexThumbPin);

    indexFlexTotal += analogRead(flexIndexPin);

    middleFlexTotal += analogRead(flexMiddlePin);


    // FSR SENSORS
    thumbFSRTotal += ads.readADC_SingleEnded(
      fsrThumbChannel
    );

    indexFSRTotal += ads.readADC_SingleEnded(
      fsrIndexChannel
    );

    middleFSRTotal += ads.readADC_SingleEnded(
      fsrMiddleChannel
    );

  }


  // Calculate average flex readings
  thumbFlexReading = thumbFlexTotal / numberOfReadings;

  indexFlexReading = indexFlexTotal / numberOfReadings;

  middleFlexReading = middleFlexTotal / numberOfReadings;


  // Calculate average FSR readings
  thumbFSRReading = thumbFSRTotal / numberOfReadings;

  indexFSRReading = indexFSRTotal / numberOfReadings;

  middleFSRReading = middleFSRTotal / numberOfReadings;

}


// ==========================================
// 15. CLASSIFY THUMB FLEX
// ==========================================

int classifyThumbFlex() {

  if (thumbFlexReading >= 232) {
    return APPROACH;
  }

  else if (thumbFlexReading >= 226 &&
           thumbFlexReading <= 231) {
    return GRASP;
  }

  else if (thumbFlexReading <= 225) {
    return STABILIZE;
  }

  return UNKNOWN_STAGE;
}


// ==========================================
// 16. CLASSIFY INDEX FLEX
// ==========================================

int classifyIndexFlex() {

  if (indexFlexReading <= indexFlexApproachMax) {
    return APPROACH;
  }

  else if (indexFlexReading <= indexFlexGraspMax) {
    return GRASP;
  }

  else {
    return STABILIZE;
  }

}


// ==========================================
// 17. CLASSIFY MIDDLE FLEX
// ==========================================

int classifyMiddleFlex() {

  if (middleFlexReading <= middleFlexApproachMax) {
    return APPROACH;
  }

  else if (middleFlexReading <= middleFlexGraspMax) {
    return GRASP;
  }

  else {
    return STABILIZE;
  }

}


// ==========================================
// 18. CLASSIFY THUMB FSR
// ==========================================

int classifyThumbFSR() {

  if (thumbFSRReading <= thumbFSRApproachMax) {
    return APPROACH;
  }

  else if (thumbFSRReading <= thumbFSRGraspMax) {
    return GRASP;
  }

  else {
    return STABILIZE;
  }

}


// ==========================================
// 19. CLASSIFY INDEX FSR
// ==========================================

int classifyIndexFSR() {

  if (indexFSRReading <= indexFSRApproachMax) {
    return APPROACH;
  }

  else if (indexFSRReading <= indexFSRGraspMax) {
    return GRASP;
  }

  else {
    return STABILIZE;
  }

}


// ==========================================
// 20. CLASSIFY MIDDLE FSR
// ==========================================

int classifyMiddleFSR() {

  if (middleFSRReading <= middleFSRApproachMax) {
    return APPROACH;
  }

  else if (middleFSRReading <= middleFSRGraspMax) {
    return GRASP;
  }

  else {
    return STABILIZE;
  }

}


// ==========================================
// 21. ADD SENSOR VOTES
// ==========================================

void addVote(int detectedStage, int weight) {

  if (detectedStage == APPROACH) {
    approachScore += weight;
  }

  else if (detectedStage == GRASP) {
    graspScore += weight;
  }

  else if (detectedStage == STABILIZE) {
    stabilizeScore += weight;
  }

}


// ==========================================
// 22. CLASSIFY ALL SIX SENSORS
// ==========================================

void classifySensors() {

  // Reset scores
  approachScore = 0;
  graspScore = 0;
  stabilizeScore = 0;


  // FLEX SENSOR VOTES
  // Each flex sensor has weight 2

  addVote(classifyThumbFlex(), 2);

  addVote(classifyIndexFlex(), 2);

  addVote(classifyMiddleFlex(), 2);


  // FSR SENSOR VOTES
  // Each FSR sensor has weight 1

  addVote(classifyThumbFSR(), 1);

  addVote(classifyIndexFSR(), 1);

  addVote(classifyMiddleFSR(), 1);

}


// ==========================================
// 23. DETERMINE THE WINNING STAGE
// ==========================================

int determineNextStage() {

  int highestScore = approachScore;

  int winningStage = APPROACH;

  bool tied = false;


  // Check GRASP score
  if (graspScore > highestScore) {

    highestScore = graspScore;

    winningStage = GRASP;

    tied = false;
  }

  else if (graspScore == highestScore) {
    tied = true;
  }


  // Check STABILIZE score
  if (stabilizeScore > highestScore) {

    highestScore = stabilizeScore;

    winningStage = STABILIZE;

    tied = false;
  }

  else if (stabilizeScore == highestScore) {
    tied = true;
  }


  // Reject ties
  if (tied) {
    return UNKNOWN_STAGE;
  }


  // Require minimum score
  if (highestScore < minimumStageScore) {
    return UNKNOWN_STAGE;
  }


  return winningStage;

}


// ==========================================
// 24. UPDATE CUTTING STAGE
// ==========================================

void updateCuttingStage() {

  int nextStage = determineNextStage();


  if (nextStage != UNKNOWN_STAGE &&
      nextStage != currentStage) {

    confirmStageChange(true, nextStage);
  }

  else {

    confirmStageChange(false, nextStage);
  }

}


// ==========================================
// 25. CONFIRM STAGE CHANGE
// ==========================================

void confirmStageChange(bool condition, int nextStage) {

  if (!condition) {

    candidateStage = -1;

    return;
  }


  // Start timer for a new candidate stage
  if (candidateStage != nextStage) {

    candidateStage = nextStage;

    transitionStartTime = millis();
  }


  // Confirm transition after 500 ms
  if (millis() - transitionStartTime >= transitionDelay) {

    if (currentStage != nextStage) {

      currentStage = nextStage;

      showStage(currentStage);

      Serial.print("Stage changed to: ");

      Serial.println(stageNames[currentStage]);
    }

    candidateStage = -1;
  }

}


// ==========================================
// 26. OLED HOME SCREEN
// ==========================================

void showHomeScreen() {

  display.clearDisplay();

  display.setTextColor(SSD1306_WHITE);

  display.setTextWrap(false);


  // Outer border
  display.drawRoundRect(
    2, 2, 124, 60, 5, SSD1306_WHITE
  );


  // Main title
  display.setTextSize(2);

  display.setCursor(28, 14);

  display.println("STEADY");


  // Divider
  display.drawLine(
    14, 37, 114, 37, SSD1306_WHITE
  );


  // Tagline
  display.setTextSize(1);

  display.setCursor(28, 43);

  display.println("YOUR CUTTING");


  display.setCursor(37, 53);

  display.println("ASSISTANT");


  display.display();

}


// ==========================================
// 27. OLED STAGE SCREEN
// ==========================================

void showStage(int stageIndex) {

  display.clearDisplay();


  // Project name
  display.setTextSize(1);

  display.setTextColor(SSD1306_WHITE);

  display.setCursor(0, 0);

  display.println("STEADY");


  // Stage number
  display.setCursor(85, 0);

  display.print(stageIndex + 1);

  display.print("/");

  display.println(TOTAL_STAGES);


  // Separator
  display.drawLine(
    0, 14, 127, 14, SSD1306_WHITE
  );


  // Header
  display.setCursor(0, 23);

  display.println("CURRENT STAGE:");


  // Stage name
  display.setTextSize(2);

  display.setCursor(0, 42);

  display.println(stageNames[stageIndex]);


  display.display();

}


// ==========================================
// 28. OLED ALERT SCREEN
// ==========================================

void showAlert() {

  display.clearDisplay();


  // Project name
  display.setTextSize(1);

  display.setTextColor(SSD1306_WHITE);

  display.setCursor(0, 0);

  display.println("STEADY");


  // Separator
  display.drawLine(
    0, 14, 127, 14, SSD1306_WHITE
  );


  // Alert heading
  display.setTextSize(2);

  display.setCursor(0, 21);

  display.println("ISSUE");


  display.setCursor(0, 39);

  display.println("DETECTED!");


  display.display();

}


// ==========================================
// 29. SERIAL COMMANDS
// ==========================================

void checkSerialCommands() {

  if (Serial.available() > 0) {

    char command = Serial.read();


    if (command == 'A' || command == 'a') {

      alertActive = true;

      candidateStage = -1;

      showAlert();

      Serial.println("Manual alert activated.");
    }


    else if (command == 'C' || command == 'c') {

      alertActive = false;

      candidateStage = -1;

      if (currentStage == -1) {
        showHomeScreen();
      }

      else {
        showStage(currentStage);
      }

      Serial.println("Alert cleared.");
    }

  }

}


// ==========================================
// 30. PRINT SENSOR INFORMATION
// ==========================================

void printSensorData() {

  Serial.print(millis());
  Serial.print(",");


  // THUMB
  Serial.print(thumbFSRReading);
  Serial.print(",");

  Serial.print(thumbFlexReading);
  Serial.print(",");


  // INDEX
  Serial.print(indexFSRReading);
  Serial.print(",");

  Serial.print(indexFlexReading);
  Serial.print(",");


  // MIDDLE
  Serial.print(middleFSRReading);
  Serial.print(",");

  Serial.print(middleFlexReading);
  Serial.print(",");


  // Stage scores
  Serial.print(approachScore);
  Serial.print(",");

  Serial.print(graspScore);
  Serial.print(",");

  Serial.print(stabilizeScore);
  Serial.print(",");


  // Current stage
  if (currentStage == -1) {
    Serial.println("HOME");
  }

  else {
    Serial.println(stageNames[currentStage]);
  }

}
