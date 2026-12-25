#include <stdio.h>
#include <string.h>
#include <math.h>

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

void check(const char* text, double expected) {
  double got = evaluate(text);
  if (error == NULL && fabs(got - expected) < 1e-9) {
    printf("ok    %s = %g\n", text, got);
  } else {
    printf("FAIL  %s = %g %s (expected %g)\n", text, got, error ? error : "", expected);
  }
}

void checkError(const char* text, const char* expected) {
  evaluate(text);
  if (error != NULL && strcmp(error, expected) == 0) {
    printf("ok    %s -> ERR %s\n", text, error);
  } else {
    printf("FAIL  %s -> %s (expected ERR %s)\n", text, error ? error : "no error", expected);
  }
}

int main(int argc, char** argv) {
  if (argc > 1) {                   // ./calc "2*(3+4)"
    double value = evaluate(argv[1]);
    if (error != NULL) {
      printf("ERR %s\n", error);
    } else {
      printf("%.17g\n", value);
    }
    return 0;
  }
  check("1+2", 3);
  check("10-2-3", 5);
  check("4.25", 4.25);
  check("1+2*3", 7);
  check("8/4/2", 1);
  check("2+4.25*8", 36);
  check("(1+2)*3", 9);
  check("8/(4/2)", 4);
  check("1-(2-3)", 2);
  check("((2))", 2);
  check("-3+5", 2);
  check("2*-3", -6);
  check("--3", 3);
  check("sqrt(16)", 4);
  check("-sqrt(2+4.25*8)", -6);
  check("0", 0);
  check("0*5", 0);
  check("(((((((((((((((((((1)))))))))))))))))))", 1);
  checkError("(1+2", "SYNTAX");
  checkError("1+2)", "SYNTAX");
  checkError("1++2", "SYNTAX");
  checkError("abc", "SYNTAX");
  checkError("sqrt16", "SYNTAX");
  checkError("", "SYNTAX");
  checkError("1 + 2", "SYNTAX");
  checkError("1/0", "DIV0");
  checkError("1/(2-2)", "DIV0");
  checkError("sqrt(-4)", "SQRT");
  checkError("((((((((((((((((((((1))))))))))))))))))))", "DEPTH");
  return 0;
}