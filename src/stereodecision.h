/*
    SPDX-FileCopyrightText: 2026 Daniel Ramos <Capitain_Jack@yahoo.com>

    SPDX-License-Identifier: GPL-2.0-or-later
*/
#pragma once

#include <QString>

namespace StereoDecision
{
// What the stereo layer decides for a picture on a screen that shows two eyes (Stereo::Picture::load, the call the
// wallpaper's StereoPicture makes, with no option of the caller's): "pair" or "flat", then what decided it, one of
// "none", "file-mark", "user" (the person's per-file choice), "format", "detection" (its colours as an anaglyph) and
// "shape" (an unmarked picture from 2:1 to 3.6:1), as "pair shape". Empty when the file cannot be read.
QString decide(const QString &file);
}
