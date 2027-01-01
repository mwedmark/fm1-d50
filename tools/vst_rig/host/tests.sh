# tests.sh: the D-50 host tests (emscripten, as test_sysex.ps1 builds them) against roms/out/d50_factory.fmd5; prints PASS/FAIL per test
cd "$(dirname "$0")/../../.."; L=roms/abrig/host/tests.log; : > $L; mkdir -p roms/abrig/host/t
for t in test_sysex test_mono test_sep test_rpn test_voices test_reverb test_hall; do
  if [ $t = test_reverb ]; then
    em++ -std=c++17 -O1 -DD5_HOST_BUILD -DD5_REVERB_INT16 -DD5_REVERB_EXTERNAL_POOL -sALLOW_MEMORY_GROWTH=1 -sNODERAWFS=1 -Ithird_party/picofaced5/include tools/d50_host/$t.cpp -o roms/abrig/host/t/$t.js >> $L 2>&1 || { echo "$t BUILD FAIL"; continue; }
    node roms/abrig/host/t/$t.js --check >> $L 2>&1 && echo "$t PASS" || echo "$t FAIL"
  else
    em++ -std=c++17 -O1 -fno-exceptions -fno-rtti -nostdinc++ -DD5_REVERB_INT16 -DD5_REVERB_EXTERNAL_POOL -DFM1_BASE=1 -sALLOW_MEMORY_GROWTH=1 -sNODERAWFS=1 -Id50 -Id50/cxx -Ithird_party/picofaced5/include -Iroms/gen tools/d50_host/$t.cpp -o roms/abrig/host/t/$t.js >> $L 2>&1 || { echo "$t BUILD FAIL"; continue; }
    node roms/abrig/host/t/$t.js roms/out/d50_factory.fmd5 >> $L 2>&1 && echo "$t PASS" || echo "$t FAIL"
  fi
done
