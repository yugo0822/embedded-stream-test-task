#include <SoftwareSerial.h>
SoftwareSerial toA(2, 3);   // receive on pin 2, send on pin 3

char buf[64];
int len = 0;

void setup() {
  Serial.begin(9600);       // PC (for debugging)
  toA.begin(2400);           // board A
  Serial.println("B ready");
}

void loop() {
  if (toA.available() > 0) {
    char c = toA.read();
    if (c == '\n') {
      buf[len] = '\0';
      Serial.println(buf);  // show the message from A
      toA.print("B:");
      toA.print(buf);
      toA.print('\n');
      len = 0;
    } else if (len < 63) {
      buf[len] = c;
      len = len + 1;
    }
  }
}