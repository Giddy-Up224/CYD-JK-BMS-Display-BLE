## Download

| File | Board |
|---|---|
| `cyd-jk-bms-display-{version}-cyd.bin` | Cheap Yellow Display (ESP32-2432S028R) |
| `cyd-jk-bms-display-{version}-fnk0104.bin` | Freenove FNK0104 (2.8" ESP32-S3 display) |
| `SHA256SUMS.txt` | Checksums of the files above |

Each `.bin` is the complete flash image: write it at offset **0x0**.

## Flashing

**In the browser** (Chrome or Edge): open [ESP Tool](https://espressif.github.io/esptool-js/), connect,
add the `.bin` for your board at address `0x0`, and program.

**From the command line** ([esptool](https://github.com/espressif/esptool)):

```shell
# On Windows: (replace the port with your actual port)
esptool -p COMx erase-flash
esptool -p COMx --baud 460800 write-flash 0x0 cyd-jk-bms-display-{version}-fnk0104.bin
# On Linux: (replace the port with your actual port)
esptool.py -p /dev/ttyUSB* erase-flash
esptool.py -p /dev/ttyUSB* --baud 460800 write-flash 0x0 cyd-jk-bms-display-{version}-fnk0104.bin
```

Use the file for your board and replace COMx with its port. Erasing first clears the saved device and
settings; leave it out to keep them.

If a CYD doesn't connect (*Wrong boot mode*), hold **BOOT**, start the flash again, and release **BOOT**
once writing has started. The FNK0104 needs no buttons.

## Changes
