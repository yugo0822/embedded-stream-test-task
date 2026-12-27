#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>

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

void test(const char* name, char* f, const char* expected) {
  char* text = checkFrame(f);
  const char* got = (text == NULL) ? "damaged" : text;
  printf("%s  %-14s -> %s (expected %s)\n",
         strcmp(got, expected) == 0 ? "ok  " : "FAIL", name, got, expected);
}

int main() {
  printf("CRC of \"123456789\" = %04X (expected 29B1)\n", crc16("123456789", 9));

  char good[] = "3:1+2#89EA";
  char flipped[] = "3:0+2#89EA";   // one bit changed: '1' -> '0'
  char swapped[] = "3:21*3#BBB9";  // "12" swapped to "21", CRC made for "3:12*3"
  char noCrc[] = "3:1+2";
  char badHeader[] = "x1+2#89EA";

  test("good", good, "1+2");
  test("flipped bit", flipped, "damaged");
  test("swapped", swapped, "damaged");
  test("no CRC", noCrc, "damaged");
  test("bad header", badHeader, "damaged");
  return 0;
}