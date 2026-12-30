#include <SoftwareSerial.h>
SoftwareSerial toB(2, 3);   // receive on pin 2, send on pin 3

const unsigned long TIMEOUT_MS = 1000;   // wait this long for a reply before sending again
const int MAX_ATTEMPTS = 5;              // give up after this many sends

char line[64];              // expression being typed on the PC
int len = 0;
bool tooLong = false;

char pending[64];           // expression waiting for its answer
bool waiting = false;       // true while we wait for B's reply
int attempts = 0;           // how many times this expression has been sent
unsigned long sentAt = 0;   // millis() when the last frame was sent

char frame[80];             // reply frame from B, without '$' and '\n'
int flen = 0;
bool inFrame = false;

char seq = '0';             // sequence number: '0' to '9', then back to '0'

// Test mode: type "?=" to send TEST_EXPR TEST_RUNS times and count the results
const char* TEST_EXPR = "-sqrt(2+4.25*8)";
const char* TEST_ANSWER = "-6.0";
const int TEST_RUNS = 100;
const int DAMAGE_PERCENT = 20;  // share of test sends that get one bit flipped after the CRC (0 = none)
bool testing = false;
int testLeft = 0;
int testFirstTry = 0;       // correct on the first send
int testRetried = 0;        // correct after one or more resends
int testErrReply = 0;       // an ERR reply: B noticed the expression was bad
int testWrong = 0;          // a number that is not TEST_ANSWER: a silent wrong answer
int testDamaged = 0;        // sends damaged on purpose
int testGaveUp = 0;         // no valid reply after MAX_ATTEMPTS sends

// CRC-16/CCITT, start value 0xFFFF (the check CCSDS uses for spacecraft frames)
uint16_t crc16(const char* data, int n) {
  uint16_t crc = 0xFFFF;
  for (int i = 0; i < n; i++) {
    uint16_t b = (unsigned char)data[i];
    crc ^= b << 8;                       // mix the next character into the top 8 bits
    for (int bit = 0; bit < 8; bit++) {  // then process those 8 bits one by one
      if (crc & 0x8000) {
        crc = (crc << 1) ^ 0x1021;
      } else {
        crc = crc << 1;
      }
    }
  }
  return crc;
}

// Checks a frame like "3:1+2#89EA" ('$' and '\n' already removed).
// Returns the text ("1+2"), or NULL if the frame is damaged.
char* checkFrame(char* f) {
  char* hash = strrchr(f, '#');          // the last '#'
  if (hash == NULL || strlen(hash + 1) != 4) {
    return NULL;                         // no CRC
  }
  char* end;
  long received = strtol(hash + 1, &end, 16);
  if (*end != '\0') {
    return NULL;                         // CRC is not 4 hex digits
  }
  uint16_t computed = crc16(f, hash - f);   // characters before '#'
  if (computed != received) {
    return NULL;                         // CRC does not match
  }
  if (f[0] < '0' || f[0] > '9' || f[1] != ':') {
    return NULL;                         // bad header
  }
  *hash = '\0';                          // cut the text at '#'
  return f + 2;
}

// Sends "$<seq>:<pending>#<CRC>\n" to B.
// damage = true flips one bit AFTER the CRC is made, to test the check.
void sendFrame(bool damage) {
  char body[70];
  snprintf(body, sizeof(body), "%c:%s", seq, pending);
  char crcText[5];
  snprintf(crcText, sizeof(crcText), "%04X", crc16(body, strlen(body)));
  if (damage && body[2] != '\0') {
    body[2] ^= 0x01;        // flip the lowest bit of the first character: '1' -> '0'
  }
  if (testing && random(100) < DAMAGE_PERCENT) {
    int textLen = strlen(body) - 2;          // characters after "<seq>:"
    if (textLen > 0) {
      int i = 2 + random(textLen);           // a random character of the text
      body[i] ^= 1 << random(8);             // flip one random bit of it
      testDamaged++;
    }
  }
  Serial.print("sent $");
  Serial.print(body);
  Serial.print('#');
  Serial.println(crcText);
  toB.print('$');
  toB.print(body);
  toB.print('#');
  toB.print(crcText);
  toB.print('\n');
  attempts++;
  sentAt = millis();
}

// Starts sending a new expression
void startNew(const char* expression, bool damage) {
  strcpy(pending, expression);
  attempts = 0;
  waiting = true;
  sendFrame(damage);
}

// Done with this expression (answered or gave up): move to the next sequence number
void finish() {
  waiting = false;
  if (seq == '9') {
    seq = '0';
  } else {
    seq++;
  }
}

void setup() {
  Serial.begin(2400);       // PC (same speed as the link, so no characters are lost while A sends)
  toB.begin(2400);          // board B
  randomSeed(1);            // same damage pattern every run, so settings can be compared
  Serial.println("A ready");
}

void loop() {
  // 0. Test mode: start the next run, or print the summary when all runs are done
  if (testing && !waiting) {
    if (testLeft > 0) {
      testLeft--;
      startNew(TEST_EXPR, false);
    } else {
      testing = false;
      Serial.print("TEST DONE: first try ");
      Serial.print(testFirstTry);
      Serial.print(", after retry ");
      Serial.print(testRetried);
      Serial.print(", ERR reply ");
      Serial.print(testErrReply);
      Serial.print(", wrong number ");
      Serial.print(testWrong);
      Serial.print(", gave up ");
      Serial.print(testGaveUp);
      Serial.print("  (damaged sends: ");
      Serial.print(testDamaged);
      Serial.println(")");
    }
  }

  // 1. Expression from the PC. While waiting or testing, new input stays in the Serial buffer.
  if (!waiting && !testing && Serial.available() > 0) {
    char c = Serial.read();
    if (c == '=' || c == '\n') {
      line[len] = '\0';
      if (tooLong) {
        Serial.println("ERR LONG (max 63 characters)");
      } else if (line[0] == '?') {   // "?=": start the test run
        testing = true;
        testLeft = TEST_RUNS;
        testFirstTry = 0;
        testRetried = 0;
        testErrReply = 0;
        testWrong = 0;
        testGaveUp = 0;
        testDamaged = 0;
        Serial.println("TEST START");
      } else if (line[0] == '!') {
        startNew(line + 1, true);   // "!1+2=": damage the first send only (test)
      } else {
        startNew(line, false);
      }
      len = 0;
      tooLong = false;
    } else if (c == '\r') {
      // ignore: some serial monitors send "\r\n"
    } else if (c == ' ' && len == 0) {
      // ignore spaces before the expression starts
    } else if (len < 63) {
      line[len] = c;
      len++;
    } else {
      tooLong = true;
    }
  }

  // 2. Reply frame from B
  if (toB.available() > 0) {
    char c = toB.read();
    if (c == '$') {
      inFrame = true;
      flen = 0;
    } else if (!inFrame) {
      // outside a frame: ignore
    } else if (c == '\n') {
      frame[flen] = '\0';
      inFrame = false;
      char* text = checkFrame(frame);
      if (text == NULL) {
        Serial.println("damaged reply: ignored");
      } else if (!waiting || frame[0] != seq) {
        Serial.println("old reply: ignored");   // not the answer we are waiting for
      } else {
        Serial.print("reply [seq ");
        Serial.print(seq);
        Serial.print("] ");
        Serial.print(text);
        Serial.print("  (attempt ");
        Serial.print(attempts);
        Serial.println(")");
        if (testing) {
          if (strcmp(text, TEST_ANSWER) == 0) {
            if (attempts == 1) {
              testFirstTry++;
            } else {
              testRetried++;
            }
          } else if (strncmp(text, "ERR", 3) == 0) {
            testErrReply++;
          } else {
            testWrong++;
          }
        }
        finish();
      }
    } else if (flen < 79) {
      frame[flen] = c;
      flen++;
    } else {
      inFrame = false;
    }
  }

  // 3. No reply in time: send again, or give up
  if (waiting && millis() - sentAt > TIMEOUT_MS) {
    if (attempts < MAX_ATTEMPTS) {
      Serial.println("no reply: sending again");
      sendFrame(false);
    } else {
      Serial.print("ERR TIMEOUT (max ");
      Serial.print(MAX_ATTEMPTS);
      Serial.println(" attempts)");
      if (testing) {
        testGaveUp++;
      }
      finish();
    }
  }
}