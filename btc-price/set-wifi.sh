#!/bin/bash
# Asks for the Wi-Fi name and password and saves them to .env, which git ignores.
cd "$(dirname "$0")" || exit 1
IFS= read -r -p "Wi-Fi name (2.4 GHz): " ssid
IFS= read -r -s -p "Wi-Fi password (hidden while you type): " password
echo
umask 077
printf 'WIFI_SSID=%s\nWIFI_PASSWORD=%s\n' "$ssid" "$password" > .env
echo "Saved to $(pwd)/.env"
