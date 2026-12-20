
#include <Wire.h>
#include <Adafruit_ADS1X15.h>

// Create ADS1115 object
Adafruit_ADS1115 ads;

// ADS1115 finger channels
const int fsrMiddleChannel = 1;  // A1
const int fsrIndexChannel = 2;   // A2
const int fsrThumbChannel = 3;   // A3

// Variables for sensor readings
int16_t thumbReading = 0;
int16_t indexReading = 0;
int16_t middleReading = 0;

// Number of readings to average
const int numberOfReadings = 10;

// Current pressure label
String currentLabel = "not set";


void setup() {

  Serial.begin(115200);

  // Set up I2C communication
  Wire.setSDA(4);
  Wire.setSCL(5);
  Wire.begin();

  // Start ADS1115
  if (!ads.begin(0x48, &Wire)) {
    Serial.println("ADS1115 not detected!");
    while (1);
  }

  // Set ADC gain for 3.3V sensor circuit
  ads.setGain(GAIN_ONE);

  Serial.println("Three FSR Sensor Data Collection");

  Serial.println("Select pressure level:");
  Serial.println("0 = No pressure");
  Serial.println("1 = Light pressure");
  Serial.println("2 = Moderate pressure");
  Serial.println("3 = Firm pressure");

  Serial.println();

  Serial.println("time(ms),label,thumb,index,middle");
}


void loop() {

  // Check for pressure label from Serial Monitor
  if (Serial.available() > 0) {

    char command = Serial.read();

    if (command == '0') {
      currentLabel = "No pressure";
      Serial.println("Changed to No pressure");
    }

    else if (command == '1') {
      currentLabel = "Light pressure";
      Serial.println("Changed to Light pressure");
    }

    else if (command == '2') {
      currentLabel = "Moderate pressure";
      Serial.println("Changed to Moderate pressure");
    }

    else if (command == '3') {
      currentLabel = "Firm pressure";
      Serial.println("Changed to Firm pressure");
    }
  }


  // Reset total readings
  long thumbTotal = 0;
  long indexTotal = 0;
  long middleTotal = 0;


  // Take 10 readings from each FSR
  for (int i = 0; i < numberOfReadings; i++) {

    thumbTotal = thumbTotal +
                 ads.readADC_SingleEnded(fsrThumbChannel);

    indexTotal = indexTotal +
                 ads.readADC_SingleEnded(fsrIndexChannel);

    middleTotal = middleTotal +
                  ads.readADC_SingleEnded(fsrMiddleChannel);

  }


  // Calculate average readings
  thumbReading = thumbTotal / numberOfReadings;

  indexReading = indexTotal / numberOfReadings;

  middleReading = middleTotal / numberOfReadings;


  // Print sensor data when a label has been selected
  if (currentLabel != "not set") {

    Serial.print(millis());
    Serial.print(",");

    Serial.print(currentLabel);
    Serial.print(",");

    Serial.print(thumbReading);
    Serial.print(",");

    Serial.print(indexReading);
    Serial.print(",");

    Serial.println(middleReading);
  }


  // Wait 100 ms before next collection
  delay(100);

}

