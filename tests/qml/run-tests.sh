#!/bin/bash
# Usage: run-tests.sh PATH/TO/ImageStackView.qml   (the package's file, or an older one for the red run)
# Needs qmltestrunner (Qt 6), qml6-module-qttest and the QtQuick modules; QT_QPA_PLATFORM=offscreen, no display.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cp "$1" "$work/ImageStackView.qml"
cp -r "$here/mock/mediacomponent" "$work/mediacomponent"
cp -r "$here/mock/org" "$work/imports-org"; mkdir -p "$work/imports"; mv "$work/imports-org" "$work/imports/org"
cp "$here/tst_problem.qml" "$work/tst_problem.qml"
export QT_QPA_PLATFORM=offscreen
cd "$work"
exec "${QMLTESTRUNNER:-/usr/lib/qt6/bin/qmltestrunner}" -input "$work/tst_problem.qml" -import "$work/imports"
