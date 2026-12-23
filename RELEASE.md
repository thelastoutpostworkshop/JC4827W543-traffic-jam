# Traffic Jam 1.0.0

For the **JC4827W543C capacitive-touch** display with ESP32-S3, GT911, 4 MB flash and 8 MB OPI PSRAM. The resistive-touch variant uses different hardware.

## What's new

- Pick a city and try a light before the clock starts. The illustrated guide also covers emergency calls and scoring. Choose Skip or Done to remember your choice on this board. Use Help on the city screen or in Pause to see it again.
- The first traffic waves arrive farther apart. The extra space disappears over the first 80 seconds. In Paris the busiest approaches rotate every 30 seconds from the one-minute mark.
- Pause shows your current score and city record. A new record earns a banner on the results screen. About shows the firmware version alongside the portrait and Maker Tools QR code.
- Existing records and volume settings use the same storage keys. Medal thresholds are unchanged. Earlier scores remain visible even though the traffic patterns have changed.

## Install from source

Extract the whole archive. In VS Code with Arduino Maker Workshop, open the `JC4827W543-traffic-jam` folder, connect the sketch, select the **midtown** profile and choose the board's serial port. Compile and upload. The play profile contains all three cities. The separate `midtown-test` profile runs automated tests.

## Install the included firmware

Uploading replaces the existing firmware. Back up anything you need from a different application before flashing. Confirm the board model and port, and close any open serial monitor. From the extracted archive root, run the following with esptool 5 installed. Replace `COM8` with your port.

```sh
esptool --chip esp32s3 --port COM8 write-flash --flash-mode dio --flash-freq 80m --flash-size 4MB 0x0 firmware/bootloader.bin 0x8000 firmware/partitions.bin 0xe000 firmware/boot_app0.bin 0x10000 firmware/traffic-jam.bin
```

These four segments leave the space between the partition table and boot data untouched. Use the included files together. On reset you should see the animated city cards. Open **About** to check the version. The play build reports `Traffic Jam | v1.0.0 | test=0` at 115200 baud.

`BUILD.txt` records the source commit and play profile. `SHA256SUMS.txt` lists the SHA-256 digest of every other file in the ZIP. With sha256sum installed, run `sha256sum -c SHA256SUMS.txt` from the extracted root.

## Rebuild the ZIP

From a clean checkout, compile the play profile and verify the upload and serial capture on the target board. Use the build directory from that compile. The script reads committed source and compares the compiled source copies under `src/` with the commit, then checks the firmware version, assembly symbols, partition capacity and merged image offsets. It requires Python 3 and Git and refuses to replace an existing ZIP.

```sh
python tools/package-release.py ../Traffic-Jam-1.0.0.zip --build build/build_midtown
```

## Record a gameplay preview

Run `node tools/movie.js traffic-jam.mp4` from the sketch directory. Choose a new output filename. The script needs Node.js, a C++17 compiler, FFmpeg with libx264 and AAC, and about 480 MB of temporary space. Set `CXX` to the compiler executable if it isn't `c++`. The script also accepts the path to `zig.exe`. The edited desktop recording uses the game's renderer, traffic simulation and sound generators. It does not capture the physical display or speaker.
