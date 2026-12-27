#include <SoftwareSerial.h>
SoftwareSerial toA(2, 3);   // receive on pin 2, send on pin 3

char frame[80];             
int flen = 0;
bool inFrame = false;

// ===== paste from calc.cpp: from "const char* s;" to the end of evaluate() =====
const char* s;        // the expression
int pos;              // where we are reading now
const char* error;    // NULL = no error, otherwise a short code
int depth;            // how many (), sqrt() and minus signs we are inside
const int MAX_DEPTH = 20;

void fail(const char* code) {
  if (error == NULL) {
    error = code;     // keep only the first error
  }
}

bool isDigit(char c) {
  return c >= '0' && c <= '9';
}

double parseExpression();   // defined further down

// number
double parseNumber() {
  double value = 0;
  double scale = 1;
  int digits = 0;
  while (isDigit(s[pos])) {
    value = value * 10 + (s[pos] - '0');
    digits++;
    pos++;
  }
  if (s[pos] == '.') {
    pos++;
    while (isDigit(s[pos])) {
      value = value * 10 + (s[pos] - '0');
      scale *= 10;
      digits++;
      pos++;
    }
  }
  if (digits == 0) {
    fail("SYNTAX");   // no number here: "1++2", "abc", ""
  }
  return value / scale;
}

// factor: a number, (expression), sqrt(expression) or -factor
double parseFactor() {
  depth++;
  double value;
  if (depth > MAX_DEPTH) {
    fail("DEPTH");    // too deep: protects the Uno's small memory
    value = 0;
  } else if (s[pos] == '-') {
    pos++;
    value = -parseFactor();
  } else if (s[pos] == '(') {
    pos++;
    value = parseExpression();
    if (s[pos] == ')') {
      pos++;
    } else {
      fail("SYNTAX"); // missing ')'
    }
  } else if (strncmp(s + pos, "sqrt(", 5) == 0) {
    pos += 4;
    double inside = parseFactor();
    if (inside < 0) {
        fail("SQRT");
        value = 0;
    } else {
        value = sqrt(inside);
    }
  } else {
    value = parseNumber();
  }
  depth--;
  return value;
}

// term: factors joined by * and /
double parseTerm() {
  double value = parseFactor();
  while (s[pos] == '*' || s[pos] == '/') {
    char op = s[pos];
    pos++;
    double right = parseFactor();
    if (op == '*') {
      value = value * right;
    } else {
      if (right == 0) {
        fail("DIV0");
        value = 0;
      } else {
        value = value / right;
      }
    }
  }
  return value;
}

// expression: terms joined by + and -
double parseExpression() {
  double value = parseTerm();
  while (s[pos] == '+' || s[pos] == '-') {
    char op = s[pos];
    pos++;
    double right = parseTerm();
    if (op == '+') {
      value = value + right;
    } else {
      value = value - right;
    }
  }
  return value;
}

double evaluate(const char* text) {
  s = text;
  pos = 0;
  error = NULL;
  depth = 0;
  double value = parseExpression();
  if (s[pos] != '\0') {
    fail("SYNTAX");     // characters left over: "1+2)", "1 + 2"
  }
  if (isinf(value)) {
    fail("OVERFLOW");   // too big to store
  }
  return value;
}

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
  uint16_t computed = crc16(f, hash - f);
  if (computed != received) {
    return NULL;                         // CRC does not match
  }
  if (f[0] < '0' || f[0] > '9' || f[1] != ':') {
    return NULL;                         // bad header
  }
  *hash = '\0';                          // cut the text at '#'
  return f + 2;
}


// ===== paste from frame.cpp: crc16() and checkFrame() =====
// Writes the result as text: up to 4 decimals, trailing zeros removed (-6.0, 4.25, 0.3333)
void formatResult(double value, char* out) {
  dtostrf(value, 1, 4, out);   // "-6.0000"
  int n = strlen(out);
  while (out[n - 1] == '0' && out[n - 2] != '.') {
    n--;                       // drop zeros at the end, keep one digit after '.'
  }
  out[n] = '\0';
}

// Sends "$<seq>:<text>#<CRC>\n" to A
void sendFrame(char seq, const char* text) {
  char body[60];
  snprintf(body, sizeof(body), "%c:%s", seq, text);
  char crcText[5];
  snprintf(crcText, sizeof(crcText), "%04X", crc16(body, strlen(body)));
  toA.print('$');
  toA.print(body);
  toA.print('#');
  toA.print(crcText);
  toA.print('\n');
}

// Evaluates the expression and replies with the same sequence number
void reply(char seq, const char* expression) {
  double value = evaluate(expression);
  if (error != NULL) {
    char msg[16];
    snprintf(msg, sizeof(msg), "ERR %s", error);
    sendFrame(seq, msg);
  } else {
    char out[48];
    formatResult(value, out);
    sendFrame(seq, out);
  }
}

void setup() {
  Serial.begin(2400);          // PC (for debugging)
  toA.begin(2400);             // board A
  Serial.println("B ready");
}

void loop() {
  if (toA.available() > 0) {
    char c = toA.read();
    if (c == '$') {                 // start of a frame (also recovers after noise)
      inFrame = true;
      flen = 0;
    } else if (!inFrame) {
      // outside a frame: ignore
    } else if (c == '\n') {         // end of a frame
      frame[flen] = '\0';
      inFrame = false;
      char* expression = checkFrame(frame);
      if (expression == NULL) {
        Serial.println("damaged frame: ignored");
      } else {
        char seq = frame[0];
        Serial.print("seq ");
        Serial.print(seq);
        Serial.print(": ");
        Serial.println(expression);
        reply(seq, expression);
      }
    } else if (flen < 79) {
      frame[flen] = c;
      flen++;
    } else {
      inFrame = false;              // too long: drop it
      Serial.println("frame too long: ignored");
    }
  }
}