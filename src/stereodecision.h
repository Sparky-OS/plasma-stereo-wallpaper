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
// Whether Stereo Image shows FILE as a pair on a screen that shows two eyes: the call its StereoPicture makes,
// Stereo::Picture::load with the packing the wallpaper passes the layer (inputLayout, inputOrder and anaglyph as that
// item takes them: Stereo Variety's word where the file carries none), the person's per-file choice applied by the
// layer. False when the file cannot be read. The settings page says this to the layer's FileChoice (shownAsPair), so
// "Swap left and right eyes" is offered for a picture the desktop shows in 3D.
bool showsAsPair(const QString &file, int inputLayout, int inputOrder, int anaglyph);
// Whether the file declares itself a pair by its own mark or format (the layer's decision before any pixel: Source
// FileMark or Format), read as the layer reads a thumbnail (Picture::loadPair: the marks, then a small decode).
bool declaresPair(const QString &file);
// Stereo Variety says the file is flat and nothing else speaks for it: Variety's word "mono" with no per-file choice
// (StereoFilesCore::varietySaysFlat), and no mark or format of the file's own that makes it a pair (declaresPair): the
// file's mark comes before a program's word, so a correction the person saved into the file is shown.
bool varietySaysFlat(const QString &file);
// What the settings page tells the layer's menu (shownAsPair): with "Enable 3D" on and Variety not saying flat, whether
// the desktop shows the file as a pair (showsAsPair with Variety's word as the packing, as the wallpaper passes it).
bool shownAsPairOnDesktop(const QString &file, bool enable3D);
}
