char buf[64];   // Buffer
int len = 0;   

void setup() {
  Serial.begin(9600);
}

void loop() {
  if (Serial.available() > 0) {
    char c = Serial.read();
    if (c == '=' || c == '\n') {
      // ① Null-terminate the string
      buf[len]= '\0';
      // ② Send buf to PC
      Serial.println(buf);
      // ③ Reset len to 0 for next message
      len = 0;
    } else if (len < 63) {   // leave room for '\0' 
      // ④ Append c to buf and increment len
      buf[len] = c;
      len = len + 1;
    }
  }
}