#include <SoftwareSerial.h>
SoftwareSerial toB(2, 3);   // receive on pin 2, send on pin 3

char buf[64];
int len = 0;
bool tooLong = false;

void setup() {
  Serial.begin(9600);       // PC
  toB.begin(2400);          // board B
  Serial.println("A ready");
}

void loop() {
  // Send the expression from the PC to B
  if (Serial.available() > 0) {
    char c = Serial.read();
    if (c == '=' || c == '\n') {
      buf[len] = '\0';
      if (tooLong) {
        Serial.println("ERR LONG (max 63 characters)");
      } else {
        toB.print(buf);
        toB.print('\n');
      }
      len = 0;
      tooLong = false;
    } else if (c == '\r') {
      // ignore: some serial monitors send "\r\n"
    } else if (len < 63) {
      buf[len] = c;
      len++;
    } else {
      tooLong = true;
    }
  }

  // Forward B's reply to the PC
  if (toB.available() > 0) {
    char c = toB.read();
    Serial.print(c);
  }
}