#include <SPI.h>
#include <FastRadio.h>

// #define SCK 14
// #define MISO 12
// #define MOSI 13
// #define SS 15
#define MISO 4
#define MOSI 15
#define SCK 6
#define SS 17

CC1101 radio(SCK, MISO, MOSI, SS);

byte txBuff[4] = { 200, 201, 202, 203 };

void setup() {
  Serial.begin(115200);

  while (!Serial);

  Serial.println("Namaste CC1101!");

  pinMode(SCK, OUTPUT);
  pinMode(MISO, INPUT);
  pinMode(MOSI, OUTPUT);
  pinMode(SS, OUTPUT);

  digitalWrite(SS, HIGH);

  // SPI.begin();
  SPI.begin(SCK, MISO, MOSI, SS);

  Serial.print("Looking for radio");
  while (!radio.begin()) {
    Serial.print(".");
    delay(2000);
  }
  Serial.printf("\nRadio initialized! [%d, %d]\n", radio.partnum, radio.version);
}

void loop() {
  if (radio.write(txBuff)) {
    Serial.print("Sent: [");
    for (int i = 0; i < sizeof(txBuff); i++) {
      if (i != 0) Serial.print(", ");
      Serial.print(txBuff[i]);
    }
    Serial.print("] Length: ");
    Serial.println(sizeof(txBuff));
  } else {
    Serial.println("Error sending packet");
  }

  delay(2000);
}
