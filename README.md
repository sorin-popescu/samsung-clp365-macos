# Samsung CLP-365W on modern macOS

A native Apple Silicon print driver for the Samsung CLP-365W color laser printer, plus a small tool that puts the printer on Wi-Fi over USB. No Rosetta or Ghostscript needed.

Samsung's own Mac software for this printer dates from 2015, and the printer doesn't appear to support AirPrint.

**Tested on:** one CLP-365W, macOS 15.7, Apple Silicon. Printing over both USB and Wi-Fi works. Other CLP-360 series models may work but are untested. This is an unofficial project with no connection to Samsung or HP.

## Install the driver

You need Apple's command line tools (`xcode-select --install`).

1. Connect the printer by USB and turn it on. If the Mac asks to allow the accessory, click **Allow**.
2. Build and install:

   ```sh
   make
   sudo ./install.sh
   ```

   The first `make` needs an internet connection. It downloads part of [foo2zjs](https://github.com/OpenPrinting/foo2zjs), pinned to one commit, and checks each file against `foo2zjs.sha256` before building.

3. Print a test page. It should look like [preview.png](preview.png).

   ```sh
   lp -d Samsung_CLP_365W -o media=A4 test.pdf
   ```

The printer appears as **Samsung CLP-365W** in every app. To remove it, run `sudo ./uninstall.sh`.

## Connect the printer to Wi-Fi

This works without WPS or Samsung's setup app. Your network needs 2.4 GHz and WPA2.

1. Keep the printer connected by USB.
2. Send it your network name, exactly as it appears in your Wi-Fi list, including capital letters:

   ```sh
   ./clpwifi join "YOUR_WIFI_NAME"
   ```

   It asks for the Wi-Fi password, which stays hidden and is sent only to the printer.

3. **Turn the printer off, wait 10 seconds, and turn it back on.** It may not connect until you do.
4. Wait about 2 minutes for a solid WPS light, then check:

   ```sh
   ./clpwifi status
   ```

   Look for `LINK_STATUS: Connected`, and note `HOST_NAME`.

5. Switch the Mac to printing over Wi-Fi, using that host name:

   ```sh
   lpadmin -p Samsung_CLP_365W -v "socket://HOST_NAME.local:9100"
   ```

You can now unplug the USB cable.

### If you change your Wi-Fi password or router

Connect the USB cable, run `./clpwifi join "YOUR_WIFI_NAME"` again, then turn the printer off and on.

## Troubleshooting

- **Printer not found over USB:** if it's plugged into a hub, make sure the hub was allowed too. Check **System Settings > Privacy & Security > Allow accessories to connect**.
- **"The printer accepted the settings" but it won't connect:** the printer doesn't check the password at that point. Restart it, then run `join` again in case of a typo.
- **`clpwifi scan` gets no reply:** this happened on the test printer. You don't need it to join a network.

## Limitations

- Colors aren't calibrated to match Samsung's original driver.
- All pages in one job must be the same paper size.
- Apple has deprecated printer drivers of this kind, so a future macOS version may stop supporting them.

## How it works

macOS turns each page into an image. `rastertoclp365` splits that into cyan, magenta, yellow and black dots, and `foo2qpdl` encodes them in QPDL, the printer's own language.

## Updating foo2zjs

Change `FOO2ZJS_COMMIT` in the `Makefile` and update the checksums in `foo2zjs.sha256`. Then rebuild and print a test page before relying on it.

## Credits and license

- The driver is built with [OpenPrinting/foo2zjs](https://github.com/OpenPrinting/foo2zjs): `foo2qpdl` by Rick Richardson and others, and JBIG-KIT by Markus Kuhn. It isn't included here. `make` downloads the six files it needs.
- The USB Wi-Fi message format was learned from [eguerrao/samsung-ml2165w-wifi-panel](https://github.com/eguerrao/samsung-ml2165w-wifi-panel) (MIT).

Licensed under GPL-2.0-or-later. See [LICENSE](LICENSE).
