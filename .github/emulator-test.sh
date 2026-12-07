#!/usr/bin/env bash
# TEMPORARY, to be removed again: what happens to the app when Android
# re-creates its activity? Runs the same experiment twice, once with SDL's
# default behaviour and once with SDL_HINT_ANDROID_ALLOW_RECREATE_ACTIVITY.
set -u
export PATH="$ANDROID_HOME/platform-tools:$PATH"
export ANDROID_AVD_HOME="$HOME/.android/avd"
mkdir -p "$ANDROID_AVD_HOME"
apk=android/app/build/outputs/apk/debug/app-debug.apk
pkg=com.example.hellosdl

echo 'KERNEL=="kvm", GROUP="kvm", MODE="0666", OPTIONS+="static_node=kvm"' | sudo tee /etc/udev/rules.d/99-kvm4all.rules
sudo udevadm control --reload-rules && sudo udevadm trigger --name-match=kvm
tools="$ANDROID_HOME/cmdline-tools/latest/bin"
image='system-images;android-35;google_apis;x86_64'
yes | "$tools/sdkmanager" --install emulator "$image" > /dev/null
echo no | "$tools/avdmanager" create avd -n test -k "$image" --device pixel_6
"$ANDROID_HOME/emulator/emulator" -avd test -no-window -no-audio -no-boot-anim -no-snapshot -gpu swiftshader_indirect > emulator.log 2>&1 &
timeout 180 adb wait-for-device || { cat emulator.log; exit 1; }
timeout 600 sh -c 'until [ "$(adb shell getprop sys.boot_completed 2>/dev/null | tr -d "\r")" = 1 ]; do sleep 2; done' || { tail -50 emulator.log; exit 1; }
echo "booted; letting the boot-time configuration changes pass"
sleep 75

shot() {
    adb exec-out screencap -p > "$1.png"
    echo "SHOT-BEGIN $1"; base64 "$1.png"; echo "SHOT-END $1"
}

state() {
    echo "$1: pid [$(adb shell pidof $pkg | tr -d '\r')] resumed [$(adb shell dumpsys activity activities | grep -m1 -E 'topResumedActivity|mResumedActivity' | tr -d '\r' | sed 's/^ *//')]"
}

# Switching between gesture and three-button navigation enables a system
# overlay. That changes every app's asset paths, which is a configuration
# change that apps cannot declare in android:configChanges.
flip_navigation() {
    adb shell cmd overlay list | grep -i navbar
    if adb shell cmd overlay list | grep -q '\[x\] com.android.internal.systemui.navbar.gestural'; then
        adb shell cmd overlay enable-exclusive --category com.android.internal.systemui.navbar.threebutton
    else
        adb shell cmd overlay enable-exclusive --category com.android.internal.systemui.navbar.gestural
    fi
    echo "overlay command exit code: $?"
}

run_case() {
    local name=$1
    echo "=================== case: $name"
    adb logcat -c
    adb uninstall $pkg > /dev/null 2>&1
    adb install "$apk" | tail -1
    adb shell am start -W -n $pkg/.MainActivity | grep -E 'Status|Error'
    sleep 6
    state "$name after launch"
    for xy in "300 900" "540 1200" "800 1500"; do adb shell input tap $xy; sleep 0.5; done
    sleep 1
    shot "$name-before"
    echo "--- changing the navigation mode"
    flip_navigation
    for t in 2 4 6 8 10 12; do sleep 2; state "$name +${t}s"; done
    shot "$name-after"
    echo "--- starting the app again, as from the launcher icon"
    adb shell am start -W -a android.intent.action.MAIN -c android.intent.category.LAUNCHER -n $pkg/.MainActivity | grep -E 'Status|Error|LaunchState'
    sleep 6
    state "$name after starting again"
    shot "$name-again"
    echo "--- logcat"
    adb logcat -d -v time | grep -E "Config changes=|hellosdl.*has died|System.exit|V/SDL |Displayed $pkg|finishDrawing of relaunch.*hellosdl|FATAL|F/libc" | cut -c1-170 | tail -90
    adb shell am force-stop $pkg
    sleep 2
}

certs() {
    ls -la --time-style=full-iso "$HOME"/.android/*.keystore
    "$(ls -d "$ANDROID_HOME"/build-tools/* | tail -1)/apksigner" verify --print-certs "$apk" | grep -E 'SHA-256|DN'
}

certs
run_case default

echo "=================== rebuilding with the hint"
sed -i 's|^    if (!SDL_Init(SDL_INIT_VIDEO)) {$|    SDL_SetHint(SDL_HINT_ANDROID_ALLOW_RECREATE_ACTIVITY, "1");\n&|' src/main.c
git diff --stat src/main.c
git diff src/main.c | grep '^[+-] '
(cd android && ./gradlew -q assembleDebug) || exit 1

certs
run_case hint

adb emu kill || true
