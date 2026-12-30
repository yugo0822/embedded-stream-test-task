# Daily Progress Log

## 12/16

- Defined `=` as the end-of-message delimiter.
- Tested with `1+2=` and `5=` and confirmed they work as expected.
  - File: `board_a/board_a.ino`

## 12/17

- A printed "sent to B", but B received nothing. Wiring and code looked correct. Ran the same code in simavr with help from an LLM, and it worked there. Hypothesis: Tinkercad does not keep the two boards closely in sync at 9600 baud. Next: try 300 baud.
- Changed the board-to-board link from 9600 to 300 baud, and B now replies correctly. This supports the idea that the simulator does not keep the two boards closely in sync. Trade-off: each character takes about 33 ms, so a 15-character expression takes about 0.5 s to send.
- At 4800 baud, 1+2= worked but the longer -sqrt(2+4.25*8)= came back garbled. At 2400 baud it was correct every time (10 tries).
Decision: use 2400 baud in the simulator.
Lesson: a short test message was not enough to find the problem. Corrupted data could still look like a valid expression, so the link needs error detection.
  - File: `board_a/board_a.ino`, `board_b/board_b.ino`

## 12/25

- Developed the expression evaluator on the laptop first, so it can be tested quickly and separately from the communication link. It will be copied into board B once it passes tests.
  - File: `pc_tests/calc.cpp`
- 15 hand-written tests pass. Random test against Python (script written with Claude): 1000 expressions, 1000 passed, 0 failed, error case(division by zero, sqrt of a negative number).
  - File: `pc_tests/random_test.py`
- Moved the evaluator into board B. End-to-end in Tinkercad: -sqrt(2+4.25*8) → -6.0. Long input is rejected instead of cut, because a cut expression can still be valid and give a wrong answer. Memory per nesting level measured with simavr (with Claude's help): about 26 bytes, so depth is limited to 20.
  - File: `board_a/board_a.ino`, `board_b/board_b.ino`

## 12/26 — Framing and CRC

- Frame format: `$<seq>:<text>#<CRC16>\n`. Used `#` instead of `*`, because `*` is multiplication.
- Damaged frames are dropped. A will resend after a timeout (next step).
- Results: 2400 baud 10/10 correct. 4800 baud: 1 correct, 4 dropped, 0 wrong.

## 12/27　— Retry and a lost-character bug

- A now waits up to 1 s for a reply with the same sequence number, and resends up to 5 times.
- Tests passed: damaged frame is resent and answered on attempt 2; with a wire removed, A gives up after 5 tries.
- Bug: sending "1+2=3*4=5-1=" gave "3*45-11+2" = 126, a wrong answer with no warning.
The '=' characters were lost between the PC and A, before A adds the CRC.
Cause: SoftwareSerial pauses other work while sending, and at 9600 baud too many PC characters arrived.
- Fix: lowered the PC link from 9600 to 2400 baud (same speed as the A–B link),
so only about 1 character arrives while A sends one. All tests pass, including several expressions sent at once.

## 12/29 & 12/30

  - Added a test mode on A: `?=` sends `-sqrt(2+4.25*8)` 100 times and prints a summary. Baseline at 2400 baud: 100/100 correct.
  - The 4800 baud test could not show what the CRC adds: most damaged frames lost their shape and were dropped anyway.
  - New test: A flips one random bit in 20% of sends after the CRC, on a clean 2400 baud link (100 runs each):
    - CRC and retry: 100 correct, 0 wrong
    - CRC, no retry: 76 correct, 24 no answer, 0 wrong
    - No CRC, no retry: 76 correct, 18 ERR, 5 silent wrong answers, 1 no answer
  - Add `README.md` and add a concise discription about project
  - Create design document draft
  