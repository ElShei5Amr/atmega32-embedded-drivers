"""Python ctypes verification harness compiling and exercising ATmega32 C HAL drivers."""

import ctypes
import os
import subprocess
import tempfile
import unittest

ROOT_DIR = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
SRC_FILES = [
    os.path.join(ROOT_DIR, "src", "avr_host_regs.c"),
    os.path.join(ROOT_DIR, "src", "pwm.c"),
    os.path.join(ROOT_DIR, "src", "adc.c"),
    os.path.join(ROOT_DIR, "src", "uart.c"),
    os.path.join(ROOT_DIR, "src", "encoder.c"),
]
INC_DIR = os.path.join(ROOT_DIR, "include")


def _compile_shared_lib() -> str:
    so_path = os.path.join(tempfile.gettempdir(), "libatmega32_hal_test.so")
    cmd = [
        "gcc", "-shared", "-fPIC", "-Wall", "-Wextra", "-Werror", "-std=c99",
        f"-I{INC_DIR}", *SRC_FILES, "-o", so_path,
    ]
    res = subprocess.run(cmd, capture_output=True, text=True)
    if res.returncode != 0:
        raise RuntimeError(f"C HAL compile failed:\n{res.stderr}")
    return so_path


class TestAtmega32DriversCtypes(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.lib_path = _compile_shared_lib()
        cls.lib = ctypes.CDLL(cls.lib_path)

        cls.lib.avr_regs_reset.argtypes = []
        cls.lib.avr_regs_reset.restype = None

        cls.lib.pwm1_init.argtypes = [ctypes.c_int, ctypes.c_uint32]
        cls.lib.pwm1_init.restype = ctypes.c_int
        cls.lib.pwm1_set_duty_permille.argtypes = [ctypes.c_int, ctypes.c_uint16]
        cls.lib.pwm1_set_duty_permille.restype = ctypes.c_int
        cls.lib.pwm1_get_frequency_hz.argtypes = []
        cls.lib.pwm1_get_frequency_hz.restype = ctypes.c_uint32

        cls.lib.adc_init.argtypes = [ctypes.c_int, ctypes.c_int]
        cls.lib.adc_init.restype = ctypes.c_int
        cls.lib.avr_host_set_adc_channel_value.argtypes = [ctypes.c_uint8, ctypes.c_uint16]
        cls.lib.avr_host_set_adc_channel_value.restype = None
        cls.lib.adc_read_millivolts.argtypes = [ctypes.c_uint8, ctypes.c_uint32]
        cls.lib.adc_read_millivolts.restype = ctypes.c_int32

        cls.lib.uart_init.argtypes = [ctypes.c_uint32, ctypes.c_int]
        cls.lib.uart_init.restype = ctypes.c_int
        cls.lib.avr_host_uart_reset.argtypes = []
        cls.lib.avr_host_uart_reset.restype = None
        cls.lib.uart_write_str.argtypes = [ctypes.c_char_p]
        cls.lib.uart_write_str.restype = ctypes.c_size_t
        cls.lib.avr_host_uart_tx_pop_all.argtypes = [ctypes.c_char_p, ctypes.c_size_t]
        cls.lib.avr_host_uart_tx_pop_all.restype = ctypes.c_size_t

        cls.lib.encoder_init.argtypes = [ctypes.c_uint8]
        cls.lib.encoder_init.restype = None
        cls.lib.encoder_step_ab.argtypes = [ctypes.c_uint8, ctypes.c_uint8]
        cls.lib.encoder_step_ab.restype = None
        cls.lib.encoder_get_count.argtypes = []
        cls.lib.encoder_get_count.restype = ctypes.c_int32
        cls.lib.encoder_get_error_count.argtypes = []
        cls.lib.encoder_get_error_count.restype = ctypes.c_uint32
        cls.lib.encoder_compute_rpm.argtypes = [ctypes.c_int32, ctypes.c_uint32, ctypes.c_uint16]
        cls.lib.encoder_compute_rpm.restype = ctypes.c_int32

    def setUp(self) -> None:
        self.lib.avr_regs_reset()
        self.lib.avr_host_uart_reset()

    def test_pwm1_servo_and_motor_frequencies(self) -> None:
        self.assertEqual(self.lib.pwm1_init(0, 50), 0)
        self.assertEqual(self.lib.pwm1_get_frequency_hz(), 50)
        self.assertEqual(self.lib.pwm1_init(1, 20000), 0)
        self.assertEqual(self.lib.pwm1_get_frequency_hz(), 20000)

    def test_adc_throttle_to_pwm_and_uart_telemetry_pipeline(self) -> None:
        self.assertEqual(self.lib.adc_init(1, 7), 0)
        self.assertEqual(self.lib.pwm1_init(0, 20000), 0)
        self.assertEqual(self.lib.uart_init(115200, 0), 0)

        # Simulate 50% throttle pedal on ADC0 (512 / 1024 -> 2500 mV at 5.0V AVCC)
        self.lib.avr_host_set_adc_channel_value(0, 512)
        mv = self.lib.adc_read_millivolts(0, 5000)
        self.assertEqual(mv, 2500)

        duty_permille = int(round((mv / 5000.0) * 1000.0))
        self.assertEqual(self.lib.pwm1_set_duty_permille(0, duty_permille), 0)

        # Drive 250 full quadrature cycles (1000 ticks) over 250 ms on 400 CPR encoder
        self.lib.encoder_init(1)
        for _ in range(250):
            for a, b in ((1, 0), (1, 1), (0, 1), (0, 0)):
                self.lib.encoder_step_ab(a, b)
        ticks = self.lib.encoder_get_count()
        self.assertEqual(ticks, 1000)
        self.assertEqual(self.lib.encoder_get_error_count(), 0)
        rpm = self.lib.encoder_compute_rpm(ticks, 250, 400)
        self.assertEqual(rpm, 600)

        msg = f"MV={mv},DUTY={duty_permille},RPM={rpm}\n".encode("ascii")
        self.lib.uart_write_str(msg)
        rx_buf = ctypes.create_string_buffer(64)
        n = self.lib.avr_host_uart_tx_pop_all(rx_buf, 64)
        self.assertEqual(rx_buf.raw[:n], msg)


if __name__ == "__main__":
    unittest.main()
