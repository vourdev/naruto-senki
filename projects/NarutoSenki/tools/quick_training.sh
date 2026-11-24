#!/bin/bash
# quick_training.sh - Fast launcher into Training Mode for Naruto Senki
# Usage:
#   ./quick_training.sh           -> Directly enters Character Selection in Training Mode
#   ./quick_training.sh madara    -> Selects Madara Uchiha and starts Training Battle immediately
#   ./quick_training.sh sasuke    -> Selects Sasuke Rinnegan and starts Training Battle immediately
#   ./quick_training.sh sasori    -> Selects Sasori and starts Training Battle immediately

ADB=${ADB:-~/Library/Android/sdk/platform-tools/adb}
TARGET="$1"

# Check device connection
DEVICE_COUNT=$($ADB devices | grep -v "List" | grep "device" | wc -l | tr -d ' ')
if [ "$DEVICE_COUNT" -eq 0 ]; then
    echo "[!] Tidak ada perangkat/emulator yang terdeteksi via ADB."
    echo "    Silakan buka emulator terlebih dahulu, lalu jalankan script ini kembali."
    exit 1
fi

echo "=== [NARSEN] Fast Launching Training Mode ==="

# 1. Bring app to foreground / restart clean
$ADB shell am force-stop com.blacksoul.narutosenki >/dev/null 2>&1
$ADB shell am start -n com.blacksoul.narutosenki/.NarutoSenki >/dev/null 2>&1

echo "Waiting for engine initialization..."
for i in {1..20}; do
    if $ADB logcat -d | grep -q "Initial StartMenu"; then
        break
    fi
    sleep 0.3
done
sleep 0.8

# 2. Tap Title Screen ("PUSH START")
echo "1/3 Entering Main Menu..."
$ADB shell input tap 1200 800
sleep 0.7

# 3. Tap "TRAINING" in Main Menu
echo "2/3 Entering Game Mode..."
$ADB shell input tap 460 605
sleep 0.6

# 4. Tap "Training" mode (first select, second enter)
echo "3/3 Entering Training Character Select..."
$ADB shell input tap 450 720
sleep 0.3
$ADB shell input tap 450 720
sleep 1.0

# 5. Handle character auto-selection if requested
case "$TARGET" in
    madara)
        echo "Auto-selecting Madara Uchiha (Page 3)..."
        # Page 3
        $ADB shell input tap 1544 945
        sleep 0.5
        # Madara Uchiha card (Col 0, Row 0)
        $ADB shell input tap 1031 211
        sleep 0.5
        echo "Starting Battle..."
        $ADB shell input tap 2240 880
        ;;
    sasuke)
        echo "Auto-selecting Sasuke (Page 2)..."
        # Page 2 tab
        $ADB shell input tap 1422 945
        sleep 0.8
        # Sasuke card (Col 4, Row 0 at 1310, 360) - 1st tap highlights, 2nd tap confirms
        $ADB shell input tap 1310 360
        sleep 0.8
        $ADB shell input tap 1310 360
        sleep 0.8
        echo "Starting Battle..."
        # 1st tap opens Map Select
        $ADB shell input tap 2240 880
        sleep 1.0
        # 2nd tap confirms map & launches battle
        $ADB shell input tap 2240 880
        sleep 3.0
        ;;
    sasori)
        echo "Auto-selecting Sasori (Page 2)..."
        # Page 2
        $ADB shell input tap 1422 945
        sleep 0.5
        # Sasori card (Col 3, Row 1)
        $ADB shell input tap 1305 444
        sleep 0.5
        echo "Starting Battle..."
        $ADB shell input tap 2240 880
        ;;
    *)
        echo "Ready! Anda sekarang langsung berada di pemilihan karakter Training Mode."
        ;;
esac

echo "=== Selesai! Emulator siap untuk testing manual Anda. ==="
