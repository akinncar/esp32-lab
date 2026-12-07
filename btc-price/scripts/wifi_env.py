# Runs before each build: turns .env into wifi_env.h inside .pio/ (which git
# ignores), so the Wi-Fi password never sits in a tracked file.
import json
import os

Import("env")  # noqa: F821 (provided by PlatformIO)

project = env.subst("$PROJECT_DIR")  # noqa: F821
values = {}
try:
    with open(os.path.join(project, ".env"), encoding="utf-8") as f:
        for line in f:
            line = line.rstrip("\r\n")
            if "=" in line and not line.lstrip().startswith("#"):
                key, value = line.split("=", 1)
                values[key.strip()] = value
except FileNotFoundError:
    pass

if not values.get("WIFI_SSID") or "WIFI_PASSWORD" not in values:
    print("\nNo Wi-Fi settings: run ./set-wifi.sh, or copy .env.example to .env\n")
    env.Exit(1)  # noqa: F821

# json.dumps escapes quotes and backslashes the same way a C string needs
header = "#pragma once\n#define WIFI_SSID %s\n#define WIFI_PASSWORD %s\n" % (
    json.dumps(values["WIFI_SSID"], ensure_ascii=False),
    json.dumps(values["WIFI_PASSWORD"], ensure_ascii=False),
)
out_dir = os.path.join(project, ".pio", "generated")
out_file = os.path.join(out_dir, "wifi_env.h")
os.makedirs(out_dir, exist_ok=True)
try:
    with open(out_file, encoding="utf-8") as f:
        unchanged = f.read() == header
except FileNotFoundError:
    unchanged = False
if not unchanged:  # rewriting it every time would recompile main.cpp every time
    with open(out_file, "w", encoding="utf-8") as f:
        f.write(header)
env.Append(CPPPATH=[out_dir])  # noqa: F821
