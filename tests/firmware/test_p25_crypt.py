"""P25's AES-256: src/services/p25_crypt.c against published vectors and openssl's (p25_soft/c/p25_crypt_test.c), and a
transmission of src/services/p25_radio.c heard by itself, with p25_keys.c (p25_soft/c/p25_radio_crypt_test.c)"""
from testlib.cc import CProgram

SRC = ('config', 'hal', 'drivers', 'dmr', 'ui', 'ui/text', 'services', 'app', 'freertos/include',
       'freertos/portable/CK803')
P25_CRYPT = CProgram('p25_crypt', sources=('p25_soft/c/p25_crypt_test.c', 'src/services/p25_crypt.c'),
                     includes=('src/services',))
P25_RADIO_CRYPT = CProgram(
    'p25_radio_crypt',
    sources=('p25_soft/c/p25_radio_crypt_test.c', 'src/services/p25_crypt.c', 'src/services/p25_keys.c',
             'src/services/voice_tone.c', 'p25/c/p25/p25_frame.c', 'p25/c/p25/p25_fec.c', 'p25/c/p25/p25_tsbk.c', 'p25/c/p25/p25_trunking.c',
             'p25/c/imbe/imbe_frame.c', 'p25/c/imbe/imbe_tables.c'),
    includes=('p25/c/p25', 'p25/c/imbe', 'vocoder/c/ambe', *('src/' + d for d in SRC)),
    flags=('-Wno-sign-compare',         # headers of the firmware
           '-Wno-unused-parameter',
           '-Wno-asm-operand-widths'))  # clang on arm64: the CPU's register asm, never called on the PC


def test_p25_crypt(check_c):
    check_c(P25_CRYPT)


def test_p25_radio_crypt(check_c):
    check_c(P25_RADIO_CRYPT)
