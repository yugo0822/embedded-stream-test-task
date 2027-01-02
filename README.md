# Embedded Stream Test Task: a calculator across two Arduino boards

Board A reads an arithmetic expression from the PC and sends it to board B over a serial link. Board B evaluates it and sends the result back. Every message carries a sequence number and a CRC-16, and A resends a message that gets no valid reply within 1 s.

Built and tested in Tinkercad with two simulated Arduino Uno boards.

![Wiring of boards A and B](images/circuit.png)

## Run it

1. Open the Tinkercad project (TODO: share link), or build the wiring below and paste `board_a/board_a.ino` into board A and `board_b/board_b.ino` into board B.
2. Start the simulation, select board A in the code panel and open its serial monitor.
3. Type an expression that ends with `=` and send it:

```
-sqrt(2+4.25*8)=
```

A prints the frame it sent and the answer:

```
sent $0:-sqrt(2+4.25*8)#8E73
reply [seq 0] -6.0  (attempt 1)
```

### Wiring

| Board A | Board B | Purpose |
| --- | --- | --- |
| pin 3 | pin 2 | A sends, B receives |
| pin 2 | pin 3 | B sends, A receives |
| GND | GND | Common ground |

The A–B link and the PC link both run at 2400 baud (see [Design notes](#design-notes)).

## What it accepts

- Numbers with decimals: `12`, `4.25`
- `+ - * /` with the usual precedence, brackets, `sqrt(...)` and the minus sign: `2*-3`, `--3`
- No spaces inside an expression, at most 63 characters, at most 20 nested levels
- Results have up to 4 decimals, with trailing zeros removed: `-6.0`, `0.3333`

| Input | Reply |
| --- | --- |
| `1/0` | `ERR DIV0` |
| `sqrt(-4)` | `ERR SQRT` |
| `(1+2`, `1+2)`, `1 +2`, `abc` | `ERR SYNTAX` |
| More than 20 nested levels | `ERR DEPTH` |
| A result too large to store | `ERR OVERFLOW` |
| 64 characters or more | `ERR LONG` (A rejects it and sends nothing) |

## Protocol

Each message is one text frame: `$<seq>:<text>#<CRC16>\n`, for example `$0:-sqrt(2+4.25*8)#8E73`.

| Part | Meaning |
| --- | --- |
| `$` | Start of frame; the receiver restarts here after noise |
| `seq` | Sequence number, 0 to 9; a reply carries the number of its request |
| `text` | The expression (A to B), or the result or error code (B to A) |
| `#` + 4 hex digits | CRC-16/CCITT (start value 0xFFFF) over the characters between `$` and `#` |
| `\n` | End of frame |

- B drops a frame whose CRC or format is wrong, without replying.
- A waits up to 1 s for a reply with the same sequence number. Otherwise it resends the same frame, up to 5 times, then prints `ERR TIMEOUT (max 5 attempts)`. A reply with another sequence number is ignored.

## Test commands

Typed into board A's serial monitor:

| Command | What it does |
| --- | --- |
| `!1+2=` | Flips one bit of the first send after the CRC is made. B drops it, A resends, and the answer `3.0` arrives on attempt 2 |
| `?=` | Sends `-sqrt(2+4.25*8)` 100 times. 20% of sends get one random bit flipped after the CRC (fixed random seed). Prints one summary line |

## Results

Tinkercad, 100 runs per setting, 20% of sends damaged on purpose by `?=`. For "No CRC", the CRC comparison was turned off at B, the only side that receives damaged frames.

| Setting | Correct, first try | Correct after retry | ERR reply | Silent wrong number | Gave up |
| --- | --- | --- | --- | --- | --- |
| CRC and retry | 77 | 23 | 0 | 0 | 0 |
| CRC, no retry | 76 | 0 | 0 | 0 | 24 |
| No CRC, no retry | 76 | 0 | 18 | 5 | 1 |

Without the CRC, damaged expressions such as `-sqrt(2+4.05*8)` were answered with no warning. With the CRC and retries, all 100 runs ended correct. Without injected damage, 100 of 100 runs were correct. The same test in simavr gave identical numbers.

## PC tests

The evaluator and the frame checker are also built and tested on a PC, in `pc_tests/`:

```
cd pc_tests
g++ calc.cpp -o calc && ./calc        # 29 tests of the evaluator
python3 random_test.py                # 1,000 random expressions compared with Python
g++ frame.cpp -o frame && ./frame     # CRC-16 check value and frame checker tests
python3 checksum_compare.py           # how often sum, XOR, CRC-8 and CRC-16 miss damaged messages
```

## Design notes

- **A–B link at 2400 baud.** In Tinkercad, 9600 baud delivered nothing and 4800 baud garbled long messages; 2400 baud was correct every time.
- **PC link also at 2400 baud.** At 9600, characters typed while A was sending were lost, because SoftwareSerial pauses interrupts for about 4.2 ms per character. The loss happened before A adds the CRC, so it gave a wrong answer with no warning.
- **Text frames with CRC-16.** Frames stay readable in the serial monitor. In a comparison on 20,000 damaged messages per type of damage (`pc_tests/checksum_compare.py`), a sum or XOR check missed every swap of two characters; CRC-16 missed none.
- **Stop-and-wait.** One message at a time suits SoftwareSerial, which cannot send and receive at once. The 1 s timeout is about twice the worst-case round trip.

Full reasoning, the options considered and all test results are in the design document (TODO: add the PDF). Day-by-day notes are in [LOG.md](LOG.md).

## Limitations

- Tested in simulation only; real boards should allow a faster link.
- The CRC protects only the A–B link, not the path from the PC to A.
- SoftwareSerial is half-duplex, and the Uno's floating point gives about 7 significant digits.

## Repository layout

| Path | Contents |
| --- | --- |
| `board_a/board_a.ino` | Board A: input, framing, CRC, retries, test commands |
| `board_b/board_b.ino` | Board B: CRC check, evaluator, replies |
| `pc_tests/calc.cpp` | Evaluator with 29 tests, for the PC |
| `pc_tests/frame.cpp` | CRC-16 and frame checker with tests, for the PC |
| `pc_tests/random_test.py` | 1,000 random expressions compared with Python |
| `pc_tests/checksum_compare.py` | How often sum, XOR, CRC-8 and CRC-16 miss damaged messages |
| `images/circuit.png` | Wiring in Tinkercad |
| `LOG.md` | Daily progress log |

## Use of LLMs

Developed with help from Claude (Anthropic) for explanations, code outlines, test scripts and simavr experiments. The design document lists what was written with its help.
