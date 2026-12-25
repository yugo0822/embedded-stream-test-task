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
