#!/bin/sh
# kgui's pure parts, compiled and run on the host. Needs the SDK's headers and
# ESP-IDF's Unity (IDF_PATH), no board and no idf.py.
set -e
cd "$(dirname "$0")"
sdk=../../../sdk/components
unity="$IDF_PATH/components/unity/unity/src"
out="${TMPDIR:-/tmp}/kode_kgui_tests"
mkdir -p "$out"

# The configuration every binary here is built with, in the sdkconfig.h the
# firmware's headers include: the send of the fault's report is on, so every
# case of it is built and run. One file for all of them, as one sdkconfig is
# for the firmware: the option decides what the headers declare.
mkdir -p "$out/config"
printf '#define CONFIG_KODEOS_DUMP_HTTP 1\n' > "$out/config/sdkconfig.h"

inc="-I.. -I../include -I../screens -I$out/config -I$unity \
 -I$sdk/kui/core/include -I$sdk/kdefs/include -I$sdk/klog/include -I$sdk/kdrv/apps/include \
 -I$sdk/khal/nvs/include -I$sdk/khal/sync/include -I$sdk/khal/system/include"

# The SDK's and Unity's own sources are built as they are, without -Werror.
cc -std=c11 $inc -c "$unity/unity.c" -o "$out/unity.o"
cc -std=c11 $inc -c "$sdk/kdrv/apps/src/kapp_cat.c" -o "$out/kapp_cat.o"

# One host binary for each pure part: the declared cases are counted against
# the ones that ran, so a case that is declared and never run fails the script.
run_suite() {
    name=$1
    shift
    cc -std=c11 -Wall -Wextra -Werror $inc "$@" \
        "$out/unity.o" -o "$out/$name"
    # A case that is declared and never run would pass in silence.
    declared=$(grep -c '^void test_' "test_$name.c")
    result=$("$out/$name" < /dev/null) || { echo "$result"; exit 1; }
    echo "$result"
    ran=$(echo "$result" | awk '/[0-9]+ Tests [0-9]+ Failures/ { print $1; exit }')
    if [ "${ran:-0}" != "$declared" ]; then
        echo "FAIL  $name: $declared cases declared, ${ran:-0} ran"
        exit 1
    fi
}

run_suite kgui_group test_kgui_group.c ../kgui_group.c kgui_group_stubs.c "$out/kapp_cat.o"
run_suite kgui_dtext test_kgui_dtext.c ../kgui_dtext.c

# The kit's own font files, for the tests that measure a word: a font is data,
# and font_shim/lvgl.h is the part of LVGL that data is written in.
fonts=""
for f in body name title display_40 digits_28 digits_34 digits_40; do
    cc -std=c11 -Ifont_shim -c "$sdk/kui/fonts/src/kui_font_$f.c" -o "$out/font_$f.o"
    fonts="$fonts $out/font_$f.o"
done
# The folders' titles against the narrowest row the list rests with, and
# against the page's bar.
run_suite kgui_titles -Ifont_shim -I"$sdk/kbsp/board/include" \
    -I"$sdk/kdrv/display/include" -I"$sdk/kui/drag/include" test_kgui_titles.c kgui_text_px.c \
    $fonts ../kgui_group.c kgui_group_stubs.c "$out/kapp_cat.o" ../kgui_motion.c \
    ../kgui_dtext.c ../kgui_osrel.c ../kgui_selftest.c -lm
# The system cards' buttons: the letter a pair shares, measured in the fonts.
run_suite kgui_card -Ifont_shim test_kgui_card.c ../kgui_card.c kgui_text_px.c $fonts
# The scenes' English words are a table: no stubs.
run_suite kgui_scene_label test_kgui_scene_label.c ../kgui_scene_label.c
# A length of time's words and the step round a setting's: a table, no stubs.
run_suite kgui_span_label test_kgui_span_label.c ../kgui_span_label.c
# The arc runs the edge's path: its numbers come from kgui_edge.h.
run_suite kgui_off test_kgui_off.c ../screens/kgui_off.c
# The edge's curves are pure: no LVGL, no stubs.
run_suite kgui_edge test_kgui_edge.c ../kgui_edge.c
# The battery's liquid is pure too.
run_suite kgui_fluid test_kgui_fluid.c ../kgui_fluid.c -lm
# The landing after Welcome: its mark, its clock and the ring's path.
run_suite kgui_welcome test_kgui_welcome.c ../kgui_welcome.c

# The system cards' words read two enums and one call of kaos.h, and the Kode
# online row a third enum, whose QP and FreeRTOS the host has not got: they
# are cut out of the SDK's own sources.
kaos="$sdk/kaos/core/include/kaos.h"
boot="$sdk/kaos/boot/src/boot_ao.c"
mkdir -p "$out/kaos"
{
    printf '#ifndef KAOS_H\n#define KAOS_H\n#include <stdint.h>\n'
    awk '/^typedef enum \{/ { buf = ""; grab = 1 }
         grab { buf = buf $0 "\n" }
         grab && /^\} / { if ($0 ~ /^\} (kboot_(app_end|reset_step)_t|chan_state_t);/) printf "%s", buf; grab = 0 }' "$kaos"
    printf 'const char *boot_reset_step_name(uint8_t step);\n#endif\n'
} > "$out/kaos/kaos.h"
{
    printf '#include "kaos.h"\n'
    awk '/^const char \*boot_reset_step_name\(uint8_t step\)$/ { grab = 1 }
         grab { print }
         grab && /^\}$/ { exit }' "$boot"
} > "$out/boot_reset_step.c"
if [ "$(grep -c '^} kboot_' "$out/kaos/kaos.h")" != 2 ] \
   || ! grep -q '^} chan_state_t;' "$out/kaos/kaos.h" \
   || ! grep -q '^const char \*boot_reset_step_name' "$out/boot_reset_step.c"; then
    echo "FAIL  kgui_reset, kgui_wifi: kaos.h or boot_ao.c no longer has what the cut expects"
    exit 1
fi
run_suite kgui_reset -I"$out/kaos" test_kgui_reset.c ../kgui_syscard.c "$out/boot_reset_step.c"
# The critical battery card's latch, in the same file.
run_suite kgui_crit -I"$out/kaos" test_kgui_crit.c ../kgui_syscard.c "$out/boot_reset_step.c"

# What a cable is doing, in words: the chip's vocabulary and no chip.
run_suite kgui_charge -I"$sdk/kdrv/power/include" test_kgui_charge.c ../kgui_charge.c
# The charge's light: its contact, its path and its moments, and no LVGL.
run_suite kgui_glow -I"$sdk/kbsp/board/include" -I"$sdk/kdrv/power/include" test_kgui_glow.c \
    ../kgui_glow.c ../kgui_charge.c -lm

# Whose face a write's card wears: strings and two flags.
run_suite kgui_wface test_kgui_wface.c ../kgui_wface.c

# When a pack is given up for its canvas.
run_suite kgui_pack_fit test_kgui_pack_fit.c ../kgui_pack_fit.c

# The radios' rows: their words read kdrv_wifi.h's reasons, and the Kode
# online row's press the channel's states from the cut kaos.h.
run_suite kgui_wifi -I"$sdk/kdrv/radio/include" -I"$out/kaos" test_kgui_wifi.c ../kgui_wifi.c
# The update service's answer, About's row and the card at boot: no SDK
# header at all.
run_suite kgui_osrel test_kgui_osrel.c ../kgui_osrel.c
# The radio's own update: the question, the answer, the start; it reads its
# answers with kgui_osrel's parser.
run_suite kgui_c5up test_kgui_c5up.c ../kgui_c5up.c ../kgui_osrel.c
# The fault notice: its record, when its card rises and what it offers. The
# Stopped card's words come from kgui_syscard.h's macros; no SDK header.
run_suite kgui_fault test_kgui_fault.c ../kgui_fault.c
# The card of a write and of its failure: what each says and offers.
run_suite kgui_wcard test_kgui_wcard.c ../kgui_wcard.c
# The Time page's steps, zones and prompt: the C library's mktime, and
# the fonts its zones are measured in.
run_suite kgui_clock -Ifont_shim -I"$sdk/kdrv/clocks/include" test_kgui_clock.c ../kgui_clock.c \
    kgui_text_px.c $fonts
# The spaces a typed name loses at both ends.
run_suite kgui_trim test_kgui_trim.c ../kgui_trim.c
# An app's name made shorter: the letters of its disc and the cut with dots.
run_suite kgui_name test_kgui_name.c ../kgui_name.c
# What About says of the card and of the name.
run_suite kgui_about test_kgui_about.c ../kgui_about.c
# What the Self-test page says about a run: its rows in, checks and words out.
run_suite kgui_selftest test_kgui_selftest.c ../kgui_selftest.c
# The cards of its steps, measured in the fonts.
run_suite kgui_testcard -Ifont_shim test_kgui_testcard.c ../kgui_testcard.c ../kgui_card.c \
    kgui_text_px.c $fonts
# What the rows of Settings say, measured in the font they wear.
run_suite kgui_setrow -Ifont_shim test_kgui_setrow.c ../kgui_setrow.c kgui_text_px.c $fonts
# Kody's line drawing at Rest is pure too.
run_suite kgui_rest test_kgui_rest.c ../kgui_rest.c
# What the motor does for the volume's stop and the Vibration row, and the
# scale apps' buzzes get.
run_suite kgui_vib test_kgui_vib.c ../kgui_vib.c

# The shelf of recents reads the rail's numbers (kgui_motion.h), whose headers
# name the board's glass and the display's frame.
run_suite kgui_shelf -I"$sdk/kbsp/board/include" -I"$sdk/kdrv/display/include" \
    -I"$sdk/kui/drag/include" test_kgui_shelf.c ../kgui_shelf.c ../kgui_motion.c -lm
# Where a list stands.
run_suite kgui_motion -I"$sdk/kbsp/board/include" -I"$sdk/kdrv/display/include" \
    -I"$sdk/kui/drag/include" test_kgui_motion.c ../kgui_motion.c -lm
# Which rows of a page of choices are on the glass, and where it rests.
run_suite kgui_choice test_kgui_choice.c ../kgui_choice.c
# The keypad's typing, over the kit's multitap.
run_suite kgui_typing -I"$sdk/kui/multitap/include" test_kgui_typing.c ../kgui_typing.c \
    "$sdk/kui/multitap/src/kui_multitap.c"
