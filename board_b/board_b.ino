#include <SoftwareSerial.h>
SoftwareSerial toA(2, 3);   // receive on pin 2, send on pin 3

char buf[64];
int len = 0;
bool tooLong = false;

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

// Writes the result as text: up to 4 decimals, trailing zeros removed (-6.0, 4.25, 0.3333)
void formatResult(double value, char* out) {
  dtostrf(value, 1, 4, out);   // "-6.0000"
  int n = strlen(out);
  while (out[n - 1] == '0' && out[n - 2] != '.') {
    n--;                       // drop zeros at the end, keep one digit after '.'
  }
  out[n] = '\0';
}

void setup() {
  Serial.begin(9600);          // PC (for debugging)
  toA.begin(2400);             // board A
  Serial.println("B ready");
}

void loop() {
  if (toA.available() > 0) {
    char c = toA.read();
    if (c == '\n') {
      buf[len] = '\0';
      Serial.println(buf);     // show what arrived
      if (tooLong) {
        toA.print("ERR LONG");
      } else {
        double value = evaluate(buf);
        if (error != NULL) {
          toA.print("ERR ");
          toA.print(error);
        } else {
          char out[48];
          formatResult(value, out);
          toA.print(out);
        }
      }
      toA.print('\n');
      len = 0;
      tooLong = false;
    } else if (len < 63) {
      buf[len] = c;
      len++;
    } else {
      tooLong = true;          // too long: don't cut it, report an error
    }
  }
}