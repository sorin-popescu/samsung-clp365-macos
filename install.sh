#!/bin/bash
# Installs the CLP-365 driver and adds the printer over USB. Run with sudo.
set -euo pipefail
[ "$(id -u)" = 0 ] || { echo "Please run this with sudo."; exit 1; }
cd "$(dirname "$0")"
[ -x rastertoclp365 ] || { echo "Build the driver first: run make"; exit 1; }
dest=/Library/Printers/foo2qpdl
uri=$(lpinfo -v | awk '/usb:\/\/Samsung\/CLP-36/ {print $2; exit}')
[ -n "$uri" ] || { echo "Printer not found over USB. Check it is on and plugged in."; exit 1; }
install -d -o root -g wheel -m 755 "$dest"
install -o root -g wheel -m 755 rastertoclp365 "$dest/rastertoclp365"
install -o root -g wheel -m 644 Samsung-CLP-365.ppd "$dest/Samsung-CLP-365.ppd"
xattr -c "$dest/rastertoclp365" "$dest/Samsung-CLP-365.ppd"
lpadmin -p Samsung_CLP_365W -D "Samsung CLP-365W" -v "$uri" -P "$dest/Samsung-CLP-365.ppd" -o printer-is-shared=false -E
echo "Installed. Printer added: Samsung CLP-365W"
