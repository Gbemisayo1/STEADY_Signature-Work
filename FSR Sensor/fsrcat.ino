
const int fsrPin = 0; // change to raspberry pin

int fsrReading = 0;
int invertedReading = 0;
int stableReading = 0;

const int numberOfSamples = 10;

String pressureLevel = "Not set";


// Pressure thresholds (change accordingly)
const int noPressureMin = 0;
const int noPressureMax = 100;

const int lightPressureMin = 1000;
const int lightPressureMax = 2850;

const int firmPressureMin = 2900;
const int firmPressureMax = 3800;


void setup() {

  Serial.begin(115200);
  delay(1500);

  analogReadResolution(12);

  Serial.println("STEADY - FSR Classification");
  Serial.println();

  Serial.println("Time(ms), FSR Reading, Pressure Level");
}


void loop() {

  long total = 0;

  // Collect multiple raw readings
  for (int i = 0; i < numberOfSamples; i++) {

    fsrReading = analogRead(fsrPin);

    // Invert each reading
    invertedReading = 4095 - fsrReading;

    total += invertedReading;

    delay(5);
  }

  // Calculate average inverted reading
  stableReading = total / numberOfSamples;


  // Classify pressure
  if (stableReading >= noPressureMin &&
      stableReading <= noPressureMax) {

    pressureLevel = "No pressure";
  }

  else if (stableReading >= lightPressureMin &&
           stableReading <= lightPressureMax) {

    pressureLevel = "Light pressure";
  }

  else if (stableReading >= firmPressureMin &&
           stableReading <= firmPressureMax) {

    pressureLevel = "Firm pressure";
  }

  else {

    pressureLevel = "Transition / uncertain";
  }


  // Display data
  Serial.print(millis());
  Serial.print(",");

  Serial.print(stableReading);
  Serial.print(",");

  Serial.println(pressureLevel);


  delay(100);
}
