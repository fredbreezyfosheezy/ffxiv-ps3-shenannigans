"""Describe one prepared equipment set in a new copy of a viewer fight pack."""
import argparse
import json
from pathlib import Path
import shutil
import struct

MOUNTS = ("left", "back", "right", "hidden", "hip")


def descriptor(spec, models):
    label = spec["name"].encode("ascii")
    if not (1 <= len(label) <= 24 and all(32 <= c <= 126 for c in label)):
        raise ValueError("name must be 1 to 24 printable ASCII characters")
    items = spec["items"]
    if len(items) not in (1, 2):
        raise ValueError("expected one or two items")
    if len(spec["attacks"]) != 3:
        raise ValueError("expected three plain attacks")
    data = bytearray(100)
    data[:7] = b"EQP1" + bytes((len(items), spec["draw"], spec["sheathe"]))
    for i, item in enumerate(items):
        model = item["model"]
        if not (model < models and (model == 3 or model >= 7)):
            raise ValueError("missing model or reserved beast entry")
        drawn, stowed = item["drawn"], item["stowed"]
        if drawn not in ("left", "right") or stowed not in MOUNTS:
            raise ValueError("invalid mount")
        if i and (drawn == items[0]["drawn"] or stowed != "hidden" and stowed == items[0]["stowed"]):
            raise ValueError("two items cannot share a visible mount")
        scale = item.get("percent", 100)
        if not 1 <= scale <= 255:
            raise ValueError("percent must be 1 to 255")
        data[8+4*i:12+4*i] = bytes((model, MOUNTS.index(drawn), MOUNTS.index(stowed), scale))
    for i, attack in enumerate(spec["attacks"]):
        voice, swing, hit = attack
        if hit < 1 or max(voice, swing) > hit:
            raise ValueError("attack cues must come by contact")
        data[16+3*i:19+3*i] = bytes(attack)
    data[25:25+len(label)] = label
    return data


def write(source, spec, output):
    with source.open("rb") as f:
        header = f.read(128)
        if len(header) != 128 or header[:4] != b"XCHP":
            raise ValueError("expected a prepared XCHP pack")
        count, pixels, size, people, cast, actors = struct.unpack_from(">6I", header, 4)
        total = source.stat().st_size
        if not (4 <= count <= 64 and 128 + 16*count <= pixels and
                pixels + size <= people < cast and actors and cast + actors <= total):
            raise ValueError("incomplete fight pack")
        if header[28:32] == b"EQP2":
            raise ValueError("this pack has classes: put the weapon into SETS in tools/fight.py instead")
        if any(item["stowed"] == "hip" for item in spec["items"]):
            raise ValueError("only tools/fight.py can say how something hangs at the hip")
        if header[28:32] not in (bytes(4), b"EQP1"):
            raise ValueError("unknown equipment format")
        data = descriptor(spec, count)
        with output.open("xb") as out:
            out.write(header[:28] + data)
            shutil.copyfileobj(f, out)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("source", "spec", "output"):
        parser.add_argument(name, type=Path)
    args = parser.parse_args()
    try:
        write(args.source, json.loads(args.spec.read_text()), args.output)
    except (OSError, ValueError, KeyError, TypeError) as error:
        parser.error(str(error))
