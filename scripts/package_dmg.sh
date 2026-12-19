#!/usr/bin/env bash
set -euo pipefail

if [ "$#" -lt 2 ]; then
    echo "Usage: $0 <artefacts_dir> <output_dir>" >&2
    exit 1
fi

ARTEFACTS_DIR="$1"
OUTPUT_DIR="$2"

AU_SRC="${ARTEFACTS_DIR}/AU/AddATube.component"
VST3_SRC="${ARTEFACTS_DIR}/VST3/AddATube.vst3"
APP_SRC="${ARTEFACTS_DIR}/Standalone/AddATube.app"

if [ ! -d "${AU_SRC}" ] || [ ! -d "${VST3_SRC}" ] || [ ! -d "${APP_SRC}" ]; then
    echo "Missing built artefacts under ${ARTEFACTS_DIR}" >&2
    exit 1
fi

# 1. Immediate local install for testing
mkdir -p "${HOME}/Library/Audio/Plug-Ins/Components"
mkdir -p "${HOME}/Library/Audio/Plug-Ins/VST3"
mkdir -p "${HOME}/Applications"

rm -rf "${HOME}/Library/Audio/Plug-Ins/Components/AddATube.component"
cp -R "${AU_SRC}" "${HOME}/Library/Audio/Plug-Ins/Components/AddATube.component"

rm -rf "${HOME}/Library/Audio/Plug-Ins/VST3/AddATube.vst3"
cp -R "${VST3_SRC}" "${HOME}/Library/Audio/Plug-Ins/VST3/AddATube.vst3"

rm -rf "${HOME}/Applications/AddATube.app"
cp -R "${APP_SRC}" "${HOME}/Applications/AddATube.app"

killall -9 AudioComponentRegistrar 2>/dev/null || true

# 2. Build macOS Installer .pkg inside temporary staging directory
STAGE_DIR="$(mktemp -d /tmp/addatube_pkg.XXXXXX)"
trap 'rm -rf "${STAGE_DIR}"' EXIT

PKG_DIR="${STAGE_DIR}/pkgs"
SCRIPTS_DIR="${STAGE_DIR}/scripts"
DMG_STAGE="${STAGE_DIR}/dmg"
AU_ROOT="${STAGE_DIR}/root_au"
VST3_ROOT="${STAGE_DIR}/root_vst3"
APP_ROOT="${STAGE_DIR}/root_app"

mkdir -p "${PKG_DIR}" "${SCRIPTS_DIR}" "${DMG_STAGE}" "${AU_ROOT}" "${VST3_ROOT}" "${APP_ROOT}"

cp -R "${AU_SRC}" "${AU_ROOT}/AddATube.component"
cp -R "${VST3_SRC}" "${VST3_ROOT}/AddATube.vst3"
cp -R "${APP_SRC}" "${APP_ROOT}/AddATube.app"

cat > "${SCRIPTS_DIR}/postinstall" <<'EOF'
#!/usr/bin/env bash
killall -9 AudioComponentRegistrar 2>/dev/null || true
exit 0
EOF
chmod +x "${SCRIPTS_DIR}/postinstall"

pkgbuild \
    --root "${AU_ROOT}" \
    --identifier "com.addatube.pkg.au" \
    --version "1.0.0" \
    --install-location "/Library/Audio/Plug-Ins/Components" \
    --scripts "${SCRIPTS_DIR}" \
    "${PKG_DIR}/AddATube-AU.pkg" >/dev/null

pkgbuild \
    --root "${VST3_ROOT}" \
    --identifier "com.addatube.pkg.vst3" \
    --version "1.0.0" \
    --install-location "/Library/Audio/Plug-Ins/VST3" \
    "${PKG_DIR}/AddATube-VST3.pkg" >/dev/null

pkgbuild \
    --root "${APP_ROOT}" \
    --identifier "com.addatube.pkg.app" \
    --version "1.0.0" \
    --install-location "/Applications" \
    "${PKG_DIR}/AddATube-Standalone.pkg" >/dev/null

cat > "${STAGE_DIR}/distribution.xml" <<'EOF'
<?xml version="1.0" encoding="utf-8"?>
<installer-gui-script minSpecVersion="2">
    <title>AddATube 1.0.0</title>
    <options customize="allow" require-scripts="false" hostArchitectures="arm64"/>
    <domains enable_localSystem="true" enable_currentUserHome="true"/>
    <choices-outline>
        <line choice="au"/>
        <line choice="vst3"/>
        <line choice="app"/>
    </choices-outline>
    <choice id="au" title="AddATube Audio Unit (AU)" description="Installs AddATube.component for Logic Pro, GarageBand, and AU hosts.">
        <pkg-ref id="com.addatube.pkg.au"/>
    </choice>
    <choice id="vst3" title="AddATube VST3" description="Installs AddATube.vst3 for Ableton Live, Reaper, Cubase, and VST3 hosts.">
        <pkg-ref id="com.addatube.pkg.vst3"/>
    </choice>
    <choice id="app" title="AddATube Standalone App" description="Installs AddATube.app to Applications.">
        <pkg-ref id="com.addatube.pkg.app"/>
    </choice>
    <pkg-ref id="com.addatube.pkg.au" version="1.0.0" onConclusion="none">AddATube-AU.pkg</pkg-ref>
    <pkg-ref id="com.addatube.pkg.vst3" version="1.0.0" onConclusion="none">AddATube-VST3.pkg</pkg-ref>
    <pkg-ref id="com.addatube.pkg.app" version="1.0.0" onConclusion="none">AddATube-Standalone.pkg</pkg-ref>
</installer-gui-script>
EOF

productbuild \
    --distribution "${STAGE_DIR}/distribution.xml" \
    --package-path "${PKG_DIR}" \
    "${DMG_STAGE}/Install AddATube.pkg" >/dev/null

# 3. Stage DMG contents & build compressed UDZO DMG
cp -R "${APP_SRC}" "${DMG_STAGE}/AddATube.app"

cat > "${DMG_STAGE}/README.txt" <<'EOF'
AddATube 1.0.0 — Virtual Vacuum Tube Circuit Plugin (AU / VST3 / Standalone)

To install:
  Double-click "Install AddATube.pkg" to install the Audio Unit (.component),
  VST3 (.vst3), and Standalone App.

Installed locations:
  AU:         /Library/Audio/Plug-Ins/Components/AddATube.component (or ~/Library/...)
  VST3:       /Library/Audio/Plug-Ins/VST3/AddATube.vst3 (or ~/Library/...)
  Standalone: /Applications/AddATube.app
EOF

mkdir -p "${OUTPUT_DIR}"
DMG_OUT="${OUTPUT_DIR}/AddATube-Installer.dmg"
rm -f "${DMG_OUT}"

hdiutil create \
    -volname "AddATube Installer" \
    -srcfolder "${DMG_STAGE}" \
    -ov \
    -format UDZO \
    "${DMG_OUT}" >/dev/null

echo "Installed locally and packaged: ${DMG_OUT}"
