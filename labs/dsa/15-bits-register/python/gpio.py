"""Lab 8.1 (given): BCM2711 (Raspberry Pi 4) GPIO function select values.

GPFSEL0..5: ten pins per register, three bits per pin. Pin p lives in gpfsel[p // 10],
bits 3*(p%10)+2 .. 3*(p%10).
"""
from enum import IntEnum

U32 = 0xFFFF_FFFF


class GpioFunc(IntEnum):
    IN = 0
    OUT = 1
    ALT0 = 4
    ALT1 = 5
    ALT2 = 6
    ALT3 = 7
    ALT4 = 3
    ALT5 = 2
