# Compares ./calc with Python on random expressions.
import math
import random
import subprocess

random.seed(1)


def number():
    if random.random() < 0.5:
        return str(random.randint(0, 99))
    return str(random.randint(0, 99)) + "." + str(random.randint(0, 99))


def expression(depth):
    if depth == 0 or random.random() < 0.3:
        return number()
    kind = random.choice(["op", "op", "op", "paren", "sqrt", "minus"])
    if kind == "op":
        return expression(depth - 1) + random.choice("+-*/") + expression(depth - 1)
    if kind == "paren":
        return "(" + expression(depth - 1) + ")"
    if kind == "sqrt":
        return "sqrt(" + expression(depth - 1) + ")"
    return "-" + expression(depth - 1)


passed = failed = 0
errors = {"ERR DIV0": 0, "ERR SQRT": 0}
for _ in range(1000):
    text = expression(4)
    expected = None
    expected_error = None
    try:
        expected = eval(text, {"sqrt": math.sqrt})
    except ZeroDivisionError:
        expected_error = "ERR DIV0"
    except ValueError:
        expected_error = "ERR SQRT"
    out = subprocess.run(["./calc", text], capture_output=True, text=True).stdout.strip()
    if expected_error is not None:
        ok = out == expected_error
        errors[expected_error] += 1
    else:
        ok = not out.startswith("ERR") and math.isclose(float(out), expected, rel_tol=1e-9, abs_tol=1e-12)
    if ok:
        passed += 1
    else:
        failed += 1
        if failed <= 10:
            print(f"FAIL {text}: got {out}, expected {expected_error or expected}")

print(f"passed {passed}, failed {failed}  (error cases: {errors})")