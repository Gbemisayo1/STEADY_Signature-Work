const int fsrPin = 0; // change fsr pin for raspberry pi pico 2 
int fsrReading = 0;
float voltage = 0.0;

String currentLabel = "not set";


void setup() {
  Serial.begin(115200);

  // ADC resolution to 12 bits (0-4095)
  analogReadResolution(12);

  Serial.println("FSR sensor data collection");
  Serial.println("Select pressure level");
  Serial.println("0 = No pressure");
  Serial.println("1 = Light pressure");
  Serial.println("2 = Moderate pressure");
  Serial.println("3 = Firm pressure");

  Serial.println();
  Serial.println("time(ms), label, reading, voltage");

}

void loop() {
  if(Serial.available() > 0){
    char command = Serial.read();

    if(command == '0'){
      currentLabel = "No pressure";
      Serial.println("Changed to No pressure");
    }

    else if (command == '1'){
      currentLabel = "Light pressure";
      Serial.println("Changed to Light pressure");
    }

    else if (command == '2'){
      currentLabel = "Moderate pressure";
      Serial.println("Changed to Moderate pressure");
    }

    else if(command == '3'){
      currentLabel = "Firm pressure";
      Serial.println("Changed to Firm pressure");
    }
  }

  // Original sensor reading 
  fsrReading = analogRead(fsrPin);
  
  // Convert reading to voltage 
  voltage = fsrReading * (3.3/4095.0);

  // Record sensor data 
  if (currentLabel != "not set" ){

    Serial.print(millis());
    Serial.print(","); 

    Serial.print(currentLabel);
    Serial.print(","); 

    Serial.print(4095 - fsrReading);
    Serial.print(","); 

    Serial.println(voltage, 3);
  }
   
  delay(100);

}

