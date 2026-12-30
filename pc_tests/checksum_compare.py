# How often does each check miss a damaged message?
import random

random.seed(1)


def sum8(data):
    return sum(data) % 256


def xor8(data):
    x = 0
    for b in data:
        x ^= b
    return x


def crc8(data):            # polynomial 0x07
    crc = 0
    for b in data:
        crc ^= b
        for _ in range(8):
            crc = ((crc << 1) ^ 0x07) & 0xFF if crc & 0x80 else (crc << 1) & 0xFF
    return crc


def crc16(data):           # CRC-16/CCITT, start 0xFFFF (used by CCSDS)
    crc = 0xFFFF
    for b in data:
        crc ^= b << 8
        for _ in range(8):
            crc = ((crc << 1) ^ 0x1021) & 0xFFFF if crc & 0x8000 else (crc << 1) & 0xFFFF
    return crc


def message():
    chars = "0123456789+-*/()."
    return "".join(random.choice(chars) for _ in range(random.randint(5, 30))).encode()


def flip_bits(m, k):
    m = bytearray(m)
    for i in random.sample(range(len(m) * 8), k):
        m[i // 8] ^= 1 << (i % 8)
    return bytes(m)


def swap_neighbours(m):
    m = bytearray(m)
    i = random.randrange(len(m) - 1)
    m[i], m[i + 1] = m[i + 1], m[i]
    return bytes(m)


def replace_chars(m, k):
    m = bytearray(m)
    for i in random.sample(range(len(m)), min(k, len(m))):
        m[i] = random.randrange(256)
    return bytes(m)


damage = {
    "1 bit flipped": lambda m: flip_bits(m, 1),
    "2 bits flipped": lambda m: flip_bits(m, 2),
    "3 bits flipped": lambda m: flip_bits(m, 3),
    "2 neighbours swapped": swap_neighbours,
    "3 characters replaced": lambda m: replace_chars(m, 3),
}
checks = {"sum": sum8, "XOR": xor8, "CRC-8": crc8, "CRC-16": crc16}
TRIALS = 20000

print(f"{'damage':24}" + "".join(f"{name:>10}" for name in checks))
for dname, damage_fn in damage.items():
    missed = {name: 0 for name in checks}
    changed = 0
    for _ in range(TRIALS):
        m = message()
        d = damage_fn(m)
        if d == m:
            continue
        changed += 1
        for name, fn in checks.items():
            if fn(d) == fn(m):
                missed[name] += 1
    print(f"{dname:24}" + "".join(f"{100 * missed[n] / changed:9.2f}%" for n in checks))
print("(percentage of damaged messages that the check did NOT notice)")
print("check value CRC-16 of '123456789':", hex(crc16(b"123456789")))
