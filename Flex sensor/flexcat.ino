
const int flexPin = 1; // change to raspberry pie pin 

// Sensor reading variables
int flexReading = 0;
int stableReading = 0;

// Number of readings to average
const int numberOfSamples = 10;

// Hand position
String handPosition = "Transition / uncertain";


// Classification thresholds (change threshold after test)
const int straightMin = 120;
const int straightMax = 220;

const int partialMin = 280;
const int partialMax = 650;

const int fullMin = 850;
const int fullMax = 1100;


void setup() {

  Serial.begin(115200);
  delay(1500);

  analogReadResolution(12);

  Serial.println("STEADY - Flex Sensor Classification");
  Serial.println();

  Serial.println("Time(ms), Flex Reading, Hand Position");
}


void loop() {

  // Collect multiple sensor readings
  long total = 0;

  for (int i = 0; i < numberOfSamples; i++) {

    total += analogRead(flexPin);

    delay(5);
  }

  // Calculate average reading
  stableReading = total / numberOfSamples;


  // Classify hand position
  if (stableReading >= straightMin &&
      stableReading <= straightMax) {

    handPosition = "Straight";
  }

  else if (stableReading >= partialMin &&
           stableReading <= partialMax) {

    handPosition = "Partially bent";
  }

  else if (stableReading >= fullMin &&
           stableReading <= fullMax) {

    handPosition = "Fully bent";
  }

  else {

    handPosition = "Transition / uncertain";
  }


  // Display collected data
  Serial.print(millis());
  Serial.print(",");

  Serial.print(stableReading);
  Serial.print(",");

  Serial.println(handPosition);


  delay(100);
}

