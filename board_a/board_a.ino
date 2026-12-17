#include <SoftwareSerial.h>
SoftwareSerial toB(2, 3);

char buf[64];
int len = 0;

void setup() {
  Serial.begin(9600);
  toB.begin(2400); 
  Serial.println("A ready");
}

void loop() {
  // Send the message from PC to B
  if (Serial.available() > 0) {
    char c = Serial.read();
    if (c == '=' || c == '\n') {
      buf[len] = '\0';
      toB.print(buf);
      toB.print('\n');
      Serial.println("sent to B");
      len = 0;
    } else if (len < 63) {
      buf[len] = c;
      len = len + 1;
    }
  }

  // send the message to PC from B
  if(toB.available() > 0 ) {
    char c = toB.read();
    Serial.print(c);
  }
}