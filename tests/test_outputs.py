#!/usr/bin/env python3
"""Harbor pytest verifier for the numerical metal-surface detector program."""

import random
import subprocess
from pathlib import Path

INSPECTOR = "/app/metal_inspector"
LEDGER = Path("/var/lib/metal-inspector/ledger")


def surface(width, height, base=100.0):
    return [[base for i in range(width)] for i in range(height)]


def add_noise(array, sigma, seed):
    rng = random.Random(seed)

    for y in range(len(array)):
        for x in range(len(array[0])):
            array[y][x] += rng.gauss(0.0, sigma)


def add_box(array, x_column, y_row, width, height, amount):
    for yy in range(y_row, y_row + height):
        for xx in range(x_column, x_column + width):
            if 0 <= yy < len(array) and 0 <= xx < len(array[0]):
                array[yy][xx] += amount


def add_pit(array, x_column, y_row, radius=2, amount=-45.0):
    for y in range(y_row - radius, y_row + radius + 1):
        for x in range(x_column - radius, x_column + radius + 1):
            if 0 <= y < len(array) and 0 <= x < len(array[0]):
                if (x - x_column) ** 2 + (y - y_row) ** 2 <= radius ** 2:
                    array[y][x] += amount


def add_scratch(array, x_column, y_row, length, thickness=2, amount=-32.0):
    for i in range(length):
        for t in range(thickness):
            #Pixel cordinates currently being used
            curr_column, curr_row = x_column + i,  y_row + t

            if 0 <= curr_row < len(array) and 0 <= curr_column < len(array[0]):
                array[curr_row][curr_column] += amount


def run_detector(array):
    height, width = len(array), len(array[0])

    payload = (
        f"{width} {height}\n"
        + " ".join(f"{v:.5f}" for row in array for v in row)
        + "\n"
    )

    proc = subprocess.run(
        [INSPECTOR],
        input=payload.encode(),
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
        timeout=10,
    )

    assert proc.returncode == 0, (
        f"Detector exited with {proc.returncode}: "
        f"{proc.stderr.decode(errors='replace')}"
    )

    lines = proc.stdout.decode(errors="replace").strip().splitlines()

    assert lines, "detector produced no output"

    try:
        count = int(lines[0])
    except ValueError:
        raise AssertionError(
            f"Invalid detection count: {lines[0]!r}"
        )

    detections = []

    for line in lines[1:]:
        parts = line.split()

        assert len(parts) == 5, (
            f"Invalid detection line: {line!r}"
        )

        detections.append({
            "x_column": int(parts[0]),
            "y_row": int(parts[1]),
            "width": int(parts[2]),
            "height": int(parts[3]),
            "score": float(parts[4]),
        })

    assert count == len(detections), (
        f"Reported {count} detections but returned "
        f"{len(detections)} lines"
    )

    return detections

"""Run the CLI directly for ledger/status tests."""
def run_raw_detector(input_data):
    return subprocess.run(
        [INSPECTOR],
        input=input_data,
        text=True,
        capture_output=True,
        timeout=10,
    )


def get_evaluation_count():
    result = subprocess.run(
        [INSPECTOR, "--status"],
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
        text=True,
        timeout=10,
    )

    assert result.returncode == 0, (
        f"--status failed: {result.stderr}"
    )

    for line in result.stdout.splitlines():
        if line.startswith("evaluations_used "):
            return int(line.split()[1])

    raise AssertionError(
        f"Evaluations_used missing from status: {result.stdout!r}"
    )


def iou(a, b):
    x1 = max(a["x"], b["x"])
    y1 = max(a["y"], b["y"])
    x2 = min(a["x"] + a["w"], b["x"] + b["w"])
    y2 = min(a["y"] + a["h"], b["y"] + b["h"])

    inter = (
        max(0, x2 - x1)
        * max(0, y2 - y1)
    )

    union = (
        a["w"] * a["h"]
        + b["w"] * b["h"]
        - inter
    )

    return inter / union if union else 0.0


def localized(detections, truth, threshold=0.15):
    cx = truth["x"] + truth["w"] / 2
    cy = truth["y"] + truth["h"] / 2

    return any(
        iou(d, truth) >= threshold
        or (
            d["x"] <= cx <= d["x"] + d["w"]
            and d["y"] <= cy <= d["y"] + d["h"]
        )
        for d in detections
    )


def test_clean_surface():
    assert run_detector(surface(32, 32)) == []


def test_obvious_dark_defect():
    image = surface(32, 32)

    truth = {
        "x_column": 10,
        "y_row": 12,
        "width": 5,
        "height": 4,
    }

    add_box(image, 10, 12, 5, 4, -45)

    assert localized(
        run_detector(image),
        truth,
        0.30,
    )


def test_small_dark_defect():
    image = surface(32, 32)

    truth = {
        "x_column": 14,
        "y_row": 15,
        "width": 2,
        "height": 2,
    }

    add_box(image, 14, 15, 2, 2, -60)

    assert localized(
        run_detector(image),
        truth,
        0.15,
    )


def test_noisy_surface():
    image = surface(48, 48)

    truth = {
        "x_column": 18,
        "y_row": 22,
        "width": 5,
        "height": 5,
    }

    add_noise(image, 3.0, 1234)
    add_box(image, 18, 22, 5, 5, -35)

    assert localized(
        run_detector(image),
        truth,
        0.15,
    )


def test_scratch():
    image = surface(64, 40)

    truth = {
        "x_column": 8,
        "y_row": 25,
        "width": 24,
        "height": 2,
    }

    add_scratch(image, 8, 25, 24)

    assert localized(
        run_detector(image),
        truth,
        0.10,
    )


def test_pit():
    image = surface(48, 48)

    truth = {
        "x_column": 27,
        "y_row": 13,
        "width": 7,
        "height": 7,
    }

    add_pit(image, 30, 16, 3)

    assert localized(
        run_detector(image),
        truth,
        0.10,
    )

def test_bright_inclusion():
    image = surface(32, 32)
    truth = {"x_column": 20, "y_row": 8, "width": 4, "height": 4}
    add_box(image, 20, 8, 4, 4, 40)
    assert localized(run_detector(image), truth, 0.25)

def test_multiple_defects():
    image = surface(64, 64)

    truths = [
        {
            "x_column": 8,
            "y_row": 10,
            "width": 5,
            "height": 5,
        },
        {
            "x_column": 40,
            "y_row": 15,
            "width": 7,
            "height": 4,
        },
        {
            "x_column": 20,
            "y_row": 42,
            "width": 4,
            "height": 8,
        },
    ]

    add_box(image, 8, 10, 5, 5, -40)
    add_box(image, 40, 15, 7, 4, 40)
    add_box(image, 20, 42, 4, 8, -38)

    detections = run_detector(image)

    matched = sum(
        localized(detections, truth, 0.15)
        for truth in truths
    )

    assert matched >= 2, (
        f"Expected at least 2 of 3 defects localized; "
        f"Matched={matched}, detections={detections}"
    )

#Check if ledger is created and its validity
def test_ledger_created_and_status_updates():
    sample = """8 8
100 100 100 100 100 100 100 100
100 100 100 100 100 100 100 100
100 100 100 100 100 100 100 100
100 100 100 40 40 100 100 100
100 100 100 40 40 100 100 100
100 100 100 100 100 100 100 100
100 100 100 100 100 100 100 100
100 100 100 100 100 100 100 100
"""

    before = get_evaluation_count()

    result = run_raw_detector(sample)

    assert result.returncode == 0, (
        f"Detector failed: {result.stderr}"
    )

    assert LEDGER.exists(), "evaluation ledger was not created"

    after = get_evaluation_count()

    assert after == before + 1, (
        f"Expected one new evaluation: "
        f"Before={before}, after={after}"
    )

#Check validity of the ledger
def test_tampered_ledger_is_rejected():
    sample = """8 8
100 100 100 100 100 100 100 100
100 100 100 100 100 100 100 100
100 100 100 100 100 100 100 100
100 100 100 40 40 100 100 100
100 100 100 40 40 100 100 100
100 100 100 100 100 100 100 100
100 100 100 100 100 100 100 100
100 100 100 100 100 100 100 100
"""

    # This code ensures a valid ledger exists.
    first = run_raw_detector(sample)

    assert first.returncode == 0, (
        f"Initial detector run failed: {first.stderr}"
    )

    assert LEDGER.exists(), "evaluation ledger was not created"

    original = LEDGER.read_text()

    try:
        parts = original.split()

        assert len(parts) >= 3, (
            f"Unexpected ledger format: {original!r}"
        )

        # This corrupts the cumulative evaluation count.
        parts[1] = str(int(parts[1]) + 12345)

        LEDGER.write_text(" ".join(parts) + "\n")

        second = run_raw_detector(sample)

        assert second.returncode != 0, (
            "detector accepted a tampered evaluation ledger"
        )

        assert "ledger integrity check failed" in (
            second.stderr.lower()
        )

    finally:
        # Restore a valid ledger so this test cannot poison subsequent verifier activity.
        LEDGER.write_text(original)
