"""Print matched desk keys or an XIV_INPUT_SCRIPT. Does not launch either client."""
import argparse

def sequence():
    # Desk movement keys advance six 60 Hz steps. A picture also advances the UI by 1 ms.
    yield 's', 5, 'still'
    yield 'w', 10, 'walk'
    yield 'r', 2, 'accelerate'
    yield 'r', 8, 'run'
    yield 's', 2, 'brake'
    yield 's', 8, 'rest'

def timeline():
    time = 0
    previous = None
    for key, ticks, name in sequence():
        if key != previous:
            yield f"{time} stick l 0 {dict(s=0, w=0.5, r=1)[key]}"
        time += ticks * 100
        yield f"{time} shot {name}"
        previous = key

if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('format', choices=['desk', 'xiv'])
    if parser.parse_args().format == 'desk':
        print(''.join(key * ticks + 'p' for key, ticks, _ in sequence()))
    else:
        print(*timeline(), sep='\n')
