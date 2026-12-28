#!/bin/bash
# Removes the printer and driver. Run with sudo.
[ "$(id -u)" = 0 ] || { echo "Please run this with sudo."; exit 1; }
lpadmin -x Samsung_CLP_365W
rm -f /Library/Printers/foo2qpdl/rastertoclp365 /Library/Printers/foo2qpdl/Samsung-CLP-365.ppd
rmdir /Library/Printers/foo2qpdl
echo "Removed."
