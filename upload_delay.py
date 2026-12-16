# PlatformIO extra script: on macOS, wait a moment after the 1200 bps reset before bossac starts writing.
#
# The reset reboots the QT Py into its UF2 bootloader, which shows up as both a serial port and a
# QTPY_BOOT drive. macOS mounts and scans that drive right away, and while it does, the bootloader is
# too busy to answer bossac, so the first flash write fails with "SAM-BA operation failed".
# (A double-tap of reset worked because the drive had finished mounting before the upload started.)

import sys

Import("env")

if sys.platform == "darwin":
    env.Replace(UPLOADCMD='"$PYTHONEXE" -c "import time; time.sleep(2)" && ' + env["UPLOADCMD"])
