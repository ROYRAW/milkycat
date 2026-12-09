"""Smoke-test the installed Windows tracker and CLI using an original test module."""

import ctypes
from ctypes import wintypes
import math
import os
from pathlib import Path
import struct
import subprocess
import sys
import tempfile
import time
import wave
import zipfile


def write_module(path):
    sample = bytes(round(100 * math.sin(index * math.tau / 64)) % 256 for index in range(64))
    instrument = struct.pack(">22sHBBHH", b"Sine", len(sample) // 2, 0, 64, 0, len(sample) // 2)
    header = b"MilkyCat smoke test".ljust(20, b"\0") + instrument + bytes(30 * 30)
    song = bytes([1, 0]) + bytes(128) + b"M.K."
    first_note = bytes([0x01, 0xAC, 0x10, 0])
    path.write_bytes(header + song + first_note + bytes(1024 - len(first_note)) + sample)


def check_render(cli, module, env):
    output = module.with_suffix(".wav")
    subprocess.run([cli, "--version"], check=True, timeout=15, env=env)
    subprocess.run([cli, module, "-output", output], check=True, timeout=30, env=env)
    with wave.open(str(output), "rb") as wav:
        if (wav.getnchannels(), wav.getsampwidth(), wav.getframerate()) != (2, 2, 44100):
            raise RuntimeError("Unexpected WAV format")
        if not any(wav.readframes(wav.getnframes())):
            raise RuntimeError("The WAV contains no nonzero PCM samples")
    print("Audio rendering produced non-silent stereo PCM")


def check_gui(tracker, module, env):
    user32 = ctypes.WinDLL("user32", use_last_error=True)
    windows_callback = ctypes.WINFUNCTYPE(wintypes.BOOL, wintypes.HWND, wintypes.LPARAM)
    user32.EnumWindows.argtypes = [windows_callback, wintypes.LPARAM]
    user32.EnumChildWindows.argtypes = [wintypes.HWND, windows_callback, wintypes.LPARAM]
    user32.GetWindowThreadProcessId.argtypes = [wintypes.HWND, ctypes.POINTER(wintypes.DWORD)]
    user32.GetWindowTextW.argtypes = [wintypes.HWND, wintypes.LPWSTR, ctypes.c_int]
    user32.IsWindowVisible.argtypes = [wintypes.HWND]
    user32.PostMessageW.argtypes = [wintypes.HWND, wintypes.UINT, wintypes.WPARAM, wintypes.LPARAM]
    user32.SendMessageTimeoutW.argtypes = [
        wintypes.HWND, wintypes.UINT, wintypes.WPARAM, wintypes.LPARAM,
        wintypes.UINT, wintypes.UINT, ctypes.POINTER(ctypes.c_size_t),
    ]

    def window_text(window):
        buffer = ctypes.create_unicode_buffer(256)
        user32.GetWindowTextW(window, buffer, len(buffer))
        return buffer.value

    def dismiss_audio_error(window):
        @windows_callback
        def find_message(child, _):
            message = ctypes.create_unicode_buffer(256)
            # WM_GETTEXT retrieves the child control text across processes.
            user32.SendMessageTimeoutW(child, 0x000D, len(message), ctypes.addressof(message), 2, 500, None)
            if message.value == "Sound driver initialization failed. Try different settings or driver.":
                audio_dialogs.add(window)
                return False
            return True

        user32.EnumChildWindows(window, find_message, 0)

    process = subprocess.Popen([tracker, module], cwd=module.parent, env=env)
    observed_titles = set()
    audio_dialogs = set()
    try:
        deadline = time.monotonic() + 30
        while process.poll() is None and time.monotonic() < deadline:
            ready = []

            @windows_callback
            def find_tracker(window, _):
                pid = wintypes.DWORD()
                user32.GetWindowThreadProcessId(window, ctypes.byref(pid))
                if pid.value != process.pid or not user32.IsWindowVisible(window):
                    return True

                title = window_text(window)
                observed_titles.add(title)
                if title == f"MilkyCat - {module.name}":
                    ready.append(window)
                elif title == "Error":
                    dismiss_audio_error(window)
                return True

            user32.EnumWindows(find_tracker, 0)
            for dialog in audio_dialogs:
                # Close the identified, OK-only native dialog like a user clicking its X.
                if user32.IsWindowVisible(dialog):
                    if not user32.PostMessageW(dialog, 0x0010, 0, 0):  # WM_CLOSE
                        raise ctypes.WinError(ctypes.get_last_error())
            if audio_dialogs:
                print("The runner could not initialize audio output. Continuing with the GUI check.", flush=True)
                audio_dialogs.clear()
            if ready:
                if not user32.PostMessageW(ready[0], 0x0010, 0, 0):  # WM_CLOSE
                    raise ctypes.WinError(ctypes.get_last_error())
                if process.wait(timeout=10) != 0:
                    raise RuntimeError(f"MilkyCat exited with code {process.returncode}")
                print(f"Tracker opened {module.name} and shut down cleanly")
                return
            time.sleep(0.25)

        raise RuntimeError(f"Tracker did not open the module. Exit code {process.poll()}, windows {observed_titles}")
    finally:
        if process.poll() is None:
            process.kill()
            process.wait()


def main():
    archive = Path(sys.argv[1])
    with tempfile.TemporaryDirectory() as directory:
        root = Path(directory)
        # A Unicode directory and a different working directory exercise portable font lookup.
        package = root / "MilkyCat 测试"
        with zipfile.ZipFile(archive) as zip_file:
            zip_file.extractall(package)
        installed = package / archive.stem

        expected_fonts = {"Geist-Regular.ttf", "Geist-Medium.ttf", "Geist-SemiBold.ttf", "JetBrainsMono-Regular.ttf"}
        actual_fonts = {font.name for font in (installed / "resources" / "fonts").glob("*.ttf") if font.stat().st_size}
        if expected_fonts != actual_fonts:
            raise RuntimeError(f"Unexpected set of packaged fonts: {actual_fonts}")

        module = root / "smoke-test.mod"
        write_module(module)
        env = dict(os.environ, APPDATA=directory)
        check_render(installed / "bin" / "milkycli.exe", module, env)
        check_gui(installed / "MilkyCat.exe", module, env)


if __name__ == "__main__":
    main()
