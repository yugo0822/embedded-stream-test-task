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
