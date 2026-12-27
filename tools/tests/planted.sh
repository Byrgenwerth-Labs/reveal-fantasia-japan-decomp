#!/bin/bash
# planted.sh -- plant mistakes in a copy of this project, and see whether tools/rules.c and tools/compare.py report them. Run it in WSL; tools/selftest.sh does.
#
# The examples of tools/tests/rules can't show everything: they are code of another game, which wasn't optimised. This is about assembly, the places of
# config/proposed.csv and config/accepted.csv, the macros and registers that only some functions may use, `volatile`, the order of the functions, addresses in two halves, texts and tables.
# Each case changes one thing in the copy, runs one tool, looks for one message, and puts everything back.
ROOT=$(cd "$(dirname "$0")/../.." && pwd)
EXE=$(sed -n 's/.*"exe": *"\([^"]*\)".*/\1/p' "$ROOT/config/game.json")
[ -f "$ROOT/orig/$EXE" ] || { echo "planted.sh: no $EXE in orig/"; exit 2; }
T=$(mktemp -d /tmp/gg-planted.XXXXXX) || exit 2
trap 'rm -rf "$T"' EXIT
mkdir -p "$T/orig" "$T/build/bin" "$T/kept" && cp -r "$ROOT/config" "$ROOT/include" "$ROOT/src" "$ROOT/tools" "$T/" && cp "$ROOT/orig/$EXE" "$T/orig/" &&
    { [ ! -d "$ROOT/build/obj" ] || cp -r "$ROOT/build/obj" "$T/build/"; } && make -s -j "${HH_JOBS:-2}" -C "$T/tools" 2>/dev/null || exit 2
cd "$T" || exit 2
EMPTY=src/whook.c MENU=src/picture.c TEXT=src/modules.c SHAKE=src/vibrate.c DATA=src/data.c LENS=src/camera.c STRIP=src/rendps2.c FLOOR=src/floor.c
PROPOSED=config/proposed.csv ACCEPTED=config/accepted.csv
bad=0 cases=0

# expect NAME PATTERN COMMAND...: the output of COMMAND must have a line that fits PATTERN, or with "none PATTERN" must not have one
expect() {
    local name=$1 want=$2 out no=; shift 2
    [ "$want" != "${want#none }" ] && no=1 && want=${want#none }
    out=$("$@" 2>&1); cases=$((cases + 1))
    if grep -q -- "$want" <<< "$out"; then found=1; else found=; fi
    if [ "$found" = "$no" ]; then
        bad=$((bad + 1)); echo "FAILED: $name: ${no:+not }wanted: $want"; grep '\[match\]\|CONSTANTS\|rror\|not in\|needs four' <<< "$out" | head -5 | cut -c1-250
    fi
}
# plant NAME FILE PERL PATTERN COMMAND...: change FILE with a perl expression first; it must change something
plant() {
    local name=$1 f=$2 change=$3; shift 3
    mkdir -p "kept/$(dirname "$f")"; cp "$f" "kept/$f"
    perl -0777 -i -pe "$change" "$f"
    if cmp -s "$f" "kept/$f"; then bad=$((bad + 1)); echo "FAILED: $name: nothing was planted in $f"; else expect "$name" "$@"; fi
    cp "kept/$f" "$f"
}
# upper ADDRESS VALUE: the upper half that the lui at ADDRESS of the original loads, or the number of an addiu
upper() {
    python3 - "orig/$EXE" "$1" "$2" <<'END'
import struct, sys
path, address, value = sys.argv[1], int(sys.argv[2], 16), int(sys.argv[3], 16)
with open(path, "r+b") as f:
    d = f.read()
    table, n = struct.unpack_from("<I", d, 28)[0], struct.unpack_from("<H", d, 44)[0]
    for kind, offset, start, _p, size in (struct.unpack_from("<5I", d, table + 32 * i) for i in range(n)):
        if kind == 1 and start <= address < start + size:
            f.seek(address - start + offset)
            f.write(struct.pack("<H", value))
END
}
rules() { build/bin/rules "$@"; }
ASM='static inline void Invented(float *p)    \/\/ our name\n{\n    __asm__("lqc2 \$vf1, 0(%0)\\n sqc2 \$vf1, 0(%0)" : : "r"(p));\n}\n\n'
END='s/(void WHOK_reset\(void\)\n\{\n.*?)(\n\}\n)/$1\n    '                                            # one more statement at the end of WHOK_reset

expect "as it is" 'functions: 0 \[match\]' rules $EMPTY $MENU $TEXT $SHAKE $DATA

echo "assembly"
plant "an invented inline function of a .c file" src/$EMPTY "s/(?=\/\*\n=+\nWHOK_reset\n)/$ASM/" 'Invented: R18 \[match\]' rules $EMPTY
plant "assembly that C could give" src/$EMPTY "$END"'__asm__("nop");$2/s' 'WHOK_reset: R18 \[match\]' rules $EMPTY
plant "the same on the list of proposed places" src/$EMPTY "$END"'__asm__("nop");$2/s; system q(echo "WHOK_reset,asm,,planted" >> config/proposed.csv)' "WHOK_reset: R18 advisory.*waits for a decision" rules $EMPTY
sed -i '/planted$/d' $PROPOSED

echo "code that gives nothing"
plant "an unread local" src/$EMPTY 's/(void WHOK_reset\(void\)\n\{\n)/$1    int other;\n\n    other = _whook;    \/\/ unused\n/' 'WHOK_reset: R17 \[match\] local other' rules $EMPTY
plant "... with an entry, but nothing shows it" src/$EMPTY 's/(void WHOK_reset\(void\)\n\{\n)/$1    int other;\n\n    other = _whook;    \/\/ nothing reads it\n/; system q(echo "WHOK_reset,unread,other,planted" >> '"$ACCEPTED)" 'WHOK_reset: R17 \[match\] local other.*nothing shows it' rules $EMPTY
sed -i '/planted$/d' $ACCEPTED
plant "... whose constant is all that is left of it" src/$EMPTY 's/(void WHOK_reset\(void\)\n\{\n)/$1    float other;\n\n    other = 3.40282347e+38f;    \/\/ nothing reads it\n/; system q(echo "WHOK_reset,unread,other,planted" >> '"$ACCEPTED)" 'WHOK_reset: R17 advisory local other.*without it the constants of the file differ' rules $EMPTY
sed -i '/planted$/d' $ACCEPTED
plant "an empty if" src/$EMPTY "$END"'if (_whook) {\n    }$2/s' 'WHOK_reset: R17 \[match\] empty if' rules $EMPTY
for list in $PROPOSED $ACCEPTED; do
    plant "code behind a return where nothing shows it ($list)" src/$EMPTY "$END"'return;    \/\/ the rest is never reached\n\n    _whook = 0;$2/s; system q(echo "WHOK_reset,return,,planted" >> '"$list)" 'WHOK_reset: R17 \[match\]' rules $EMPTY
    sed -i '/planted$/d' $list
    plant "an entry that nothing needs ($list)" $list 's/\z/WHOK_reset,unread,i,planted\n/' "WHOK_reset: R17 \[match\] $list has" rules $EMPTY
    plant "an entry for a function that the game hasn't got ($list)" $list 's/\z/Invented,unread,i,planted\n/' 'needs four fields' rules $EMPTY
done
plant "an empty macro that isn't on a list" src/$EMPTY 's/(#include "common\.h"\n)/$1#define NOTHING() while (0) { }\n/; '"$END"'NOTHING();$2/s' 'WHOK_reset: R17 \[match\] a macro that gives an empty ' rules $EMPTY
plant "a volatile local" src/$MENU 's/(    PICT \*mt = menu;\n    MENULIST \*ml = [^\n]*\n    int) i;/$1 i;\n    volatile int j;    \/\/ volatile: planted/' 'PICT_ctrl: R17 \[match\] volatile local' rules $MENU
plant "... with an entry for its function" src/$MENU 's/(    PICT \*mt = menu;\n    MENULIST \*ml = [^\n]*\n    int) i;/$1 i;\n    volatile int j;    \/\/ volatile: planted/; system q(echo "PICT_ctrl,volatile,j,planted" >> '"$ACCEPTED)" 'none volatile' rules $MENU
sed -i '/planted$/d' $ACCEPTED
plant "... with an entry for another function of the file" src/$MENU 's/(    PICT \*mt = menu;\n    MENULIST \*ml = [^\n]*\n    int) i;/$1 i;\n    volatile int j;    \/\/ volatile: planted/; system q(echo "PICT_draw,volatile,j,planted" >> '"$ACCEPTED)" 'PICT_ctrl: R17 \[match\] volatile local' rules $MENU
sed -i '/planted$/d' $ACCEPTED
expect "the volatile locals that are on the list" 'none volatile' rules $FLOOR
plant "one of them without its entry" $ACCEPTED 's/^test_on_plane3,volatile,[^\n]*\n//m' 'test_on_plane3: R17 \[match\] volatile local v0' rules $FLOOR
plant "an entry whose local isn't volatile" src/$FLOOR 's/(BOOL test_on_plane2\(.*?\n    )volatile vec4d v0;/$1vec4d v0;/s' "test_on_plane2: R17 \[match\] $ACCEPTED has" rules $FLOOR

# An entry may name a condition as the source has it, with its macro. Spaces don't count, everything else does
NEAR='FABS\(fFarPlane - fNearPlane\) < 0\.01f'
plant "an accepted condition with a macro, and other spaces" src/$LENS "s/$NEAR/FABS( fFarPlane-fNearPlane )  <  0.01f/" 'none set_projection_matrix: R17 \[match\]' rules $LENS
plant "the same condition with another number" src/$LENS "s/$NEAR/FABS(fFarPlane - fNearPlane) < 0.02f/" 'set_projection_matrix: R17 \[match\] empty if' rules $LENS
plant "the same condition, and more behind it" src/$LENS "s/$NEAR/FABS(fFarPlane - fNearPlane) < 0.01f || fFOV < 0.0f/" 'set_projection_matrix: R17 \[match\] empty if' rules $LENS

echo "halves of a number"
expect "halfwords into a buffer of 64-bit numbers" 'none half of a number' rules $STRIP
plant "the same into a buffer of 32-bit numbers" src/$STRIP 's/COPY_4WORDS\(q,/COPY_4WORDS((INT32 *) q,/' 'RenderSubModel: R4 \[match\].*half of a number' rules $STRIP

echo "registers, macros and volatile"
plant "a register in a function that isn't on the list" src/$EMPTY "$END"'*D4_QWC = 0;$2/s' 'WHOK_reset: R17 \[match\] D4_QWC: only the functions' rules $EMPTY
plant "... and in one that is on it" src/$EMPTY "$END"'*D4_QWC = 0;$2/s; system q(echo "WHOK_reset,uses,D4_QWC,planted" >> config/accepted.csv)' 'none R17 \[match\]' rules $EMPTY
sed -i '/planted$/d' $ACCEPTED
plant "sync.l in such a function" src/$EMPTY "$END"'SYNC();$2/s' 'WHOK_reset: R17 \[match\] SYNC: only the functions' rules $EMPTY
plant "... which is assembly without an entry, too" src/$EMPTY "$END"'SYNC();$2/s' 'WHOK_reset: R18 \[match\]' rules $EMPTY
plant "a register by its address" src/$EMPTY "$END"'*(volatile u32 *) 0x1000A000 = 0;$2/s' 'WHOK_reset: R17 \[match\] volatile' rules $EMPTY
plant "a macro of the file's own around a register" src/$EMPTY 's/(#include "common\.h"\n)/$1#define KICK() (*D4_QWC = 0)\n/' 'R17 \[match\] D4_QWC outside a function' rules $EMPTY
plant "a volatile variable with a note that isn't on the list" src/$SHAKE 's/static int vib_value;/static volatile int vib_value;    \/\/ volatile: planted/' 'R17 \[match\] volatile vib_value: config' rules $SHAKE
plant "an entry whose name its function doesn't use" $ACCEPTED 's/\z/WHOK_reset,uses,D4_QWC,planted\n/' "WHOK_reset: R17 \[match\] $ACCEPTED has D4_QWC" rules $EMPTY
plant "an entry that names the file, too" $ACCEPTED 's/\z/src\/whook.c:WHOK_reset,unread,i,planted\n/' "WHOK_reset: R17 \[match\] $ACCEPTED has" rules $EMPTY
plant "... and the wrong one" $ACCEPTED 's/\z/src\/picture.c:WHOK_reset,unread,i,planted\n/' 'needs four fields' rules $EMPTY

echo "the bits of GAMECNF.f"
for byte in 'GCNF_FLAG(pWorld->cnf, 867)' '!GCNF_FLAG(pWorld->cnf, 867 + _whook)'; do
    plant "a flag by its macro: $byte" src/$EMPTY "$END"'if ('"$byte"') {\n        _whook = 1;\n    }$2/s' 'none R4 \[match\]' rules $EMPTY
done
plant "flags set and cleared by their macros" src/$EMPTY "$END"'GCNF_SETFLAG(pWorld->cnf, 867);\n    GCNF_CLRFLAG(pWorld->cnf, 868);$2/s' 'none R4 \[match\]' rules $EMPTY
plant "a flag's byte written out by hand" src/$EMPTY "$END"'if (((UINT8 *) pWorld->cnf->f)[108] & 8) {\n        _whook = 1;\n    }$2/s' 'WHOK_reset: R4 \[match\]' rules $EMPTY
plant "... and in a macro of the file's own" src/$EMPTY 's/(#include "common\.h"\n)/$1#define FLAG_BYTE(cnf, n) (((UINT8 *) (cnf)->f)[(n) >> 3])\n/; '"$END"'if (FLAG_BYTE(pWorld->cnf, 867) & 8) {\n        _whook = 1;\n    }$2/s' 'WHOK_reset: R4 \[match\]' rules $EMPTY

echo "half of a counter"
STICK='s/(int PICT_ctrl\(void \*menu, void \*mlist, int tick\)\n\{\n.*?)(\n    return 0;)/$1\n    '
plant "the steps of a stick by the macro" src/$MENU "$STICK"'if (STICK_STEPS(ml->post[2])) {\n        STICK_STEPS(ml->post[2]) = 0;\n    }$2/s' 'none R4 \[match\]' rules $MENU
plant "... and written out by hand" src/$MENU "$STICK"'if (((UINT16 *) \&ml->post[2])[1]) {\n        mt->ismth = 1;\n    }$2/s' 'PICT_ctrl: R4 \[match\]' rules $MENU
plant "... with the table's own address" src/$MENU "$STICK"'((UINT16 *) ml->post)[5] = 0;$2/s' 'PICT_ctrl: R4 \[match\]' rules $MENU

echo "declarations"
plant "an extern of a variable that globals.h has" src/$EMPTY 's/(#include "common\.h"\n)/$1\nextern int next_map;\n/' 'R2 \[match\] extern of next_map' rules $EMPTY
plant "... and with an entry for one of the file's functions" src/$EMPTY 's/(#include "common\.h"\n)/$1\nextern int next_map;\n/; system q(echo "WHOK_reset,extern,next_map,planted" >> config/accepted.csv)' 'none R2 \[match\]' rules $EMPTY
sed -i '/planted$/d' $ACCEPTED

echo "order, addresses, texts and tables"
plant "two functions in the wrong order" src/$EMPTY 's/(\/\*\n=+\nWHOK_reset\n.*?\n\}\n)\n(\/\*\n=+\nWHOK_get\n.*?\n\}\n)/$2\n$1/s' 'WHOK_reset: R15 .*stands after WHOK_get' rules $EMPTY
plant "a table in another place" src/$DATA 's/(cdDesc bm_particle\[\] = \{\n.*?\n\};\n)(.*)\z/$2$1/s' 'ORDER .*bm_particle' build/bin/match $DATA
for tool in "python3 tools/compare.py" "build/bin/match PICT_create"; do
    expect "an address in two halves: $tool" 'MATCH .*PICT_create$' $tool
    upper 15E1E0 1D
    expect "the upper half of another address: $tool" 'DIFFERS.*PICT_create ' $tool
    upper 15E1E0 1C
done
expect "put back" 'none DIFFERS' python3 tools/compare.py
for tool in "python3 tools/compare.py" "build/bin/match $TEXT"; do
    plant "a letter of a variable's text: $tool" src/$TEXT 's/MEM2MB/MEM4MB/' '\(DECLARE\|VALUE\|CONSTANTS\|DIFFERS\).*' $tool
done
for tool in "python3 tools/compare.py" "build/bin/match $DATA"; do
    plant "a number in a table: $tool" src/$DATA 's/\{ 550, 1961935 \}/{ 551, 1961935 }/' '\(DECLARE\|VALUE\|DIFFERS\).*mapdata' $tool
    plant "a float in a table: $tool" src/$DATA 's/0\.15f, 0\.94f/0.15f, 0.95f/' '\(DECLARE\|VALUE\|DIFFERS\).*object_models' $tool
    plant "a table that is one entry too long: $tool" src/$DATA 's/(cdDesc bm_particle\[\] = \{\n)/$1    { 1, 1 },\n/' '\(DECLARE\|VALUE\|DIFFERS\).*bm_particle' $tool
done
for tool in "python3 tools/compare.py" "build/bin/match $SHAKE"; do
    plant "a variable of the same type: $tool" src/$SHAKE 's/vib_decay = decay;/vib_duration = decay;/' 'DIFFERS.*vib_start ' $tool
    plant "a number in the code: $tool" src/$SHAKE 's/vib_value >> 16/vib_value >> 8/' 'DIFFERS.*vib_update ' $tool
done
for tool in "python3 tools/compare.py" "build/bin/match $EMPTY"; do
    plant "a variable with another value: $tool" src/$EMPTY 's/_whook = 0;\n\n/_whook = 1;\n\n/' '\(VALUE\|DECLARE\).*_whook' $tool
done
plant "a variable without its value, which only match reports" src/$EMPTY 's/_whook = 0;\n\n/_whook;\n\n/' '\(VALUE\|DECLARE\).*_whook' build/bin/match $EMPTY
plant "a variable that is missing, which only compare.py reports" src/$DATA 's/\ncdDesc soundindexfile[^\n]*//' 'soundindexfile' python3 tools/compare.py
echo "$cases planted cases, $bad not as expected"
[ $bad = 0 ]
