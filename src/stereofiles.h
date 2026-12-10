/*
    SPDX-FileCopyrightText: 2026 Daniel Ramos <Capitain_Jack@yahoo.com>

    SPDX-License-Identifier: GPL-2.0-or-later
*/
#pragma once

#include "stereofilescore.h"

#include <QObject>
#include <QQmlEngine>
#include <QUrl>
#include <QVariantMap>

// For the wallpaper's QML: the pair of a package's picture at any size, and Stereo Variety's own layout word as the
// stereo layer's packing, which the layer applies only where the file carries no mark of its own.
class StereoFiles : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

public:
    using QObject::QObject;

    Q_INVOKABLE QUrl pairForPackagePicture(const QUrl &picture, const QSize &target) const;
    // {known, word, from, layout, order, anaglyph}: layout, order and anaglyph as the stereo layer's StereoPicture
    // inputLayout, inputOrder and anaglyph (stereo_policy_read_mark of libstereo-policy)
    Q_INVOKABLE QVariantMap varietyMark(const QUrl &file) const;
    // Stereo Variety says the file is flat and the person chose nothing for it (StereoFilesCore::varietySaysFlat)
    Q_INVOKABLE bool varietySaysFlat(const QUrl &file) const;
    // Whether the desktop shows the picture as a pair on a screen that shows two eyes, with "Enable 3D" as given: off,
    // or Stereo Variety saying flat, it is shown as the file is; else the layer decides with Variety's packing
    // (StereoDecision::showsAsPair). For the settings page's FileChoice (shownAsPair).
    Q_INVOKABLE bool showsAsPair(const QUrl &file, bool enable3D) const;
};
