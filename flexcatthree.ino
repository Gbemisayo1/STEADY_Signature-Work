
// STEADY - Combined Three Flex Sensor Classification
// Raspberry Pi Pico 2

// FLEX SENSOR PINS
const int thumbFlexPin = 26;
const int indexFlexPin = 27;
const int middleFlexPin = 28;

// SENSOR READINGS
int thumbReading = 0;
int indexReading = 0;
int middleReading = 0;

// NUMBER OF READINGS TO AVERAGE
const int numberOfSamples = 10;

// OVERALL HAND POSITION
String handPosition = "Transition / uncertain";


void setup() {

  Serial.begin(115200);
  delay(1500);

  analogReadResolution(12);

  Serial.println("STEADY - Combined Flex Sensor Classification");
  Serial.println();

  Serial.println("Time(ms),Thumb,Index,Middle,Hand Position");
}


void loop() {

  // TOTALS FOR AVERAGING
  long thumbTotal = 0;
  long indexTotal = 0;
  long middleTotal = 0;


  // COLLECT 10 READINGS FROM EACH SENSOR
  for (int i = 0; i < numberOfSamples; i++) {

    thumbTotal = thumbTotal + analogRead(thumbFlexPin);

    indexTotal = indexTotal + analogRead(indexFlexPin);

    middleTotal = middleTotal + analogRead(middleFlexPin);

    delay(5);
  }


  // CALCULATE AVERAGE READINGS
  thumbReading = thumbTotal / numberOfSamples;

  indexReading = indexTotal / numberOfSamples;

  middleReading = middleTotal / numberOfSamples;


  // CHECK IF ALL THREE FINGERS ARE STRAIGHT
  if (
    thumbReading >= 0 && thumbReading <= 214 &&
    indexReading >= 0 && indexReading <= 156 &&
    middleReading >= 0 && middleReading <= 163
  ) {

    handPosition = "Straight";
  }


  // CHECK IF ALL THREE FINGERS ARE SLIGHTLY BENT
  else if (
    thumbReading >= 216 && thumbReading <= 280 &&
    indexReading >= 158 && indexReading <= 171 &&
    middleReading >= 243 && middleReading <= 283
  ) {

    handPosition = "Slightly bent";
  }


  // CHECK IF ALL THREE FINGERS ARE FULLY BENT
  else if (
    thumbReading >= 290 && thumbReading <= 384 &&
    indexReading >= 173 && indexReading <= 203 &&
    middleReading >= 315 && middleReading <= 500
  ) {

    handPosition = "Fully bent";
  }


  // OTHERWISE, POSITION IS UNCERTAIN
  else {

    handPosition = "Transition / uncertain";
  }


  // DISPLAY RESULTS IN SERIAL MONITOR
  Serial.print(millis());
  Serial.print(",");

  Serial.print(thumbReading);
  Serial.print(",");

  Serial.print(indexReading);
  Serial.print(",");

  Serial.print(middleReading);
  Serial.print(",");

  Serial.println(handPosition);


  delay(100);
}
