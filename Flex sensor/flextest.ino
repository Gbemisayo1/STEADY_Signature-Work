const int flexPin = 26; // change flex pin to raspberry pi pin
int flexReading = 0;

String currentLabel = "not set";


void setup() {
  Serial.begin(115200);
  delay(1500);

  // ADC resolution to 12 bits
  analogReadResolution(12);


  Serial.println("Flex sensor data collection");
  Serial.println("Select finger position:");
  Serial.println("1= Straight");
  Serial.println("2= Slightly bent");
  Serial.println("3= Fully bent");

  Serial.println();
  Serial.println("time(ms), hand position, flex reading");

}

void loop() {
  if(Serial.available() > 0){
    char command = Serial.read();

    if(command == '1'){
      currentLabel = "Straight";
      Serial.println("Position selected: Straight");
    }

    else if (command == '2'){
      currentLabel = "Slightly bent";
      Serial.println("Position selected: Slightly bent");
    }

    else if (command == '3'){
      currentLabel = "Fully bent";
      Serial.println("Position selected: Fully bent");
    }
  }
  
  // Original sensor reading 
  flexReading = analogRead(flexPin);


  // Record sensor data 
  if (currentLabel != "not set" ){

    Serial.print(millis());
    Serial.print(","); 

    Serial.print(currentLabel);
    Serial.print(","); 

    Serial.println(flexReading);
 
  }
   
  delay(100);

}
