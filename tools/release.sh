#!/bin/zsh
# Publishes a new version of the game for Macs with Apple silicon:   tools/release.sh
# Raises cpp/VERSION, tests, builds, and fills update/ (served by the game server) and dist/ (first install).
# Commit and push update/ and redeploy the server; every running game then updates itself.
set -e
cd "${0:A:h}/.."
root=$PWD; plat=macos-arm64; work=$(mktemp -d); old=$(<cpp/VERSION); v=${1:-$((old+1))}
echo $v > cpp/VERSION; trap 'echo $old > cpp/VERSION; echo "Yayın hazırlanamadı, sürüm $old olarak kaldı"' ERR
cmake -S cpp -B $work/b -DCMAKE_PREFIX_PATH=/opt/homebrew -DOPENSSL_ROOT_DIR=/opt/homebrew/opt/openssl@3 -DOPENSSL_USE_STATIC_LIBS=TRUE >/dev/null
cmake --build $work/b -j8 >/dev/null
$work/b/underlands-test
out=$work/out; mkdir -p $out/lib $out/assets; cp $work/b/underlands $out/; cp cpp/assets/* $out/assets/
sdl=$(otool -L $out/underlands | awk '/libSDL2/{print $1}'); cp -L $sdl $out/lib/libSDL2.dylib; cp -L /opt/homebrew/opt/sdl3/lib/libSDL3.0.dylib $out/lib/libSDL3.dylib; chmod u+w $out/lib/*
install_name_tool -change $sdl @executable_path/lib/libSDL2.dylib $out/underlands
install_name_tool -id @executable_path/lib/libSDL2.dylib $out/lib/libSDL2.dylib; install_name_tool -id @executable_path/lib/libSDL3.dylib $out/lib/libSDL3.dylib
for f in $out/lib/* $out/underlands; do codesign --force -s - $f 2>/dev/null; done
if otool -L $out/underlands $out/lib/* | grep -v ":$" | grep -q /opt/homebrew; then echo "Homebrew bağımlılığı kaldı"; false; fi
[[ $($out/underlands --version) == $v ]]
python3 - $out $v <<'P'
import hashlib, json, os, sys
out, v = sys.argv[1], int(sys.argv[2]); L = []
for d, _, fs in os.walk(out):
    for f in sorted(fs):
        p = os.path.join(d, f); b = open(p, 'rb').read(); L.append({'p': os.path.relpath(p, out), 'n': len(b), 'h': hashlib.sha256(b).hexdigest(), 'x': os.access(p, os.X_OK)})
json.dump({'v': v, 'files': sorted(L, key=lambda f: f['p'])}, open(out+'/manifest.json', 'w'), indent=1)
P
mkdir -p update dist; if [[ -d update/$plat ]]; then mv update/$plat $work/eski; fi; mv $out update/$plat
# the app people install once
app=$work/Bonk\ Worlds.app/Contents; mkdir -p $app/MacOS $app/Resources; cp -R update/$plat/underlands update/$plat/lib $app/MacOS/; cp -R update/$plat/assets $app/Resources/
set=$work/i.iconset; mkdir $set; for s in 16 32 128 256 512; do sips -z $s $s icon.png --out $set/icon_${s}x$s.png >/dev/null; sips -z $((s*2)) $((s*2)) icon.png --out $set/icon_${s}x$s@2x.png >/dev/null; done; iconutil -c icns $set -o $app/Resources/icon.icns
min=$(otool -l update/$plat/lib/libSDL2.dylib | awk '/minos/{print $2; exit}')
cat > $app/Info.plist <<X
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0"><dict><key>CFBundleName</key><string>Bonk Worlds</string><key>CFBundleIdentifier</key><string>az.octotech.bonkworlds</string><key>CFBundleExecutable</key><string>underlands</string><key>CFBundleIconFile</key><string>icon</string><key>CFBundlePackageType</key><string>APPL</string><key>CFBundleShortVersionString</key><string>$v</string><key>CFBundleVersion</key><string>$v</string><key>LSMinimumSystemVersion</key><string>$min</string><key>NSHighResolutionCapable</key><true/></dict></plist>
X
codesign --force -s - $work/Bonk\ Worlds.app 2>/dev/null; ditto -c -k --keepParent $work/Bonk\ Worlds.app dist/Bonk-Worlds-mac.zip; [[ -d dist/Bonk\ Worlds.app ]] && mv dist/Bonk\ Worlds.app $work/eski.app; mv $work/Bonk\ Worlds.app dist/
# the same app for Steam: no ads and no self-update, Steam does the updating
cmake -S cpp -B $work/s -DSTEAM=ON -DCMAKE_PREFIX_PATH=/opt/homebrew -DOPENSSL_ROOT_DIR=/opt/homebrew/opt/openssl@3 -DOPENSSL_USE_STATIC_LIBS=TRUE >/dev/null; cmake --build $work/s -j8 --target underlands >/dev/null
[[ -d dist/steam ]] && mv dist/steam $work/eski-steam; mkdir -p dist/steam; cp -R dist/Bonk\ Worlds.app dist/steam/; bin=dist/steam/Bonk\ Worlds.app/Contents/MacOS/underlands; cp $work/s/underlands $bin; install_name_tool -change $sdl @executable_path/lib/libSDL2.dylib $bin; if [[ -f steam/libsteam_api.dylib ]]; then cp steam/libsteam_api.dylib ${bin:h}/; codesign --force -s - ${bin:h}/libsteam_api.dylib; else echo "Uyarı: steam/libsteam_api.dylib yok, Steam sürümü Steam girişi ve satın alma olmadan çalışır"; fi; codesign --force -s - $bin 2>/dev/null; codesign --force -s - dist/steam/Bonk\ Worlds.app 2>/dev/null
echo "Sürüm $v hazır: update/$plat ($(du -sh update/$plat | cut -f1)), dist/Bonk Worlds.app"

rm -rf -- "${work:?}"
