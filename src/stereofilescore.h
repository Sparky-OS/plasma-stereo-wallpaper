/*
    SPDX-FileCopyrightText: 2026 Daniel Ramos <Capitain_Jack@yahoo.com>

    SPDX-License-Identifier: GPL-2.0-or-later
*/
#pragma once

#include <QSize>
#include <QString>

namespace StereoFilesCore
{
// The stereo pair of a wallpaper package for its picture contents/images/<w>x<h>.<ext> (or images_dark): among the
// package's contents/stereo/<2w>x<h>.pns, the one whose view is nearest to target, chosen as Plasma's Image wallpaper
// chooses among a package's pictures. Empty when the picture is not in a package or the package has no pair.
QString pairForPackagePicture(const QString &picture, const QSize &target);

// Stereo Variety's layout word for a file: Xmp.variety.stereo in the file's XMP packet (a JPEG's APP1, a PNG's
// uncompressed iTXt "XML:com.adobe.xmp"), else the "stereo" key of the sidecar <file>.metadata.json that Variety writes
// when it cannot write into the file. Empty when neither says.
struct VarietyMark {
    QString word;
    QString from; // "xmp" or "sidecar"
};
VarietyMark varietyMark(const QString &file);

// Whether Stereo Variety says the file is flat: its word is "mono" (a picture of a source Variety knows to be flat, written
// only for a file with no mark of its own) and the person has kept no choice for the file in the stereo layer's per-file
// store (stereo_policy_file_choice), which the layer applies over any word.
bool varietySaysFlat(const QString &file);
// Whether two settings name the same picture file: a file:// URL or an absolute path each (a script may write either),
// the same file after its folders' links are followed. False when either names no local file.
bool samePicture(const QString &first, const QString &second);
// "Enable 3D" for one picture: the desktop's switch (the person's own untick holds for every picture), except for the
// picture the move from Plasma's Image kept as it looked (keepFlatPicture), which is shown as the file is while it is
// the wallpaper; any other picture follows the switch.
bool enable3DFor(bool enable3D, const QString &keepFlatPicture, const QString &picture);
}
