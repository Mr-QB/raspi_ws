import ctypes
from ctypes import wintypes
import struct
import sys
import time
import hashlib
import os

# --- WinUSB / SetupAPI Windows API 64-bit ctypes definitions ---

setupapi = ctypes.windll.setupapi
winusb = ctypes.windll.winusb
kernel32 = ctypes.windll.kernel32

DIGCF_PRESENT = 0x00000002
DIGCF_DEVICEINTERFACE = 0x00000010

GENERIC_READ = 0x80000000
GENERIC_WRITE = 0x40000000
FILE_SHARE_READ = 0x00000001
FILE_SHARE_WRITE = 0x00000002
OPEN_EXISTING = 3
FILE_ATTRIBUTE_NORMAL = 0x00000080
FILE_FLAG_OVERLAPPED = 0x40000000
INVALID_HANDLE_VALUE = wintypes.HANDLE(-1).value

PIPE_TRANSFER_TIMEOUT = 0x03
UBST_MAGIC = 0x55425354

# GUID_DEVINTERFACE_USB_BULK_GADGET {1350A41D-E593-41A4-9B16-F3316715F5C0}
GUID_BULK_BYTES = bytes([0x1d, 0xa4, 0x50, 0x13, 0x93, 0xe5, 0xa4, 0x41, 0x9b, 0x16, 0xf3, 0x31, 0x67, 0x15, 0xf5, 0xc0])
# GUID_DEVINTERFACE_USB_DEVICE {A5DCBF10-6530-11D2-901F-00C04FB951ED}
GUID_USB_DEV_BYTES = bytes([0x10, 0xbf, 0xdc, 0xa5, 0x30, 0x65, 0xd2, 0x11, 0x90, 0x1f, 0x00, 0xc0, 0x4f, 0xb9, 0x51, 0xed])
# WinUSB Class GUID {88BAE032-5A81-49F0-BC3D-A4FF138216D6}
GUID_WINUSB_BYTES = bytes([0x32, 0xe0, 0xba, 0x88, 0x81, 0x5a, 0xf0, 0x49, 0xbc, 0x3d, 0xa4, 0xff, 0x13, 0x82, 0x16, 0xd6])

class GUID_STRUCT(ctypes.Structure):
    _fields_ = [("data", ctypes.c_byte * 16)]

class SP_DEVICE_INTERFACE_DATA(ctypes.Structure):
    _fields_ = [
        ("cbSize", wintypes.DWORD),
        ("InterfaceClassGuid", ctypes.c_byte * 16),
        ("Flags", wintypes.DWORD),
        ("Reserved", ctypes.POINTER(wintypes.ULONG))
    ]

class WINUSB_PIPE_INFORMATION(ctypes.Structure):
    _fields_ = [
        ("PipeType", wintypes.ULONG),
        ("PipeId", ctypes.c_ubyte),
        ("MaximumPacketSize", wintypes.USHORT),
        ("Interval", ctypes.c_ubyte)
    ]

class USB_INTERFACE_DESCRIPTOR(ctypes.Structure):
    _fields_ = [
        ("bLength", ctypes.c_ubyte),
        ("bDescriptorType", ctypes.c_ubyte),
        ("bInterfaceNumber", ctypes.c_ubyte),
        ("bAlternateSetting", ctypes.c_ubyte),
        ("bNumEndpoints", ctypes.c_ubyte),
        ("bInterfaceClass", ctypes.c_ubyte),
        ("bInterfaceSubClass", ctypes.c_ubyte),
        ("bInterfaceProtocol", ctypes.c_ubyte),
        ("iInterface", ctypes.c_ubyte)
    ]

class OVERLAPPED(ctypes.Structure):
    _fields_ = [
        ("Internal", ctypes.POINTER(wintypes.ULONG)),
        ("InternalHigh", ctypes.POINTER(wintypes.ULONG)),
        ("Offset", wintypes.DWORD),
        ("OffsetHigh", wintypes.DWORD),
        ("hEvent", wintypes.HANDLE)
    ]

# Setup explicit C types
setupapi.SetupDiGetClassDevsW.argtypes = [ctypes.c_void_p, ctypes.c_wchar_p, ctypes.c_void_p, wintypes.DWORD]
setupapi.SetupDiGetClassDevsW.restype = ctypes.c_void_p

setupapi.SetupDiEnumDeviceInterfaces.argtypes = [ctypes.c_void_p, ctypes.c_void_p, ctypes.c_void_p, wintypes.DWORD, ctypes.c_void_p]
setupapi.SetupDiEnumDeviceInterfaces.restype = wintypes.BOOL

setupapi.SetupDiGetDeviceInterfaceDetailW.argtypes = [ctypes.c_void_p, ctypes.c_void_p, ctypes.c_void_p, wintypes.DWORD, ctypes.c_void_p, ctypes.c_void_p]
setupapi.SetupDiGetDeviceInterfaceDetailW.restype = wintypes.BOOL

setupapi.SetupDiDestroyDeviceInfoList.argtypes = [ctypes.c_void_p]
setupapi.SetupDiDestroyDeviceInfoList.restype = wintypes.BOOL

kernel32.CreateFileW.argtypes = [ctypes.c_wchar_p, wintypes.DWORD, wintypes.DWORD, ctypes.c_void_p, wintypes.DWORD, wintypes.DWORD, ctypes.c_void_p]
kernel32.CreateFileW.restype = wintypes.HANDLE

kernel32.CloseHandle.argtypes = [wintypes.HANDLE]
kernel32.CloseHandle.restype = wintypes.BOOL

kernel32.CreateEventW.argtypes = [ctypes.c_void_p, wintypes.BOOL, wintypes.BOOL, ctypes.c_wchar_p]
kernel32.CreateEventW.restype = wintypes.HANDLE

kernel32.WaitForSingleObject.argtypes = [wintypes.HANDLE, wintypes.DWORD]
kernel32.WaitForSingleObject.restype = wintypes.DWORD

kernel32.GetOverlappedResult.argtypes = [wintypes.HANDLE, ctypes.c_void_p, ctypes.c_void_p, wintypes.BOOL]
kernel32.GetOverlappedResult.restype = wintypes.BOOL

winusb.WinUsb_Initialize.argtypes = [wintypes.HANDLE, ctypes.c_void_p]
winusb.WinUsb_Initialize.restype = wintypes.BOOL

winusb.WinUsb_QueryInterfaceSettings.argtypes = [ctypes.c_void_p, ctypes.c_ubyte, ctypes.c_void_p]
winusb.WinUsb_QueryInterfaceSettings.restype = wintypes.BOOL

winusb.WinUsb_QueryPipe.argtypes = [ctypes.c_void_p, ctypes.c_ubyte, ctypes.c_ubyte, ctypes.c_void_p]
winusb.WinUsb_QueryPipe.restype = wintypes.BOOL

winusb.WinUsb_SetPipePolicy.argtypes = [ctypes.c_void_p, ctypes.c_ubyte, wintypes.DWORD, wintypes.DWORD, ctypes.c_void_p]
winusb.WinUsb_SetPipePolicy.restype = wintypes.BOOL

winusb.WinUsb_ReadPipe.argtypes = [ctypes.c_void_p, ctypes.c_ubyte, ctypes.c_void_p, wintypes.DWORD, ctypes.c_void_p, ctypes.c_void_p]
winusb.WinUsb_ReadPipe.restype = wintypes.BOOL

winusb.WinUsb_AbortPipe.argtypes = [ctypes.c_void_p, ctypes.c_ubyte]
winusb.WinUsb_AbortPipe.restype = wintypes.BOOL

winusb.WinUsb_Free.argtypes = [ctypes.c_void_p]
winusb.WinUsb_Free.restype = wintypes.BOOL

def find_device_path():
    guids_to_try = [GUID_BULK_BYTES, GUID_WINUSB_BYTES, GUID_USB_DEV_BYTES]

    for guid_b in guids_to_try:
        guid = GUID_STRUCT.from_buffer_copy(guid_b)
        h_dev_info = setupapi.SetupDiGetClassDevsW(
            ctypes.byref(guid),
            None,
            None,
            DIGCF_PRESENT | DIGCF_DEVICEINTERFACE
        )
        if not h_dev_info or h_dev_info == -1 or h_dev_info == 0xFFFFFFFFFFFFFFFF:
            continue

        interface_data = SP_DEVICE_INTERFACE_DATA()
        interface_data.cbSize = ctypes.sizeof(SP_DEVICE_INTERFACE_DATA)

        index = 0
        while setupapi.SetupDiEnumDeviceInterfaces(h_dev_info, None, ctypes.byref(guid), index, ctypes.byref(interface_data)):
            buf = ctypes.create_string_buffer(1024)
            cb_size = 8 if ctypes.sizeof(ctypes.c_void_p) == 8 else 6
            ctypes.memmove(buf, ctypes.byref(wintypes.DWORD(cb_size)), 4)

            if setupapi.SetupDiGetDeviceInterfaceDetailW(h_dev_info, ctypes.byref(interface_data), buf, 1024, None, None):
                path = ctypes.wstring_at(ctypes.addressof(buf) + 4)
                path_upper = path.upper()
                if "MI_04" in path_upper or "MI_02" in path_upper or "1D6B" in path_upper or "0104" in path_upper or "0105" in path_upper or "WINUSB" in path_upper:
                    setupapi.SetupDiDestroyDeviceInfoList(h_dev_info)
                    return path
            index += 1

        setupapi.SetupDiDestroyDeviceInfoList(h_dev_info)

    return None

class PyWinUSBDevice:
    def __init__(self):
        self.h_device = INVALID_HANDLE_VALUE
        self.h_winusb = None
        self.bulk_in_pipe = 0x81

    def open(self):
        self.close()
        path = find_device_path()
        if not path:
            return False

        print(f"[PyWinUSB] Opening device path: {path}")
        self.h_device = kernel32.CreateFileW(
            path,
            GENERIC_READ | GENERIC_WRITE,
            FILE_SHARE_READ | FILE_SHARE_WRITE,
            None,
            OPEN_EXISTING,
            FILE_ATTRIBUTE_NORMAL | FILE_FLAG_OVERLAPPED,
            None
        )

        if not self.h_device or self.h_device == INVALID_HANDLE_VALUE:
            print(f"[PyWinUSB] CreateFileW failed. Error: {kernel32.GetLastError()}")
            return False

        h_winusb_val = ctypes.c_void_p()
        if not winusb.WinUsb_Initialize(self.h_device, ctypes.byref(h_winusb_val)):
            print(f"[PyWinUSB] WinUsb_Initialize failed. Error: {kernel32.GetLastError()}")
            kernel32.CloseHandle(self.h_device)
            self.h_device = INVALID_HANDLE_VALUE
            return False

        self.h_winusb = h_winusb_val.value

        # Query Pipe ID
        iface_desc = USB_INTERFACE_DESCRIPTOR()
        if winusb.WinUsb_QueryInterfaceSettings(self.h_winusb, 0, ctypes.byref(iface_desc)):
            for i in range(iface_desc.bNumEndpoints):
                pipe_info = WINUSB_PIPE_INFORMATION()
                if winusb.WinUsb_QueryPipe(self.h_winusb, 0, i, ctypes.byref(pipe_info)):
                    if pipe_info.PipeId & 0x80:
                        self.bulk_in_pipe = pipe_info.PipeId
                        print(f"[PyWinUSB] Found Bulk IN Pipe: 0x{self.bulk_in_pipe:02X}")

        # Set 3s timeout
        timeout = wintypes.ULONG(3000)
        winusb.WinUsb_SetPipePolicy(self.h_winusb, self.bulk_in_pipe, PIPE_TRANSFER_TIMEOUT, ctypes.sizeof(timeout), ctypes.byref(timeout))
        return True

    def read_exact(self, length, timeout_ms=3000):
        if not self.h_winusb:
            return None

        buf = (ctypes.c_ubyte * length)()
        bytes_read = wintypes.DWORD(0)

        ov = OVERLAPPED()
        ov.hEvent = kernel32.CreateEventW(None, True, False, None)

        res = winusb.WinUsb_ReadPipe(self.h_winusb, self.bulk_in_pipe, buf, length, ctypes.byref(bytes_read), ctypes.byref(ov))
        if not res:
            err = kernel32.GetLastError()
            if err == 997: # ERROR_IO_PENDING
                wait_res = kernel32.WaitForSingleObject(ov.hEvent, timeout_ms)
                if wait_res == 0:
                    kernel32.GetOverlappedResult(self.h_device, ctypes.byref(ov), ctypes.byref(bytes_read), False)
                else:
                    winusb.WinUsb_AbortPipe(self.h_winusb, self.bulk_in_pipe)
                    kernel32.CloseHandle(ov.hEvent)
                    return None
            else:
                kernel32.CloseHandle(ov.hEvent)
                return None

        kernel32.CloseHandle(ov.hEvent)
        return bytes(buf[:bytes_read.value])

    def read_packet(self, timeout_ms=3000):
        hdr_bytes = self.read_exact(16, timeout_ms)
        if not hdr_bytes or len(hdr_bytes) != 16:
            return None, None

        magic, payload_len, ts = struct.unpack('<IIQ', hdr_bytes)
        if magic != UBST_MAGIC:
            print(f"[PyWinUSB] Invalid Magic: 0x{magic:08X}")
            return None, None

        payload = b""
        if payload_len > 0:
            payload = self.read_exact(payload_len, timeout_ms)
            if payload is None or len(payload) != payload_len:
                return None, None

        return (magic, payload_len, ts), payload

    def close(self):
        if self.h_winusb:
            winusb.WinUsb_Free(self.h_winusb)
            self.h_winusb = None
        if self.h_device and self.h_device != INVALID_HANDLE_VALUE:
            kernel32.CloseHandle(self.h_device)
            self.h_device = INVALID_HANDLE_VALUE

def run_phase1(duration_sec=10):
    dev = PyWinUSBDevice()
    print("Connecting to Pi USB Bulk device...")
    start_wait = time.time()
    while not dev.open():
        time.sleep(1)
        if time.time() - start_wait > 15:
            print("Timeout waiting for device.")
            return False

    print("Phase 1: Reading 'Hello World' packets...")
    received_count = 0
    start_time = time.time()
    while time.time() - start_time < duration_sec:
        hdr, payload = dev.read_packet(timeout_ms=2000)
        if hdr and payload:
            text = payload.decode('utf-8', errors='ignore')
            received_count += 1
            if received_count % 10 == 1:
                print(f"[Received #{received_count}] {text}")

    dev.close()
    print(f"Phase 1 finished. Total packets received: {received_count}")
    return received_count > 0

def run_phase2(out_path="stream.h264", max_bytes=100*1024*1024, timeout_sec=60):
    dev = PyWinUSBDevice()
    print("Connecting to Pi USB Bulk device...")
    start_wait = time.time()
    while not dev.open():
        time.sleep(1)
        if time.time() - start_wait > 15:
            print("Timeout waiting for device.")
            return False, None

    print(f"Phase 2: Streaming file to {out_path}...")
    total_bytes = 0
    hasher = hashlib.sha256()
    start_time = time.time()

    with open(out_path, "wb") as f:
        while total_bytes < max_bytes and (time.time() - start_time < timeout_sec):
            hdr, payload = dev.read_packet(timeout_ms=3000)
            if hdr and payload:
                f.write(payload)
                hasher.update(payload)
                total_bytes += len(payload)
                elapsed = time.time() - start_time
                mb = total_bytes / (1024 * 1024)
                mbps = mb / elapsed if elapsed > 0 else 0
                print(f"\rReceived: {mb:.2f} MB ({mbps:.2f} MB/s)", end="", flush=True)
            else:
                if total_bytes > 0:
                    break

    dev.close()
    sha256_hex = hasher.hexdigest()
    print(f"\nPhase 2 Complete. Total Received: {total_bytes} bytes. SHA256: {sha256_hex}")
    return total_bytes > 0, sha256_hex

if __name__ == '__main__':
    mode = sys.argv[1] if len(sys.argv) > 1 else '--phase1'
    if mode == '--phase1':
        run_phase1(10)
    elif mode == '--phase2':
        out_f = sys.argv[2] if len(sys.argv) > 2 else 'stream.h264'
        run_phase2(out_f)
