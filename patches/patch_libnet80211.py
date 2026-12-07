# patches/patch_libnet80211.py
# PlatformIO pre-build hook: verifies -Wl,-zmuldefs and weakens
# ieee80211_raw_frame_sanity_check inside libnet80211.a (ieee80211_output.o)
# so raw 0xC0 deauth frames pass esp_wifi_80211_tx().

import os
import shutil
import subprocess
import tempfile

Import("env")


def locate_libnet80211(platform):
    pkg_dir = platform.get_package_dir("framework-arduinoespressif32")
    if not pkg_dir:
        return None
    candidates = [
        os.path.join(pkg_dir, "tools", "sdk", "esp32", "lib", "libnet80211.a"),
        os.path.join(pkg_dir, "tools", "esp32-arduino-libs", "esp32", "lib", "libnet80211.a"),
    ]
    for path in candidates:
        if os.path.isfile(path):
            return path
    return None


def weaken_sanity_check(lib_path):
    backup = lib_path + ".orig"
    if not os.path.isfile(backup):
        shutil.copy2(lib_path, backup)

    ar = env.subst("$AR")
    objcopy = ar.replace("gcc-ar", "objcopy") if "gcc-ar" in ar else ar.replace("-ar", "-objcopy")
    nm = ar.replace("gcc-ar", "nm") if "gcc-ar" in ar else ar.replace("-ar", "-nm")

    # Check if symbol is already weak ('W')
    res = subprocess.run([nm, "-g", lib_path], capture_output=True, text=True)
    for line in res.stdout.splitlines():
        if "ieee80211_raw_frame_sanity_check" in line and " W " in line:
            print("[patch_libnet80211] ieee80211_raw_frame_sanity_check already weak.")
            return

    with tempfile.TemporaryDirectory() as tmp:
        subprocess.run([ar, "x", lib_path, "ieee80211_output.o"], cwd=tmp, check=True)
        obj_path = os.path.join(tmp, "ieee80211_output.o")
        if not os.path.isfile(obj_path):
            print("[patch_libnet80211] ieee80211_output.o not found; relying on -Wl,-zmuldefs.")
            return
        subprocess.run(
            [objcopy, "--weaken-symbol=ieee80211_raw_frame_sanity_check", obj_path],
            check=True,
        )
        subprocess.run([ar, "r", lib_path, obj_path], check=True)
        print("[patch_libnet80211] Weakened ieee80211_raw_frame_sanity_check in", lib_path)


platform = env.PioPlatform()
lib_path = locate_libnet80211(platform)
if lib_path:
    try:
        weaken_sanity_check(lib_path)
    except Exception as exc:
        print("[patch_libnet80211] Non-fatal patch skip (using -Wl,-zmuldefs):", exc)
else:
    print("[patch_libnet80211] libnet80211.a not located; relying on -Wl,-zmuldefs.")
