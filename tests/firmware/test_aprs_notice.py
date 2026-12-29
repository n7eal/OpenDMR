"""APRS "Send beacon now" (src/services/aprs.c): sent with a GPS fix, else the notice names what is missing"""
from testlib.cc import CProgram

NOTICE = CProgram('aprs_notice',
                  sources=('aprs/c/notice_test.c', 'src/services/aprs.c', 'src/services/crc.c',
                           'src/ui/text/text_en.c'),
                  includes=('src/config', 'src/hal', 'src/drivers', 'src/dmr', 'src/graphics', 'src/services',
                            'src/ui', 'src/ui/text', 'src/freertos/include', 'src/freertos/portable/CK803'),
                  # clang on arm64: the CPU's register asm in src/hal/hal.h and portmacro.h, never called on the PC
                  flags=('-Wno-asm-operand-widths',))


def test_aprs_notice(check_c):
    check_c(NOTICE)
