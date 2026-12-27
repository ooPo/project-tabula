#!/usr/bin/env python3
"""Makes memory card images to watch Sony's card modules with, for scripts/card-test: a card
formatted in Project Emotion's emulator, which holds nothing but its format, with chosen
entries of its table of clusters marked as taken, and each changed page's error-correcting
bytes worked out again.

The error-correcting bytes are three for each 128 of a page's 512: a parity over each of
the byte's bit columns, and two over which bytes have odd parity. That rule is from public
documentation of the card's file system; `check` holds it to every page of the formatted
card before anything is made.

`Card` reads an image by the layout docs/iop/card.md has, for the checks that look at what a
run left on a card: the folders and files, their clusters and their bytes.
"""
import struct

PAGE, SPARE = 512, 16
WHOLE = PAGE + SPARE  # A page as an image holds it
FOLDER, IN_USE, LAST = 0x20, 0x8000, 0xFFFFFFFF


class Card:
    """An image's folders and files. A cluster is two pages; an entry of a folder is a page,
    and says a name, a mode, a length (a folder's is its count of entries) and a first
    cluster, which the table of clusters chains on from."""

    def __init__(self, image):
        self.image = image
        self.formatted = self.page(0)[:28] == b"Sony PS2 Memory Card Format "
        self.first, self.root, lists = (struct.unpack_from("<I", self.page(0), at)[0] for at in (0x34, 0x3C, 0x50))
        self.listed = struct.unpack("<256I", self.cluster(lists)) if self.formatted else ()

    def page(self, number):
        return self.image[number * WHOLE:number * WHOLE + PAGE]

    def cluster(self, number):
        return self.page(number * 2) + self.page(number * 2 + 1)

    def chain(self, number):
        """A file's or folder's clusters from its first, as its entry numbers them."""
        found = []
        while number != LAST:
            found.append(number)
            entry = struct.unpack_from("<I", self.cluster(self.listed[number // 256]), number % 256 * 4)[0]
            if entry == LAST or not entry & 0x80000000:
                break
            number = entry & 0x7FFFFFFF
        return found

    def entries(self, number=None, count=None):
        """A folder's entries that are in use, the first folder's with nothing given: each
        one's name, mode, length and first cluster."""
        if number is None:
            number = self.root
            count = struct.unpack_from("<I", self.page((self.first + number) * 2), 4)[0]
        chained = self.chain(number)
        for i in range(count):
            entry = self.page((self.first + chained[i // 2]) * 2 + i % 2)
            mode, length, at = struct.unpack_from("<H2xI8xI", entry, 0)
            if mode & IN_USE:
                yield entry[0x40:0x60].split(b"\0")[0].decode("latin1"), mode, length, at

    def clusters(self, at):
        """A file's clusters as the card numbers all of its clusters."""
        return [self.first + number for number in self.chain(at)]

    def data(self, at, size):
        return b"".join(self.cluster(number) for number in self.clusters(at))[:size]
MASKS = [0x55, 0x33, 0x0F, 0x00, 0xAA, 0xCC, 0xF0]


def odd(value):
    return bin(value).count("1") & 1


def ecc(piece):
    columns, lines0, lines1 = 0x77, 0x7F, 0x7F
    for i, byte in enumerate(piece):
        columns ^= sum(odd(byte & mask) << bit for bit, mask in enumerate(MASKS))
        if odd(byte):
            lines0 ^= ~i & 0x7F
            lines1 ^= i & 0x7F
    return bytes([columns, lines0 & 0x7F, lines1])


def page_ecc(page):
    return b"".join(ecc(page[i:i + 128]) for i in range(0, PAGE, 128))


def check(card):
    wrong = 0
    for n in range(len(card) // (PAGE + SPARE)):
        at = n * (PAGE + SPARE)
        page, spare = card[at:at + PAGE], card[at + PAGE:at + PAGE + 12]
        if spare != b"\xff" * 12 and spare != b"\x00" * 12 and spare != page_ecc(page):
            wrong += 1
    return wrong


def taken(card, entries):
    """The card with those entries of the table marked as taken. The table's clusters start
    at cluster 9 on a card formatted so, two pages each, 256 entries each."""
    card = bytearray(card)
    pages = set()
    for entry in entries:
        page = (9 + entry // 256) * 2 + (entry % 256) * 4 // PAGE
        at = page * (PAGE + SPARE) + (entry % 256) * 4 % PAGE
        card[at:at + 4] = struct.pack("<I", 0xFFFFFFFF)
        pages.add(page)
    for page in pages:
        at = page * (PAGE + SPARE)
        card[at + PAGE:at + PAGE + 12] = page_ecc(card[at:at + PAGE])
    return bytes(card)


CARDS = {"formatted": [], "used1": [1], "used100": range(1, 101), "used5000": range(1, 5001),
         "top132": range(8003, 8135), "e8001": [8001], "e7990": [7990]}


def make(formatted, folder):
    """Every card the test asks about, in `folder`; returns their names. `blank` is a card
    that was never formatted, and `none` is no card at all."""
    if check(formatted):
        raise SystemExit("the formatted card's error-correcting bytes aren't as the rule gives")
    for name, entries in CARDS.items():
        (folder / f"{name}.ps2").write_bytes(taken(formatted, entries))
    (folder / "blank.ps2").write_bytes(b"\xff" * len(formatted))
    return ["none", *CARDS, "blank"]
