"""Eject the read-only test DMG after copying the application."""
import errno
import os
import subprocess  # nosec B404 - fixed system tool, no shell
import sys
import time


def eject(volume):
    for attempt in range(5):
        result = subprocess.run(["/usr/bin/hdiutil", "detach", volume], check=False)  # nosec B603
        if result.returncode == 0:
            return
        if result.returncode != errno.EBUSY:
            result.check_returncode()
        # The OS can finish ejecting after reporting EBUSY. The directory
        # itself can survive, since the test created it with mktemp.
        time.sleep(2)
        if not os.path.ismount(volume):
            return
    result.check_returncode()


if __name__ == "__main__":
    eject(sys.argv[1])
