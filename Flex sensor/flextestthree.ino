
// FLEX SENSOR PINS
const int thumbFlexPin = 26;   // GP26
const int indexFlexPin = 27;   // GP27
const int middleFlexPin = 28;  // GP28

// SENSOR READINGS
int thumbReading = 0;
int indexReading = 0;
int middleReading = 0;

// CURRENT HAND POSITION
String currentLabel = "not set";

void setup() {
  Serial.begin(115200);
  delay(1500);

  // ADC resolution to 12 bits
  analogReadResolution(12);

  Serial.println("Three flex sensor data collection");
  Serial.println("Select finger position:");
  Serial.println("1 = Straight");
  Serial.println("2 = Slightly bent");
  Serial.println("3 = Fully bent");

  Serial.println();

  // CSV headings
  Serial.println("time(ms),hand_position,thumb,index,middle");
}

void loop() {

  // CHECK SERIAL COMMANDS
  if (Serial.available() > 0) {
    char command = Serial.read();

    if (command == '1') {
      currentLabel = "Straight";
      Serial.println("Position selected: Straight");
    }

    else if (command == '2') {
      currentLabel = "Slightly bent";
      Serial.println("Position selected: Slightly bent");
    }

    else if (command == '3') {
      currentLabel = "Fully bent";
      Serial.println("Position selected: Fully bent");
    }
  }

  // READ ALL THREE FLEX SENSORS
  thumbReading = analogRead(thumbFlexPin);
  indexReading = analogRead(indexFlexPin);
  middleReading = analogRead(middleFlexPin);

  // RECORD SENSOR DATA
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

  delay(100);
}
