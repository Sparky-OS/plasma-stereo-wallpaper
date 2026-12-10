// SPDX-FileCopyrightText: 2026 Daniel Ramos <Capitain_Jack@yahoo.com>
// SPDX-License-Identifier: GPL-2.0-or-later
// A test stand-in for the wallpaper's C++ StereoFiles (its own unit tests are in autotests/stereofilestest.cpp)
pragma Singleton
import QtQuick

QtObject {
    function enable3DFor(enable3D, keepFlatPicture, picture) {
        return enable3D && (keepFlatPicture === "" || keepFlatPicture !== picture);
    }
}
